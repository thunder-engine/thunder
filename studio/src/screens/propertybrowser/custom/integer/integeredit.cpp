/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#include "integeredit.h"

#include <components/lineedit.h>
#include <log.h>
#include <metatype.h>

IntegerPropertyEditor::IntegerPropertyEditor() :
        PropertyEdit() {
    m_value = Widget::createWidget<LineEdit>("IntegerValue", this);
    if(m_value) {
        m_value->setSize(Vector2(0.0f, 24.0f));
        m_value->setAlignment(Alignment::Center | Alignment::Middle);
        m_value->setSelectAllOnFocus(true);
        addEditor(m_value);
        connect(m_value, _SIGNAL(editingFinished()), this, _SLOT(onEditingFinished()));
    }
}

Variant IntegerPropertyEditor::data() const {
    int value = 0;
    return m_value && parseInteger(m_value->text(), value) ? Variant(value) : Variant();
}

void IntegerPropertyEditor::setData(const Variant &data) {
    if(m_value && data.isValid()) {
        m_value->setText(TString::number(data.toInt()));
    }
}

void IntegerPropertyEditor::setMixedValue(bool mixed) {
    PropertyEdit::setMixedValue(mixed);
    if(m_value && mixed) {
        m_value->setText(TString());
        m_value->setPlaceholderText("Multiple Values");
    }
}

void IntegerPropertyEditor::onEditingFinished() {
    if(!data().isValid()) {
        aWarning() << "Invalid integer value for property" << propertyName();
        return;
    }
    editFinished();
}

PropertyEdit *IntegerPropertyEditor::createEditor(uint32_t type, const TString &editor) {
    if(type == MetaType::INTEGER) {
        return new IntegerPropertyEditor();
    }
    return nullptr;
}
