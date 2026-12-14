/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
*/
#ifndef BOOLEANEDIT_H
#define BOOLEANEDIT_H

#include <editor/propertyedit.h>

class CheckBox;
class Label;

class BooleanPropertyEditor : public PropertyEdit {
    A_OBJECT(BooleanPropertyEditor, PropertyEdit, Editor)
    A_METHODS(A_SLOT(BooleanPropertyEditor::onToggled))
    A_NOENUMS()
    A_NOPROPERTIES()
public:
    BooleanPropertyEditor();

    Variant data() const override;
    void setData(const Variant &data) override;
    void setMixedValue(bool mixed) override;

    static PropertyEdit *createEditor(uint32_t type, const TString &editor);

private:
    void onToggled(bool checked);

    CheckBox *m_checkBox = nullptr;
    Label *m_mixedLabel = nullptr;
};

#endif // BOOLEANEDIT_H
