/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#ifndef VECTOR4EDIT_H
#define VECTOR4EDIT_H

#include <editor/propertyedit.h>

#include <array>
#include <vector>

class LineEdit;

class Vector4Edit : public PropertyEdit {
    A_OBJECT(Vector4Edit, PropertyEdit, Editor)
    A_METHODS(
        A_SLOT(Vector4Edit::onEditingFinished),
        A_SLOT(Vector4Edit::onValueFocusIn),
        A_SLOT(Vector4Edit::onValueFocusOut)
    )
    A_NOENUMS()
    A_NOPROPERTIES()
public:
    Vector4Edit();

    Variant data() const override;
    void setData(const Variant &data) override;
    void setMixedValue(bool mixed) override;

    static PropertyEdit *createEditor(uint32_t type, const TString &editor);

private:
    void setComponents(uint32_t type);
    void setValueText(size_t index, bool precise);
    void updateValueFromText(size_t index);
    static TString formatVectorValue(float value, bool precise);
    void onEditingFinished();
    void onValueFocusIn();
    void onValueFocusOut();

private:
    uint32_t m_type;
    std::array<float, 4> m_exactValues;
    std::vector<LineEdit *> m_values;
};

PropertyEdit *createVector4PropertyEditor(uint32_t type, Widget *parent, const TString &editor);

#endif // VECTOR4EDIT_H
