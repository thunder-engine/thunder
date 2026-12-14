/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#ifndef NEXTENUMEDIT_H
#define NEXTENUMEDIT_H

#include <editor/propertyedit.h>

#include <metaenum.h>

#include <vector>

class Button;
class Menu;

class EnumPropertyEditor : public PropertyEdit {
    A_OBJECT(EnumPropertyEditor, PropertyEdit, Editor)
    A_METHODS(
        A_SLOT(EnumPropertyEditor::onButtonClicked),
        A_SLOT(EnumPropertyEditor::onMenuTriggered)
    )
    A_NOENUMS()
    A_NOPROPERTIES()
public:
    EnumPropertyEditor();

    Variant data() const override;
    void setData(const Variant &data) override;
    void setMixedValue(bool mixed) override;
    void setObjects(const Object::ObjectList &objects, const TString &property) override;
    void setEditorHint(const TString &hint) override;

    static PropertyEdit *createEditor(uint32_t type, const TString &editor);

private:
    void refreshOptions();
    void updateLabel();
    void onButtonClicked();
    void onMenuTriggered(int index);

    Button *m_button = nullptr;
    Menu *m_menu = nullptr;
    MetaEnum m_enum;
    std::vector<int> m_values;
    TString m_hint;
    int m_value = 0;
};

#endif // NEXTENUMEDIT_H
