/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#include "nextenumedit.h"

#include <components/button.h>
#include <components/menu.h>

#include <metaobject.h>
#include <metaproperty.h>

#include <vector>

EnumPropertyEditor::EnumPropertyEditor() :
        PropertyEdit(),
        m_enum(nullptr) {
    m_button = Widget::createWidget<Button>("EnumValue", this);
    m_menu = Widget::createWidget<Menu>("EnumChoices", m_button);
    if(m_button && m_menu) {
        m_button->setSize(Vector2(0.0f, 24.0f));
        m_button->setSubWidget(m_menu);
        addEditor(m_button);
        connect(m_button, _SIGNAL(clicked()), this, _SLOT(onButtonClicked()));
        connect(m_menu, _SIGNAL(triggered(int)), this, _SLOT(onMenuTriggered(int)));
    }
}

Variant EnumPropertyEditor::data() const {
    return Variant(m_value);
}

void EnumPropertyEditor::setData(const Variant &data) {
    if(data.isValid()) {
        m_value = data.toInt();
        updateLabel();
    }
}

void EnumPropertyEditor::setMixedValue(bool mixed) {
    PropertyEdit::setMixedValue(mixed);
    updateLabel();
}

void EnumPropertyEditor::setObjects(const Object::ObjectList &objects, const TString &property) {
    PropertyEdit::setObjects(objects, property);
    if(!m_hint.isEmpty()) {
        refreshOptions();
    }
}

void EnumPropertyEditor::setEditorHint(const TString &hint) {
    m_hint = hint;
    refreshOptions();
}

void EnumPropertyEditor::refreshOptions() {
    Object *object = editedObject();
    if(!m_menu || !object) {
        return;
    }
    TString name = PropertyEdit::propertyHint(m_hint, "enum=");
    if(name.isEmpty()) {
        const TString editor = PropertyEdit::propertyHint(m_hint, "editor=");
        if(editor != "Enum") {
            name = editor;
        }
    }
    if(name.isEmpty()) {
        const int propertyIndex = object->metaObject()->indexOfProperty(m_property.data());
        if(propertyIndex >= 0) {
            name = object->metaObject()->property(propertyIndex).type().name();
            if(name.startsWith("enum ")) {
                name = name.mid(5, name.length() - 5);
            }
        }
    }
    int index = object->metaObject()->indexOfEnumerator(name.data());
    if(index < 0 && !name.isEmpty()) {
        index = object->metaObject()->indexOfEnumerator(name.split("::").back().data());
    }
    if(index < 0) {
        return;
    }
    m_enum = object->metaObject()->enumerator(index);
    if(!m_values.empty()) {
        return;
    }
    for(int i = 0; i < m_enum.keyCount(); ++i) {
        const char *key = m_enum.key(i);
        if(key && key[0] != '_') {
            m_menu->addAction(key);
            m_values.push_back(m_enum.value(i));
        }
    }
    updateLabel();
}

void EnumPropertyEditor::updateLabel() {
    if(!m_button) {
        return;
    }
    if(m_mixedValue) {
        m_button->setText("Multiple Values");
    } else if(m_enum.isValid() && m_enum.valueToKey(m_value)) {
        m_button->setText(m_enum.valueToKey(m_value));
    } else {
        m_button->setText(TString::number(m_value));
    }
}

void EnumPropertyEditor::onButtonClicked() {
    if(m_menu) {
        m_menu->show(Vector2());
    }
}

void EnumPropertyEditor::onMenuTriggered(int index) {
    if(index >= 0 && static_cast<size_t>(index) < m_values.size()) {
        m_value = m_values[static_cast<size_t>(index)];
        updateLabel();
        editFinished();
    }
}

PropertyEdit *EnumPropertyEditor::createEditor(uint32_t type, const TString &editor) {
    if(editor == "Enum" || editor == "SelectionMode") {
        return new EnumPropertyEditor();
    }
    return nullptr;
}
