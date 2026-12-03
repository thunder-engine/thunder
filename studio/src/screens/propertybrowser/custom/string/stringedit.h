/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#ifndef STRINGEDIT_H
#define STRINGEDIT_H

#include <editor/propertyedit.h>

class LineEdit;

class StringPropertyEditor : public PropertyEdit {
    A_OBJECT(StringPropertyEditor, PropertyEdit, Editor)
    A_METHODS(A_SLOT(StringPropertyEditor::onEditingFinished))
    A_NOENUMS()
    A_NOPROPERTIES()
public:
    StringPropertyEditor();

    Variant data() const override;
    void setData(const Variant &data) override;
    void setMixedValue(bool mixed) override;

    static PropertyEdit *createEditor(uint32_t type, const TString &editor);

private:
    void onEditingFinished();

    LineEdit *m_value = nullptr;
};

#endif // STRINGEDIT_H
