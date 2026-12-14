/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#ifndef ARRAYEDIT_H
#define ARRAYEDIT_H

#include <editor/propertyedit.h>

#include <metatype.h>

#include <vector>

class Button;
class Frame;
class Layout;

class ArrayPropertyEditor : public PropertyEdit {
    A_OBJECT(ArrayPropertyEditor, PropertyEdit, Editor)
    A_METHODS(
        A_SLOT(ArrayPropertyEditor::onAddItem),
        A_SLOT(ArrayPropertyEditor::onRemoveItem),
        A_SLOT(ArrayPropertyEditor::onItemFinished)
    )
    A_NOENUMS()
    A_NOPROPERTIES()

public:
    ArrayPropertyEditor();

    void setObjects(const Object::ObjectList &objects, const TString &property) override;
    void setEditorHint(const TString &hint) override;
    Variant data() const override;
    void setData(const Variant &data) override;
    void setMixedValue(bool mixed) override;

    static PropertyEdit *createEditor(uint32_t type, const TString &editor);

private:
    TString itemEditorName() const;
    Variant defaultValue() const;
    void addItem(const Variant &value);
    void clearItems();
    void onAddItem();
    void onRemoveItem();
    void onItemFinished();

    Frame *m_itemsArea = nullptr;
    Layout *m_itemsLayout = nullptr;
    Button *m_addButton = nullptr;
    std::vector<PropertyEdit *> m_items;
    std::vector<Button *> m_removeButtons;
    TString m_hint;
    uint32_t m_itemType = MetaType::INVALID;
};

#endif // ARRAYEDIT_H
