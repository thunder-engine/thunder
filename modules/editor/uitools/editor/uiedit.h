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
#ifndef UIEDIT_H
#define UIEDIT_H

#include <editor/asseteditor.h>

#include <map>
#include <pugixml.hpp>

class Canvas;
class UiEditPreview;
class Menu;
class Widget;
class UiEditDocumentCommand;

class UiEdit : public AssetEditor {
    A_OBJECT(UiEdit, AssetEditor, Editor)
    A_METHODS(
        A_SLOT(UiEdit::onWidgetDuplicate),
        A_SLOT(UiEdit::onWidgetDelete),
        A_SLOT(UiEdit::onCutAction),
        A_SLOT(UiEdit::onCopyAction),
        A_SLOT(UiEdit::onPasteAction),
        A_SLOT(UiEdit::onCreateWidgetAction),
        A_SLOT(UiEdit::onCloseWidgetMenu),
        A_SLOT(UiEdit::onWidgetMenuDestroyed)
    )
    A_NOENUMS()
    A_NOPROPERTIES()

public:
    UiEdit();
    ~UiEdit() override;

    StringList suffixes() const override;
    StringList componentGroups() const override;
    TString assetType() const override;
    Object::ObjectList selected() const override;
    Menu *hierarchyContextMenu(Object *object) override;
    Menu *hierarchyMenu() override;
    bool isCopyActionAvailable() const;
    bool isPasteActionAvailable() const;

    void onCutAction() override;
    void onCopyAction() override;
    void onPasteAction() override;
    void onWidgetDuplicate();
    void onWidgetDelete();
    void onCreateWidgetAction();
    void onCloseWidgetMenu();
    void onWidgetMenuDestroyed();

protected:
    bool isModified() const override;
    void onActivated() override;
    void onObjectCreate(const TString &type) override;
    void onObjectsSelected(bool force) override;
    void onSelectionDeleted() override;
    void onObjectsChanged(const TString &property, const Variant &value) override;
    void loadAsset(AssetConverterSettings *settings) override;
    void saveAsset(const TString &path = TString()) override;
    void changeParent(const Object::ObjectList &objects, Object *parent, int position = -1) override;

private:
    friend class UiEditDocumentCommand;
    friend class UiEditPreview;
    friend class CreateWidget;
    friend class SelectWidgets;
    friend class ParentWidget;
    friend class PasteWidget;
    friend class DeleteObject;
    friend class ChangeProperty;

    void setSelection(Object *object);
    void wrapDocument();
    void commitChanged(const TString &before);
    void restoreDocument(const TString &data, const TString &selectionName);
    TString documentData() const;
    void saveElementHelper(pugi::xml_node &parent, Widget *widget) const;

    static TString propertyTag(const MetaProperty &property, const TString &tag);

private:
    std::map<TString, Widget *> m_widgets;
    Canvas *m_canvas;
    Widget *m_documentRoot;
    Menu *m_widgetMenu;
    Menu *m_addMenu;
    uint32_t m_selected;
    Variant m_copyData;
    TString m_source;
};

#endif // UIEDIT_H
