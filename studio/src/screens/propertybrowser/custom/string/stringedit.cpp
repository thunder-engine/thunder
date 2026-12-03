/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#include "stringedit.h"

#include <components/lineedit.h>
#include <metatype.h>

StringPropertyEditor::StringPropertyEditor() :
        PropertyEdit() {
    m_value = Widget::createWidget<LineEdit>("StringValue", this);
    if(m_value) {
        m_value->setSize(Vector2(0.0f, 24.0f));
        m_value->setSelectAllOnFocus(true);
        addEditor(m_value);
        connect(m_value, _SIGNAL(editingFinished()), this, _SLOT(onEditingFinished()));
    }
}

Variant StringPropertyEditor::data() const {
    return m_value ? Variant(m_value->text()) : Variant();
}

void StringPropertyEditor::setData(const Variant &data) {
    if(m_value && data.isValid()) {
        m_value->setText(data.toString());
    }
}

void StringPropertyEditor::setMixedValue(bool mixed) {
    PropertyEdit::setMixedValue(mixed);
    if(m_value) {
        m_value->setPlaceholderText(mixed ? "Multiple Values" : TString());
        if(mixed) {
            m_value->setText(TString());
        }
    }
}

void StringPropertyEditor::onEditingFinished() {
    editFinished();
}

PropertyEdit *StringPropertyEditor::createEditor(uint32_t type, const TString &editor) {
    if(type == MetaType::STRING) {
        return new StringPropertyEditor();
    }
    return nullptr;
}
