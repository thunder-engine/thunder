/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#ifndef ALIGNMENTEDIT_H
#define ALIGNMENTEDIT_H

#include <editor/propertyedit.h>

#include <vector>

class Button;

class AlignmentPropertyEditor : public PropertyEdit {
    A_OBJECT(AlignmentPropertyEditor, PropertyEdit, Editor)
    A_METHODS(A_SLOT(AlignmentPropertyEditor::onToggled))
    A_NOENUMS()
    A_NOPROPERTIES()
public:
    AlignmentPropertyEditor();

    Variant data() const override;
    void setData(const Variant &data) override;
    void setMixedValue(bool mixed) override;

    static PropertyEdit *createEditor(uint32_t type, const TString &editor);

private:
    void onToggled(bool checked);

    int m_value = 0;
    std::vector<Button *> m_buttons;
    std::vector<int> m_bits;
};

#endif // ALIGNMENTEDIT_H
