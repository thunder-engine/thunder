/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#ifndef LOCALEEDIT_H
#define LOCALEEDIT_H

#include <editor/propertyedit.h>

#include <vector>

class Button;
class Menu;

class LocalePropertyEditor : public PropertyEdit {
    A_OBJECT(LocalePropertyEditor, PropertyEdit, Editor)
    A_METHODS(
        A_SLOT(LocalePropertyEditor::onButtonClicked),
        A_SLOT(LocalePropertyEditor::onMenuTriggered)
    )
    A_NOENUMS()
    A_NOPROPERTIES()
public:
    LocalePropertyEditor();

    Variant data() const override;
    void setData(const Variant &data) override;
    void setMixedValue(bool mixed) override;

    static PropertyEdit *createEditor(uint32_t type, const TString &editor);

private:
    void updateLabel();
    void onButtonClicked();
    void onMenuTriggered(int index);

    Button *m_button = nullptr;
    Menu *m_menu = nullptr;
    std::vector<TString> m_values;
    TString m_value = "en";
};

#endif // LOCALEEDIT_H
