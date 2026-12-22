/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#include "contentbrowser.h"
#include "contenttree.h"

#include <button.h>
#include <frame.h>
#include <font.h>
#include <layout.h>
#include <lineedit.h>
#include <listview.h>
#include <menu.h>
#include <splitter.h>
#include <treeview.h>

#include <sortfilterproxymodel.h>

#include <editor/assetmanager.h>
#include <editor/assetconverter.h>
#include <editor/codebuilder.h>
#include <editor.h>
#include <editor/projectsettings.h>

#include <engine.h>
#include <file.h>
#include <filedialog.h>
#include <message.h>
#include <standardpaths.h>
#include <url.h>
#include <aprocess.h>
#include <log.h>

#include <set>

namespace {
    const TString kContentMimeType("text/content");
    const TString kObjectMimeType("text/object");
}

ContentBrowser::ContentBrowser() :
        m_model(new ContentTree),
        m_listProxy(new ContentTreeProxyModel),
        m_treeProxy(new ContentTreeProxyModel),
        m_settings(nullptr),
        m_filterButton(nullptr),
        m_importActions(nullptr),
        m_commitImportButton(nullptr),
        m_revertImportButton(nullptr),
        m_search(nullptr),
        m_tree(nullptr),
        m_list(nullptr),
        m_newMenu(nullptr),
        m_actionsMenu(nullptr),
        m_filterMenu(nullptr),
        m_refreshPending(false) {

    m_listProxy->setSourceModel(m_model);
    m_listProxy->setFilterCaseSensitivity(SortFilterProxyModel::CaseInsensitive);
    m_listProxy->setFlatResults(true);
    m_listProxy->setRootPath(m_model->contentPath());
    m_treeProxy->setSourceModel(m_model);
    m_treeProxy->setFilterCaseSensitivity(SortFilterProxyModel::CaseInsensitive);
    m_treeProxy->setDirectoriesOnly(true);
    m_treeProxy->setFilterFixedString(m_appliedFilter);
    m_currentDirectory = m_model->contentPath();
    m_listProxy->refresh();
    setIcon(Engine::loadResource<Sprite>(".editor/editor.png/Content"));
}

ContentBrowser::~ContentBrowser() {
    assetsSelected(nullptr);
    if(m_settings) {
        disconnect(m_settings, _SIGNAL(updated()), this, _SLOT(onImportSettingsUpdated()));
    }
    if(m_importActions) {
        if(m_importActions->parentWidget() != nullptr) {
            m_importActions->setParent(nullptr);
        }
        delete m_importActions;
    }
    if(Editor::assets()) {
        disconnect(Editor::assets(), _SIGNAL(directoryChanged(TString)),
                   this, _SLOT(onDirectoryChanged(TString)));
    }
    delete m_treeProxy;
    delete m_listProxy;
    delete m_model;
}

void ContentBrowser::assetsSelected(Object *settings) {
    emitSignal(_SIGNAL(assetsSelected(Object *)), Variant::fromValue(settings));
}

void ContentBrowser::setImportSettings(AssetConverterSettings *settings) {
    if(m_settings != settings) {
        if(m_settings) {
            disconnect(m_settings, _SIGNAL(updated()), this, _SLOT(onImportSettingsUpdated()));
        }
        m_settings = settings;
        if(m_settings) {
            connect(m_settings, _SIGNAL(updated()), this, _SLOT(onImportSettingsUpdated()));
        }
    }
    updateImportActionState();
}

void ContentBrowser::updateImportActionState() {
    const bool modified = m_settings && m_settings->isModified();
    if(m_commitImportButton) {
        m_commitImportButton->setEnabled(modified);
    }
    if(m_revertImportButton) {
        m_revertImportButton->setEnabled(modified);
    }
}

void ContentBrowser::onImportSettingsUpdated() {
    updateImportActionState();
}

void ContentBrowser::onCommitImportSettings() {
    if(!m_settings || !m_settings->isModified()) {
        return;
    }
    m_settings->saveSettings();
    if(!Editor::assets() || !Editor::assets()->pushToImport(m_settings)) {
        aWarning() << "Unable to queue updated import settings:" << m_settings->source();
    }
    updateImportActionState();
    assetsSelected(m_settings);
}

void ContentBrowser::onRevertImportSettings() {
    if(!m_settings || !m_settings->isModified()) {
        return;
    }
    if(!m_settings->loadSettings()) {
        aWarning() << "Unable to restore import settings:" << m_settings->source();
        return;
    }
    updateImportActionState();
    assetsSelected(m_settings);
}

void ContentBrowser::openEditor(const TString &path) {
    emitSignal(_SIGNAL(openEditor(TString)), path);
}

void ContentBrowser::composeComponent() {
    Widget::composeComponent();

    Widget *root = this;
    if(!root) {
        aError() << "Unable to create the ContentBrowser layout.";
        return;
    }

    Layout *layout = new Layout;
    layout->setOrientation(Widget::Vertical);
    layout->setSpacing(2);
    root->setLayout(layout);

    m_importActions = Widget::createWidget<Widget>("ContentBrowserImportActions");
    if(m_importActions) {
        m_importActions->setSize(Vector2(132.0f, 24.0f));
        m_importActions->setHorizontalPolicy(Widget::Expanding);
        m_importActions->setVerticalPolicy(Widget::Fixed);
        Layout *actionsLayout = new Layout;
        actionsLayout->setOrientation(Widget::Horizontal);
        actionsLayout->setSpacing(5);
        m_importActions->setLayout(actionsLayout);

        m_commitImportButton = Widget::createWidget<Button>("CommitImportSettings", m_importActions);
        m_revertImportButton = Widget::createWidget<Button>("RevertImportSettings", m_importActions);
        if(m_commitImportButton && m_revertImportButton) {
            m_commitImportButton->setText("Commit");
            m_revertImportButton->setText("Revert");
            m_commitImportButton->setSize(Vector2(0.0f, 24.0f));
            m_revertImportButton->setSize(Vector2(0.0f, 24.0f));
            m_commitImportButton->setHorizontalPolicy(Widget::Expanding);
            m_revertImportButton->setHorizontalPolicy(Widget::Expanding);
            m_commitImportButton->setVerticalPolicy(Widget::Fixed);
            m_revertImportButton->setVerticalPolicy(Widget::Fixed);
            actionsLayout->addWidget(m_commitImportButton);
            actionsLayout->addWidget(m_revertImportButton);
            connect(m_commitImportButton, _SIGNAL(clicked()), this, _SLOT(onCommitImportSettings()));
            connect(m_revertImportButton, _SIGNAL(clicked()), this, _SLOT(onRevertImportSettings()));
        } else {
            aError() << "Unable to create import settings actions.";
        }
    } else {
        aError() << "Unable to create import settings action widget.";
    }

    Widget *toolbar = Widget::createWidget<Widget>("ContentToolbar", this);
    toolbar->setSize(Vector2(0.0f, 24.0f));
    toolbar->setHorizontalPolicy(Widget::Expanding);
    toolbar->setVerticalPolicy(Widget::Fixed);
    Layout *toolbarLayout = new Layout;
    toolbarLayout->setOrientation(Widget::Horizontal);
    toolbarLayout->setSpacing(2);
    toolbar->setLayout(toolbarLayout);
    layout->addWidget(toolbar);

    m_filterButton = Widget::createWidget<Button>("ContentFilterButton", toolbar);
    m_filterButton->setIcon(Engine::loadResource<Sprite>(".editor/editor.png/Filter"));
    m_filterButton->setSize(Vector2(24.0f));
    m_filterButton->setHorizontalPolicy(Widget::Fixed);
    m_filterButton->setVerticalPolicy(Widget::Fixed);
    connect(m_filterButton, _SIGNAL(clicked()), this, _SLOT(onFilterButtonClicked()));

    m_filterMenu = Widget::createWidget<Menu>("ContentFilterMenu", m_filterButton);
    m_filterButton->setSubWidget(m_filterMenu);
    connect(m_filterMenu, _SIGNAL(aboutToShow()), this, _SLOT(onFilterMenuAboutToShow()));
    connect(m_filterMenu, _SIGNAL(triggered(int)), this, _SLOT(onFilterMenuTriggered(int)));

    m_search = Widget::createWidget<LineEdit>("ContentSearch", toolbar);
    m_search->setPlaceholderText("Search");
    m_search->setSize(Vector2(120.0f, 24.0f));
    m_search->setHorizontalPolicy(Widget::Expanding);
    m_search->setVerticalPolicy(Widget::Fixed);
    m_search->setIcon(Engine::loadResource<Sprite>(".editor/editor.png/Search"));
    toolbarLayout->addWidget(m_search);
    toolbarLayout->addWidget(m_filterButton);

    Splitter *splitter = Widget::createWidget<Splitter>("ContentSplitter", this);
    splitter->setOrientation(Widget::Horizontal);
    splitter->setHorizontalPolicy(Widget::Expanding);
    splitter->setVerticalPolicy(Widget::Expanding);
    layout->addWidget(splitter);

    m_tree = Widget::createWidget<TreeView>("ContentTree", splitter);
    m_tree->setSize(Vector2(200.0f, 0.0f));
    m_tree->setHorizontalPolicy(Widget::Preferred);
    m_tree->setVerticalPolicy(Widget::Expanding);
    m_tree->setRowHeight(20);
    m_tree->setIndentation(16);
    m_tree->setDragEnabled(true);
    m_tree->setDragMimeType(kContentMimeType);
    m_tree->setDragOperation(Widget::DragCopy);
    m_tree->setDragDataRole(AbstractItemModel::UserRole);
    m_tree->setAcceptDrops(true);
    m_tree->setDropMimeTypes({kContentMimeType, kObjectMimeType});
    m_tree->setModel(m_treeProxy);

    m_list = Widget::createWidget<ListView>("ContentList", splitter);
    m_list->setHorizontalPolicy(Widget::Expanding);
    m_list->setVerticalPolicy(Widget::Expanding);
    m_list->setViewMode(ListView::IconMode);
    m_list->setRowHeight(24);
    m_list->setDragEnabled(true);
    m_list->setDragMimeType(kContentMimeType);
    m_list->setDragOperation(Widget::DragCopy);
    m_list->setDragDataRole(AbstractItemModel::UserRole);
    m_list->setAcceptDrops(true);
    m_list->setDropMimeTypes({kContentMimeType, kObjectMimeType});
    m_list->setModel(m_listProxy);

    m_actionsMenu = Widget::createWidget<Menu>("ContentActionsMenu", m_list);
    m_list->setSubWidget(m_actionsMenu);
    m_actionsMenu->setAnchors(Vector2(0.0f), Vector2(0.0f));
    m_actionsMenu->setPivot(Vector2(0.0f, 1.0f));
    m_actionsMenu->addAction("Open");
    m_actionsMenu->addAction("Show in Explorer");
    m_actionsMenu->addAction("Duplicate");
    m_actionsMenu->addAction("Rename", nullptr, "F2");
    m_actionsMenu->addAction("Delete", nullptr, "Del");
    m_actionsMenu->addSeparator();
    m_actionsMenu->addAction("Reimport");
    connect(m_actionsMenu, _SIGNAL(triggered(int)), this, _SLOT(onActionMenuTriggered(int)));

    m_newMenu = Widget::createWidget<Menu>("ContentNewMenu", m_list);
    m_list->setSubWidget(m_newMenu);
    m_newMenu->setAnchors(Vector2(0.0f), Vector2(0.0f));
    m_newMenu->setPivot(Vector2(0.0f, 1.0f));
    m_newMenu->addAction("New Folder");
    m_newMenu->addAction("Show in Explorer");
    m_newMenu->addAction("Import New Asset...");
    m_newMenu->addSeparator();
    std::set<TString> templates;
    if(Editor::assets()) {
        for(AssetConverter *converter : Editor::assets()->converters()) {
            TString path = converter->templatePath();
            if(!path.isEmpty()) {
                templates.insert(path);
            }
        }
        for(CodeBuilder *builder : Editor::assets()->builders()) {
            TString path = builder->templatePath();
            if(!path.isEmpty()) {
                templates.insert(path);
            }
        }
    }
    for(const TString &path : templates) {
        Url url(path);
        TString label = url.baseName();
        label.replace('_', ' ');
        m_templatePaths.push_back(path);
        m_newMenu->addAction(label);
    }
    connect(m_newMenu, _SIGNAL(triggered(int)), this, _SLOT(onNewMenuTriggered(int)));

    splitter->addWidget(m_tree);
    splitter->addWidget(m_list);

    connect(m_tree, _SIGNAL(clicked(ModelIndex)), this, _SLOT(onTreeClicked(ModelIndex)));
    connect(m_tree, _SIGNAL(activated(ModelIndex)), this, _SLOT(onTreeActivated(ModelIndex)));
    connect(m_tree, _SIGNAL(dropped(TString,TString,ModelIndex)),
            this, _SLOT(onTreeDropped(TString,TString,ModelIndex)));
    connect(m_list, _SIGNAL(clicked(ModelIndex)), this, _SLOT(onListClicked(ModelIndex)));
    connect(m_list, _SIGNAL(contextMenuRequested(Vector2)),
            this, _SLOT(onListContextMenuRequested(Vector2)));
    connect(m_list, _SIGNAL(activated(ModelIndex)), this, _SLOT(onListActivated(ModelIndex)));
    connect(m_list, _SIGNAL(dropped(TString,TString,ModelIndex)),
            this, _SLOT(onListDropped(TString,TString,ModelIndex)));

    m_currentDirectory = m_model->contentPath();
    setDirectory(m_currentDirectory);
    if(Editor::assets()) {
        connect(Editor::assets(), _SIGNAL(directoryChanged(TString)), this, _SLOT(onDirectoryChanged(TString)));
    }
}

void ContentBrowser::update(const Vector2 &pos) {
    Widget::update(pos);
    if(m_search) {
        TString filter = m_search->text().toLower().trimmed();
        if(filter != m_appliedFilter) {
            m_appliedFilter = filter;
            m_listProxy->setFilterFixedString(filter);
            m_treeProxy->setFilterFixedString(filter);
            if(m_tree) {
                m_tree->refresh();
            }
            updateListRoot();
            setImportSettings(nullptr);
            assetsSelected(nullptr);
        }
    }
    if(m_refreshPending) {
        m_refreshPending = false;
        refresh();
    }
}

void ContentBrowser::onDirectoryChanged(const TString &path) {
    A_UNUSED(path);
    m_refreshPending = true;
}

void ContentBrowser::onFilterButtonClicked() {
    if(m_filterMenu) {
        m_filterMenu->show(Vector2());
    }
}

void ContentBrowser::onFilterMenuAboutToShow() {
    if(!m_filterMenu) {
        return;
    }

    m_filterMenu->clear();
    m_filterLabels.clear();
    if(Editor::assets()) {
        for(const TString &type : Editor::assets()->labels()) {
            if(!type.isEmpty()) {
                m_filterLabels.push_back(type);
                m_filterMenu->addAction(type);
                m_filterMenu->setItemState(static_cast<int>(m_filterLabels.size()) - 1, true, true,
                                           m_listProxy->hasContentType(type));
            }
        }
    }
}

void ContentBrowser::onNewMenuTriggered(int index) {
    if(index == 0) {
        TString name("NewFolder");
        AssetManager::findFreeName(name, m_currentDirectory);
        TString path = m_currentDirectory + "/" + name;
        if(!File::mkDir(path)) {
            aError() << "Unable to create content folder:" << path;
            return;
        }
        Editor::assets()->directoryChanged(m_currentDirectory);
    } else if(index == 1) {
        showInExplorer();
    } else if(index == 2) {
        importFiles();
    } else if(index >= 4 && index - 4 < static_cast<int>(m_templatePaths.size())) {
        createAsset(m_templatePaths[index - 4]);
    }
}

void ContentBrowser::onActionMenuTriggered(int index) {
    ModelIndex selected = sourceIndex(currentIndex());
    TString path = m_model->path(selected);
    if(index == 0) {
        if(selected.isValid() && m_model->isDirectory(selected)) {
            setDirectory(path);
        } else if(selected.isValid()) {
            openEditor(path);
        }
        return;
    }
    if(selected.isValid() && m_model->isSubItem(selected)) {
        return;
    }
    if(index == 1) {
        showInExplorer();
        return;
    }
    if(!selected.isValid()) {
        return;
    }

    switch(index) {
    case 2:
        Editor::assets()->duplicateResource(path);
        break;
    case 3:
        renameCurrentAsset();
        break;
    case 4:
        deleteCurrentAsset();
        break;
    case 6:
        if(m_settings && !m_model->isDirectory(selected)) {
            if(!Editor::assets()->pushToImport(m_settings)) {
                aWarning() << "Unable to queue asset for reimport:" << path;
            }
        }
        break;
    case 8:
        onCommitImportSettings();
        break;
    case 9:
        onRevertImportSettings();
        break;
    default:
        break;
    }
}

void ContentBrowser::onFilterMenuTriggered(int index) {
    if(!m_filterMenu) {
        return;
    }
    TString type = m_filterMenu->itemText(index);
    m_listProxy->toggleContentType(type);
    for(int i = 0; i < static_cast<int>(m_filterLabels.size()); ++i) {
        TString label = m_filterMenu->itemText(i);
        m_filterMenu->setItemState(i, true, true, m_listProxy->hasContentType(label));
    }
    setImportSettings(nullptr);
    assetsSelected(nullptr);
    if(m_tree) {
        m_tree->refresh();
    }
    updateListRoot();
}

void ContentBrowser::onTreeClicked(const ModelIndex &index) {
    ModelIndex source = m_treeProxy->mapToSource(index);
    if(m_model->isDirectory(source)) {
        setDirectory(m_model->path(source));
    }
}

void ContentBrowser::onTreeActivated(const ModelIndex &index) {
    ModelIndex source = m_treeProxy->mapToSource(index);
    if(m_model->isDirectory(source)) {
        setDirectory(m_model->path(source));
    } else {
        openEditor(m_model->path(source));
    }
}

void ContentBrowser::onListClicked(const ModelIndex &index) {
    ModelIndex source = sourceIndex(index);
    AssetConverterSettings *settings = nullptr;
    if(source.isValid() && !m_model->isDirectory(source)) {
        settings = m_model->settings(source);
    }
    setImportSettings(settings);
    assetsSelected(m_settings);
}

void ContentBrowser::onListContextMenuRequested(const Vector2 &position) {
    ModelIndex index = currentIndex();
    onListClicked(index);
    if(index.isValid() && m_actionsMenu) {
        const bool subItem = m_model->isSubItem(sourceIndex(index));
        m_actionsMenu->setItemState(0, true, false, false);
        m_actionsMenu->setItemState(1, !subItem, false, false);
        m_actionsMenu->setItemState(2, !subItem, false, false);
        m_actionsMenu->setItemState(3, !subItem, false, false);
        m_actionsMenu->setItemState(4, !subItem, false, false);
        m_actionsMenu->setItemState(6, !subItem, false, false);
        m_actionsMenu->show(position);
        m_list->acceptContextMenuEvent();
    } else if(m_newMenu) {
        m_newMenu->show(position);
        m_list->acceptContextMenuEvent();
    }
}

void ContentBrowser::onListActivated(const ModelIndex &index) {
    ModelIndex source = sourceIndex(index);
    if(!source.isValid()) {
        return;
    }
    TString path = m_model->path(source);
    if(m_model->isDirectory(source)) {
        setDirectory(path);
    } else {
        openEditor(path);
    }
}

void ContentBrowser::onTreeDropped(const TString &mimeType, const TString &data, const ModelIndex &index) {
    TString target = m_model->contentPath();
    if(index.isValid()) {
        ModelIndex source = m_treeProxy->mapToSource(index);
        if(!m_model->isDirectory(source)) {
            return;
        }
        target = m_model->path(source);
    }
    handleDrop(mimeType, data, target);
}

void ContentBrowser::onListDropped(const TString &mimeType, const TString &data, const ModelIndex &index) {
    TString target = m_currentDirectory;
    if(index.isValid()) {
        ModelIndex source = sourceIndex(index);
        if(!source.isValid() || !m_model->isDirectory(source)) {
            return;
        }
        target = m_model->path(source);
    }
    handleDrop(mimeType, data, target);
}

void ContentBrowser::handleDrop(const TString &mimeType, const TString &data, const TString &targetPath) {
    if(!Editor::assets() || !File::isDir(targetPath)) {
        return;
    }

    if(mimeType == kContentMimeType) {
        const TString contentRoot = m_model->contentPath();
        for(const TString &source : data.split(';')) {
            if(source.isEmpty() || !File::exists(source) || source == targetPath) {
                continue;
            }
            if(!source.startsWith(contentRoot + "/")) {
                aWarning() << "Ignoring a resource dropped from outside the project content directory:" << source;
                continue;
            }
            if(File::isDir(source) && targetPath.startsWith(source + "/")) {
                aWarning() << "A folder cannot be moved into itself or one of its subfolders:" << source;
                continue;
            }

            Url sourceUrl(source);
            TString destination = targetPath + "/" + sourceUrl.name();
            if(destination == source) {
                continue;
            }
            if(File::exists(destination)) {
                aWarning() << "Unable to move resource because the destination already exists:" << destination;
                continue;
            }
            Editor::assets()->renameResource(source, destination);
        }
    } else if(mimeType == kObjectMimeType) {
        for(const TString &object : data.split(';')) {
            if(object.isEmpty()) {
                continue;
            }
            if(object.indexOf(':') <= 0) {
                aWarning() << "Ignoring malformed object drag data.";
                continue;
            }
            Editor::assets()->makePrefab(object, targetPath);
        }
    }
}

void ContentBrowser::setDirectory(const TString &path) {
    if(!m_model || !File::isDir(path)) {
        return;
    }
    m_currentDirectory = path;
    updateListRoot();
    setImportSettings(nullptr);
    assetsSelected(nullptr);
}

void ContentBrowser::refresh() {
    if(!m_model) {
        return;
    }
    m_model->refresh();
    m_listProxy->setFilterFixedString(m_appliedFilter);
    m_treeProxy->setFilterFixedString(m_appliedFilter);
    setImportSettings(nullptr);
    assetsSelected(nullptr);
    if(!File::isDir(m_currentDirectory)) {
        m_currentDirectory = m_model->contentPath();
    }
    if(m_tree) {
        m_tree->setModel(m_treeProxy);
        m_tree->expandToDepth(0);
    }
    if(m_list) {
        m_list->setModel(m_listProxy);
    }
    m_listProxy->refresh();
    updateListRoot();
}

void ContentBrowser::updateListRoot() {
    m_listProxy->setRootPath(m_currentDirectory);
    m_listProxy->refresh();
    if(m_list) {
        m_list->setRootIndex(ModelIndex());
        m_list->refresh();
    }
}

ModelIndex ContentBrowser::currentIndex() const {
    return m_list ? m_list->currentIndex() : ModelIndex();
}

ModelIndex ContentBrowser::sourceIndex(const ModelIndex &index) const {
    return m_listProxy ? m_listProxy->mapToSource(index) : ModelIndex();
}

TString ContentBrowser::currentPath() const {
    ModelIndex index = sourceIndex(currentIndex());
    return index.isValid() ? m_model->path(index) : m_currentDirectory;
}

void ContentBrowser::showInExplorer() {
    if(!Process::openExplorer(currentPath())) {
        aWarning() << "Unable to show content in the file explorer:" << currentPath();
    }
}

void ContentBrowser::importFiles() {
    FileDialog dialog;
    dialog.setDirectory(StandardPaths::writableLocation(StandardPaths::DocumentsLocation));
    dialog.setWindowTitle("Select files to import");
    dialog.setMode(FileDialog::OpenFiles);
    StringList extensions;
    extensions.push_back("*.*");
    dialog.addFilter("All", extensions);
    if(!dialog.exec()) {
        return;
    }
    importDroppedFiles(dialog.getSelectedFiles());
}

void ContentBrowser::importDroppedFiles(const StringList &files) {
    if(!Editor::assets()) {
        aWarning() << "Unable to import files because the asset manager is unavailable.";
        return;
    }
    for(const TString &file : files) {
        if(!Editor::assets()->import(file, m_currentDirectory)) {
            aWarning() << "Unable to import asset:" << file;
        }
    }
}

Widget *ContentBrowser::commitRevert() {
    if(!m_settings || !m_commitImportButton || !m_revertImportButton) {
        return nullptr;
    }
    return m_importActions;
}

void ContentBrowser::createAsset(const TString &templatePath) {
    Url url(templatePath);
    TString name = TString("New") + url.baseName();
    TString suffix = url.suffix().isEmpty() ? TString() : TString(".") + url.suffix();
    AssetManager::findFreeName(name, m_currentDirectory, suffix);
    TString destination = m_currentDirectory + "/" + name + suffix;
    AssetConverter *converter = Editor::assets()->getConverter(destination);
    if(!converter) {
        aError() << "No asset converter is registered for:" << destination;
        return;
    }
    converter->createFromTemplate(destination);
    if(!File::exists(destination) || !Editor::assets()->pushToImport(destination)) {
        aError() << "Unable to create asset from template:" << templatePath;
        return;
    }
    Editor::assets()->directoryChanged(m_currentDirectory);
}

void ContentBrowser::renameCurrentAsset() {
    ModelIndex index = currentIndex();
    if(m_list && index.isValid() && !m_model->isSubItem(sourceIndex(index))) {
        m_list->edit(index);
    }
}

void ContentBrowser::deleteCurrentAsset() {
    if(m_model->isSubItem(sourceIndex(currentIndex()))) {
        return;
    }
    Message message;
    message.setIcon(Message::Question);
    message.setText("Delete Asset");
    message.setInformativeText("This action cannot be reverted. Do you want to delete the selected asset?");
    message.setStandardButtons(Message::Yes | Message::No);
    message.setDefaultButton(Message::No);
    if(message.exec() == Message::Yes) {
        Editor::assets()->removeResource(currentPath());
        setImportSettings(nullptr);
        assetsSelected(nullptr);
    }
}
