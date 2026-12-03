/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#include "floatedit.h"

#include <components/floatinput.h>
#include <log.h>
#include <metatype.h>

FloatPropertyEditor::FloatPropertyEditor() :
        PropertyEdit() {
    m_value = Widget::createWidget<FloatInput>("FloatValue");
    if(m_value) {
        m_value->setSize(Vector2(0.0f, 24.0f));
        addEditor(m_value);
        if(LineEdit *input = m_value->input()) {
            input->setSelectAllOnFocus(true);
            connect(input, _SIGNAL(editingFinished()), this, _SLOT(onEditingFinished()));
            connect(input, _SIGNAL(focusOut()), this, _SLOT(onEditingFinished()));
        }
    }
}

Variant FloatPropertyEditor::data() const {
    return m_value ? Variant(m_value->value()) : Variant();
}

void FloatPropertyEditor::setData(const Variant &data) {
    if(m_value && data.isValid()) {
        m_value->setValue(data.toFloat());
    }
}

void FloatPropertyEditor::setMixedValue(bool mixed) {
    PropertyEdit::setMixedValue(mixed);
    if(m_value && mixed) {
        //m_value->setText(TString());
        //m_value->setPlaceholderText("Multiple Values");
    }
}

void FloatPropertyEditor::onEditingFinished() {
    if(!data().isValid()) {
        aWarning() << "Invalid floating point value for property" << propertyName();
        return;
    }
    editFinished();
}

PropertyEdit *FloatPropertyEditor::createEditor(uint32_t type, const TString &editor) {
    if(type == MetaType::FLOAT) {
        return new FloatPropertyEditor();
    }
    return nullptr;
}
