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
#include "hierarchybrowser.h"

#include "objecthierarchymodel.h"

#include <button.h>
#include <canvas.h>
#include <layout.h>
#include <lineedit.h>
#include <menu.h>
#include <treeview.h>
#include <itemviewdelegate.h>

#include <engine.h>
#include <log.h>
#include <sortfilterproxymodel.h>

#include <algorithm>
#include <iterator>
#include <limits>
#include <stdexcept>

namespace {
    const TString kContentMimeType("text/content");
    const TString kObjectMimeType("text/object");

    bool isAncestor(const Object *object, const Object *candidate) {
        for(const Object *parent = candidate; parent; parent = parent->parent()) {
            if(parent == object) {
                return true;
            }
        }
        return false;
    }
}

class ObjectHierarchyFilterProxyModel : public SortFilterProxyModel {
protected:
    bool filterAcceptsRow(int sourceRow, const ModelIndex &sourceParent) const override {
        const TString filter = filterFixedString().toLower();
        return filter.isEmpty() || matchesRow(sourceRow, sourceParent, filter);
    }

private:
    bool matchesRow(int sourceRow, const ModelIndex &sourceParent, const TString &filter) const {
        ModelIndex index = sourceModel()->index(sourceRow, 0, sourceParent);
        if(!index.isValid()) {
            return false;
        }

        Object *object = Engine::findObject(index.internalId());
        if(sourceModel()->data(index, AbstractItemModel::DisplayRole).toString().toLower().contains(filter) ||
           (object && object->typeName().toLower().contains(filter))) {
            return true;
        }

        for(int row = 0; row < sourceModel()->rowCount(index); ++row) {
            if(matchesRow(row, index, filter)) {
                return true;
            }
        }
        return false;
    }
};

HierarchyBrowser::HierarchyBrowser() :
        EditorGadget(),
        m_editor(nullptr),
        m_model(new ObjectHierarchyModel),
        m_filter(new ObjectHierarchyFilterProxyModel),
        m_addButton(nullptr),
        m_addMenu(nullptr),
        m_contextMenu(nullptr),
        m_search(nullptr),
        m_treeView(nullptr),
        m_syncingSelection(false) {

    m_filter->setSourceModel(m_model);
    m_filter->setFilterCaseSensitivity(SortFilterProxyModel::CaseInsensitive);
    setIcon(Engine::loadResource<Sprite>(".editor/editor.png/Hierarchy"));
}

HierarchyBrowser::~HierarchyBrowser() {
    setCurrentEditor(nullptr);
    delete m_filter;
    delete m_model;
}

void HierarchyBrowser::onUpdated() {
    if(m_treeView) {
        m_treeView->refresh();
    }
    onEditorSelectionChanged();
}

void HierarchyBrowser::onSelectionChanged() {
    onEditorSelectionChanged();
}

Object::ObjectList HierarchyBrowser::selected() {
    Object::ObjectList objects;
    if(m_treeView) {
        for(const ModelIndex &selectedIndex : m_treeView->selectedIndexes()) {
            Object *object = Engine::findObject(selectedIndex.internalId());
            if(object) {
                objects.push_back(object);
            }
        }
    }
    return objects;
}

void HierarchyBrowser::onObjectsChanged(const TString &property, Variant value) {
    A_UNUSED(property);
    A_UNUSED(value);
}

void HierarchyBrowser::setCurrentEditor(AssetEditor *editor) {
    if(m_editor == editor) {
        return;
    }
    if(m_addMenu) {
        m_addMenu->hide();
        m_addMenu = nullptr;
    }
    if(m_contextMenu && m_contextMenu->isVisible()) {
        m_contextMenu->hide();
    }
    EditorGadget::setCurrentEditor(editor);
    if(m_editor) {
        disconnect(m_editor, _SIGNAL(objectsHierarchyChanged(Object *)), this, _SLOT(onObjectsHierarchyChanged(Object *)));
        disconnect(m_editor, _SIGNAL(selectionChanged()), this, _SLOT(onEditorSelectionChanged()));
        disconnect(m_editor, _SIGNAL(updated()), this, _SLOT(onEditorUpdated()));
        disconnect(m_editor, _SIGNAL(destroyed()), this, _SLOT(onEditorDestroyed()));
    }
    m_editor = editor;
    updateHierarchyDelegate();

    onObjectsHierarchyChanged(nullptr);
    if(m_editor) {
        m_addMenu = m_editor->hierarchyMenu();
        if(m_addButton && m_addMenu) {
            m_addButton->setSubWidget(m_addMenu);
        }
        connect(m_editor, _SIGNAL(objectsHierarchyChanged(Object *)), this, _SLOT(onObjectsHierarchyChanged(Object *)));
        connect(m_editor, _SIGNAL(selectionChanged()), this, _SLOT(onEditorSelectionChanged()));
        connect(m_editor, _SIGNAL(updated()), this, _SLOT(onEditorUpdated()));
        connect(m_editor, _SIGNAL(destroyed()), this, _SLOT(onEditorDestroyed()));
        m_editor->onActivated();
    }
}

void HierarchyBrowser::composeComponent() {
    Widget::composeComponent();

    Layout *layout = new Layout;
    layout->setOrientation(Widget::Vertical);
    layout->setSpacing(2);
    setLayout(layout);

    Widget *searchBar = Widget::createWidget<Widget>("searchBar", this);
    searchBar->setSize(Vector2(0.0f, 24.0f));
    searchBar->setHorizontalPolicy(Widget::Expanding);
    searchBar->setVerticalPolicy(Widget::Fixed);
    Layout *searchBarLayout = new Layout;
    searchBarLayout->setOrientation(Widget::Horizontal);
    searchBarLayout->setSpacing(2);
    searchBar->setLayout(searchBarLayout);
    layout->addWidget(searchBar);

    m_addButton = Widget::createWidget<Button>("AddObject", searchBar);
    if(m_addButton) {
        m_addButton->setIcon(Engine::loadResource<Sprite>(".engine/ui.png/Plus"));
        m_addButton->setSize(Vector2(24.0f, 24.0f));
        m_addButton->setHorizontalPolicy(Widget::Fixed);
        m_addButton->setVerticalPolicy(Widget::Fixed);
        m_addButton->setVisible(false);
        searchBarLayout->addWidget(m_addButton);
        connect(m_addButton, _SIGNAL(clicked()), this, _SLOT(onAddButtonClicked()));
    } else {
        aError() << "Unable to create the Add Object button.";
    }

    m_search = Widget::createWidget<LineEdit>("Search", this);
    m_search->setPlaceholderText("Search");
    m_search->setSize(Vector2(120.0f, 24.0f));
    m_search->setHorizontalPolicy(Widget::Expanding);
    m_search->setVerticalPolicy(Widget::Fixed);
    m_search->setIcon(Engine::loadResource<Sprite>(".editor/editor.png/Search"));
    searchBarLayout->addWidget(m_search);

    m_treeView = Widget::createWidget<TreeView>("HierarchyTree", this);
    if(!m_treeView) {
        aError() << "Unable to create the object hierarchy view.";
        return;
    }
    m_treeView->setHorizontalPolicy(Widget::Expanding);
    m_treeView->setVerticalPolicy(Widget::Expanding);
    m_treeView->setRowHeight(20);
    m_treeView->setIndentation(16);
    m_treeView->setSelectionMode(AbstractItemView::ExtendedSelection);
    m_treeView->setDragEnabled(true);
    m_treeView->setDragMimeType(kObjectMimeType);
    m_treeView->setDragOperation(Widget::DragMove);
    m_treeView->setDragDataRole(AbstractItemModel::UserRole);
    m_treeView->setAcceptDrops(true);
    m_treeView->setDropMimeTypes({kContentMimeType, kObjectMimeType});
    m_treeView->setDropIndicatorMimeType(kObjectMimeType);
    m_treeView->setModel(m_filter);
    updateHierarchyDelegate();
    connect(m_treeView, _SIGNAL(selectionChanged()), this, _SLOT(onTreeSelectionChanged()));
    connect(m_treeView, _SIGNAL(dropped(TString,TString,ModelIndex)), this,
            _SLOT(onHierarchyItemDropped(TString,TString,ModelIndex)));
    connect(m_treeView, _SIGNAL(contextMenuRequested(Vector2)),
            this, _SLOT(onTreeContextMenuRequested(Vector2)));
    layout->addWidget(m_treeView);
    rebuildHierarchy();
}

void HierarchyBrowser::update(const Vector2 &pos) {
    Widget::update(pos);
    if(!m_search || !m_treeView) {
        return;
    }
    TString filter = m_search->text().toLower().trimmed();
    if(filter != m_appliedFilter) {
        m_appliedFilter = filter;
        m_filter->setFilterFixedString(filter);
        rebuildHierarchy();
    }
}

void HierarchyBrowser::onObjectsHierarchyChanged(Object *root) {
    m_model->setRoot(root);
    if(m_addButton) {
        m_addButton->setVisible(root != nullptr && m_addMenu != nullptr);
    }
    rebuildHierarchy();
    onEditorSelectionChanged();
}

void HierarchyBrowser::onEditorSelectionChanged() {
    if(!m_model || !m_treeView) {
        return;
    }
    std::list<ModelIndex> selectedIndexes;
    if(m_editor) {
        for(Object *object : m_editor->selected()) {
            if(object) {
                const ModelIndex source = m_model->indexForObject(object);
                const ModelIndex proxy = m_filter->mapFromSource(source);
                if(proxy.isValid()) {
                    selectedIndexes.push_back(proxy);
                    m_treeView->expandToIndex(proxy);
                }
            }
        }
    }
    if(!selectedIndexes.empty()) {
        m_treeView->scrollToIndex(selectedIndexes.back());
    }
    m_syncingSelection = true;
    m_treeView->setSelectedIndexes(selectedIndexes);
    m_syncingSelection = false;
}

void HierarchyBrowser::onEditorUpdated() {
    onUpdated();
}

void HierarchyBrowser::onEditorDestroyed() {
    AssetEditor *editor = m_editor;
    m_editor = nullptr;
    updateHierarchyDelegate();
    if(m_contextMenu) {
        Menu *contextMenu = m_contextMenu;
        m_contextMenu = nullptr;
        disconnect(contextMenu, _SIGNAL(aboutToHide()), this, _SLOT(onContextMenuHidden()));
        disconnect(contextMenu, _SIGNAL(destroyed()), this, _SLOT(onContextMenuDestroyed()));
        contextMenu->hide();
        if(contextMenu->parentWidget() != editor) {
            delete contextMenu;
        }
    }
    if(m_addMenu) {
        m_addMenu->hide();
        delete m_addMenu;
        m_addMenu = nullptr;
    }
    if(m_addButton) {
        m_addButton->setVisible(false);
    }
    m_model->setRoot(nullptr);
    rebuildHierarchy();
    onEditorSelectionChanged();
}

void HierarchyBrowser::onTreeSelectionChanged() {
    if(!m_editor || !m_treeView || m_syncingSelection) {
        return;
    }

    Object::ObjectList objects = selected();
    const Object::ObjectList current = m_editor->selected();
    bool unchanged = current.size() == objects.size();
    if(unchanged) {
        auto currentObject = current.begin();
        auto selectedObject = objects.begin();
        for(; currentObject != current.end(); ++currentObject, ++selectedObject) {
            if(*currentObject != *selectedObject) {
                unchanged = false;
                break;
            }
        }
    }
    if(!unchanged) {
        objectsSelected(false);
    }
}

void HierarchyBrowser::onHierarchyItemDropped(const TString &mimeType, const TString &data,
                                               const ModelIndex &index) {
    if(mimeType == kObjectMimeType) {
        const ItemViewDelegate::DropIndicator dropIndicator = m_treeView->dropIndicator();
        const ModelIndex target = (dropIndicator == ItemViewDelegate::DropBefore ||
                                   dropIndicator == ItemViewDelegate::DropAfter) ?
                                 m_treeView->dropTargetIndex() : index;
        handleObjectDrop(data, target);
    } else {
        handleDrop(mimeType, data);
    }
}

void HierarchyBrowser::onAddButtonClicked() {
    if(m_addMenu && m_editor && m_addButton) {
        m_addMenu->setParent(m_addButton);
        m_addButton->setSubWidget(m_addMenu);
        m_addMenu->setItemState(0, true, false, false);
        m_addMenu->show(Vector2());
    }
}

void HierarchyBrowser::onTreeContextMenuRequested(const Vector2 &position) {
    if(!m_editor || !m_treeView) {
        return;
    }

    ModelIndex index = m_filter->mapToSource(m_treeView->currentIndex());
    Object *object = index.isValid() ? Engine::findObject(index.internalId()) : nullptr;
    if(!object) {
        return;
    }

    Menu *menu = m_editor->hierarchyContextMenu(object);
    if(!menu) {
        return;
    }

    if(m_contextMenu && m_contextMenu != menu && m_contextMenu->isVisible()) {
        m_contextMenu->hide();
    }

    m_contextMenu = menu;
    disconnect(menu, _SIGNAL(aboutToHide()), this, _SLOT(onContextMenuHidden()));
    disconnect(menu, _SIGNAL(destroyed()), this, _SLOT(onContextMenuDestroyed()));
    connect(menu, _SIGNAL(aboutToHide()), this, _SLOT(onContextMenuHidden()));
    connect(menu, _SIGNAL(destroyed()), this, _SLOT(onContextMenuDestroyed()));
    Canvas *rootCanvas = m_treeView->canvas();
    for(Widget *parent = rootCanvas ? rootCanvas->parentWidget() : nullptr; parent; parent = parent->parentWidget()) {
        if(Canvas *parentCanvas = dynamic_cast<Canvas *>(parent)) {
            rootCanvas = parentCanvas;
        }
    }
    if(!rootCanvas) {
        return;
    }

    menu->setParent(rootCanvas);
    menu->setAnchors(Vector2(0.0f), Vector2(0.0f));
    menu->setPivot(Vector2(0.0f, 1.0f));
    menu->show(Widget::mousePosition());
    m_treeView->acceptContextMenuEvent();
}

void HierarchyBrowser::onContextMenuHidden() {
    Menu *menu = dynamic_cast<Menu *>(sender());
    if(!menu) {
        return;
    }

    disconnect(menu, _SIGNAL(aboutToHide()), this, _SLOT(onContextMenuHidden()));
    disconnect(menu, _SIGNAL(destroyed()), this, _SLOT(onContextMenuDestroyed()));
    if(m_editor && menu->parentWidget() != m_editor) {
        menu->setParent(m_editor);
    }
    if(m_contextMenu == menu) {
        m_contextMenu = nullptr;
    }
}

void HierarchyBrowser::onContextMenuDestroyed() {
    if(sender() == m_contextMenu) {
        m_contextMenu = nullptr;
    }
}

bool HierarchyBrowser::onDrop(const TString &mimeType, const TString &data, int x, int y) {
    A_UNUSED(x);
    A_UNUSED(y);
    if(!m_model || !m_model->root() || mimeType != kContentMimeType) {
        return false;
    }
    handleDrop(mimeType, data);
    return true;
}

void HierarchyBrowser::rebuildHierarchy() {
    if(!m_treeView) {
        return;
    }
    m_treeView->setModel(m_filter);
    m_treeView->setSelectionMode(AbstractItemView::ExtendedSelection);
    if(m_appliedFilter.isEmpty()) {
        m_treeView->expandToDepth(0);
    } else {
        auto expandVisibleItems = [this](const auto &self, const ModelIndex &parent) -> void {
            const int count = m_filter->rowCount(parent);
            for(int row = 0; row < count; ++row) {
                const ModelIndex index = m_filter->index(row, 0, parent);
                if(index.isValid()) {
                    m_treeView->expandToIndex(index);
                    self(self, index);
                }
            }
        };
        expandVisibleItems(expandVisibleItems, ModelIndex());
    }
    onEditorSelectionChanged();
}

void HierarchyBrowser::updateHierarchyDelegate() {
    if(!m_treeView) {
        return;
    }

    m_treeView->setDelegate(m_editor ? m_editor->hierarchyDelegate() : nullptr);
}

void HierarchyBrowser::handleDrop(const TString &mimeType, const TString &data) {
    if(!m_editor || data.isEmpty()) {
        return;
    }

    if(mimeType == kContentMimeType) {
        for(const TString &path : data.split(';')) {
            if(!path.isEmpty()) {
                m_editor->onDropAsset(path, false);
            }
        }
    }
}

void HierarchyBrowser::handleObjectDrop(const TString &data, const ModelIndex &index) {
    if(!m_editor || !m_model->root() || data.isEmpty()) {
        return;
    }

    Object::ObjectList objects;
    for(const TString &entry : data.split(';')) {
        const int separator = entry.indexOf(':');
        if(separator <= 0) {
            aWarning() << "Ignoring malformed object drag data.";
            continue;
        }

        const TString id = entry.left(separator);
        bool validIdentifier = true;
        for(int i = 0; i < id.length(); ++i) {
            if(id.at(i) < '0' || id.at(i) > '9') {
                validIdentifier = false;
                break;
            }
        }
        if(!validIdentifier) {
            aWarning() << "Ignoring malformed object drag data.";
            continue;
        }

        size_t parsedUuid = 0;
        try {
            parsedUuid = id.toLong();
        } catch(const std::invalid_argument &) {
            aWarning() << "Ignoring malformed object drag data.";
            continue;
        } catch(const std::out_of_range &) {
            aWarning() << "Ignoring object drag data with an out-of-range identifier.";
            continue;
        }
        if(parsedUuid > std::numeric_limits<uint32_t>::max()) {
            aWarning() << "Ignoring object drag data with an out-of-range identifier.";
            continue;
        }

        const uint32_t uuid = static_cast<uint32_t>(parsedUuid);
        Object *object = Engine::findObject(uuid);
        if(object && m_model->indexForObject(object).isValid() &&
           std::find(objects.begin(), objects.end(), object) == objects.end()) {
            objects.push_back(object);
        }
    }
    if(objects.empty()) {
        return;
    }

    Object *parent = m_model->root();
    int position = -1;
    if(index.isValid()) {
        const ModelIndex sourceIndex = m_filter->mapToSource(index);
        Object *target = sourceIndex.isValid() ? Engine::findObject(sourceIndex.internalId()) : nullptr;
        if(!target) {
            return;
        }

        const ItemViewDelegate::DropIndicator dropIndicator = m_treeView->dropIndicator();
        if(dropIndicator == ItemViewDelegate::DropBefore ||
           dropIndicator == ItemViewDelegate::DropAfter) {
            parent = target->parent();
            if(!parent) {
                return;
            }

            const Object::ObjectList &siblings = parent->getChildren();
            auto targetPosition = std::find(siblings.begin(), siblings.end(), target);
            if(targetPosition == siblings.end() ||
               std::find(objects.begin(), objects.end(), target) != objects.end()) {
                return;
            }

            const int targetRow = static_cast<int>(std::distance(siblings.begin(), targetPosition));
            position = targetRow;
            const bool after = dropIndicator == ItemViewDelegate::DropAfter;
            for(Object *object : objects) {
                auto objectPosition = std::find(siblings.begin(), siblings.end(), object);
                if(objectPosition != siblings.end() &&
                   std::distance(siblings.begin(), objectPosition) < targetRow) {
                    --position;
                }
            }
            if(after) {
                ++position;
            }
            position = std::max(0, position);
        } else {
            parent = target;
        }
    }

    for(Object *object : objects) {
        if(object == parent || isAncestor(object, parent)) {
            aWarning() << "Ignoring an object drop that would create a hierarchy cycle.";
            return;
        }
    }

    m_editor->changeParent(objects, parent, position);
}
