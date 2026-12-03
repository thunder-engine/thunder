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
#ifndef HIERARCHYBROWSER_H
#define HIERARCHYBROWSER_H

#include <editor/editorgadget.h>
#include <object.h>
#include <editor/asseteditor.h>

class LineEdit;
class Button;
class Menu;
class TreeView;
class ObjectHierarchyModel;
class ObjectHierarchyFilterProxyModel;

class HierarchyBrowser : public EditorGadget {
    A_OBJECT(HierarchyBrowser, EditorGadget, Editor)

    A_METHODS(
        A_SLOT(HierarchyBrowser::onObjectsHierarchyChanged),
        A_SLOT(HierarchyBrowser::onUpdated),
        A_SLOT(HierarchyBrowser::onSelectionChanged),
        A_SLOT(HierarchyBrowser::onObjectsChanged),
        A_SLOT(HierarchyBrowser::onEditorSelectionChanged),
        A_SLOT(HierarchyBrowser::onEditorUpdated),
        A_SLOT(HierarchyBrowser::onEditorDestroyed),
        A_SLOT(HierarchyBrowser::onTreeSelectionChanged),
        A_SLOT(HierarchyBrowser::onHierarchyItemDropped),
        A_SLOT(HierarchyBrowser::onAddButtonClicked),
        A_SLOT(HierarchyBrowser::onTreeContextMenuRequested),
        A_SLOT(HierarchyBrowser::onContextMenuHidden),
        A_SLOT(HierarchyBrowser::onContextMenuDestroyed)
    )
    A_NOENUMS()
    A_NOPROPERTIES()

public:
    HierarchyBrowser();
    ~HierarchyBrowser() override;

    void setCurrentEditor(AssetEditor *editor) override;
    Object::ObjectList selected() override;
    void onUpdated() override;
    void onSelectionChanged() override;
    void onObjectsChanged(const TString &property, Variant value) override;

protected:
    void composeComponent() override;
    void update(const Vector2 &pos) override;
    bool onDrop(const TString &mimeType, const TString &data, int x, int y) override;

private:
    void onObjectsHierarchyChanged(Object *root);
    void onEditorSelectionChanged();
    void onEditorUpdated();
    void onEditorDestroyed();
    void onTreeSelectionChanged();
    void onHierarchyItemDropped(const TString &mimeType, const TString &data, const ModelIndex &index);
    void onAddButtonClicked();
    void onTreeContextMenuRequested(const Vector2 &position);
    void onContextMenuHidden();
    void onContextMenuDestroyed();

    void rebuildHierarchy();
    void updateHierarchyDelegate();
    void handleDrop(const TString &mimeType, const TString &data);
    void handleObjectDrop(const TString &data, const ModelIndex &index);

private:
    AssetEditor *m_editor;
    ObjectHierarchyModel *m_model;
    ObjectHierarchyFilterProxyModel *m_filter;
    Button *m_addButton;
    Menu *m_addMenu;
    Menu *m_contextMenu;
    LineEdit *m_search;
    TreeView *m_treeView;
    TString m_appliedFilter;
    bool m_syncingSelection;
};

#endif // HIERARCHYBROWSER_H
