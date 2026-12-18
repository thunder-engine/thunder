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
#ifndef CONTENTBROWSER_H
#define CONTENTBROWSER_H

#include <components/widget.h>
#include <object.h>
#include <abstractitemmodel.h>

#include <vector>

class AssetConverterSettings;
class Button;
class ContentTree;
class ContentTreeProxyModel;
class Frame;
class LineEdit;
class ListView;
class Menu;
class TreeView;

class ContentBrowser : public Widget {
    A_OBJECT(ContentBrowser, Widget, Editor)

    A_METHODS(
        A_SIGNAL(ContentBrowser::assetsSelected),
        A_SIGNAL(ContentBrowser::openEditor),
        A_SLOT(ContentBrowser::onDirectoryChanged),
        A_SLOT(ContentBrowser::onFilterButtonClicked),
        A_SLOT(ContentBrowser::onFilterMenuAboutToShow),
        A_SLOT(ContentBrowser::onNewMenuTriggered),
        A_SLOT(ContentBrowser::onActionMenuTriggered),
        A_SLOT(ContentBrowser::onImportSettingsUpdated),
        A_SLOT(ContentBrowser::onCommitImportSettings),
        A_SLOT(ContentBrowser::onRevertImportSettings),
        A_SLOT(ContentBrowser::onFilterMenuTriggered),
        A_SLOT(ContentBrowser::onTreeClicked),
        A_SLOT(ContentBrowser::onTreeActivated),
        A_SLOT(ContentBrowser::onListClicked),
        A_SLOT(ContentBrowser::onListContextMenuRequested),
        A_SLOT(ContentBrowser::onListActivated),
        A_SLOT(ContentBrowser::onTreeDropped),
        A_SLOT(ContentBrowser::onListDropped)
    )
    A_NOENUMS()
    A_NOPROPERTIES()

public:
    ContentBrowser();
    ~ContentBrowser() override;

    void assetsSelected(Object *settings);
    void openEditor(const TString &path);
    void importDroppedFiles(const StringList &files);

    Widget *commitRevert();

protected:
    void composeComponent() override;
    void update(const Vector2 &pos) override;

private:
    void onDirectoryChanged(const TString &path);
    void onFilterButtonClicked();
    void onFilterMenuAboutToShow();
    void onNewMenuTriggered(int index);
    void onActionMenuTriggered(int index);
    void onImportSettingsUpdated();
    void onCommitImportSettings();
    void onRevertImportSettings();
    void onFilterMenuTriggered(int index);
    void onTreeClicked(const ModelIndex &index);
    void onTreeActivated(const ModelIndex &index);
    void onListClicked(const ModelIndex &index);
    void onListContextMenuRequested(const Vector2 &position);
    void onListActivated(const ModelIndex &index);
    void onTreeDropped(const TString &mimeType, const TString &data, const ModelIndex &index);
    void onListDropped(const TString &mimeType, const TString &data, const ModelIndex &index);

    void setDirectory(const TString &path);
    void handleDrop(const TString &mimeType, const TString &data, const TString &targetPath);
    void refresh();
    void updateListRoot();
    ModelIndex currentIndex() const;
    ModelIndex sourceIndex(const ModelIndex &index) const;
    TString currentPath() const;
    void showInExplorer();
    void importFiles();
    void createAsset(const TString &templatePath);
    void renameCurrentAsset();
    void deleteCurrentAsset();
    void setImportSettings(AssetConverterSettings *settings);
    void updateImportActionState();

private:
    ContentTree *m_model;
    ContentTreeProxyModel *m_listProxy;
    ContentTreeProxyModel *m_treeProxy;
    AssetConverterSettings *m_settings;
    Button *m_filterButton;
    Widget *m_importActions;
    Button *m_commitImportButton;
    Button *m_revertImportButton;
    LineEdit *m_search;
    TreeView *m_tree;
    ListView *m_list;
    Menu *m_newMenu;
    Menu *m_actionsMenu;
    Menu *m_filterMenu;
    std::vector<TString> m_templatePaths;
    std::vector<TString> m_filterLabels;
    TString m_currentDirectory;
    TString m_appliedFilter;
    bool m_refreshPending;
};

#endif // CONTENTBROWSER_H
