/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#include "enablededit.h"

#include <components/checkbox.h>
#include <components/label.h>
#include <components/layout.h>

EnabledPropertyEditor::EnabledPropertyEditor() :
        m_checkBox(nullptr) {
    setSize(Vector2(20.0f, 24.0f));
    setHorizontalPolicy(Widget::Fixed);
    setVerticalPolicy(Widget::Fixed);
    editorLayout()->setCrossAlignment(Layout::CrossCenter);
    if(m_label) {
        m_label->setVisible(false);
    }

    m_checkBox = Widget::createWidget<CheckBox>("Enabled", this);
    if(m_checkBox) {
        m_checkBox->setSize(Vector2(20.0f, 20.0f));
        m_checkBox->setHorizontalPolicy(Widget::Fixed);
        m_checkBox->setVerticalPolicy(Widget::Fixed);
        editorLayout()->addWidget(m_checkBox);
    }
}

CheckBox *EnabledPropertyEditor::checkBox() const {
    return m_checkBox;
}

void EnabledPropertyEditor::setObjects(const Object::ObjectList &objects, const TString &property) {
    PropertyEdit::setObjects(objects, property);
    if(m_label) {
        m_label->setVisible(false);
    }
}

Variant EnabledPropertyEditor::data() const {
    return m_checkBox ? Variant(m_checkBox->isChecked()) : Variant();
}

void EnabledPropertyEditor::setData(const Variant &data) {
    if(m_checkBox && data.isValid()) {
        m_checkBox->blockSignals(true);
        m_checkBox->setChecked(data.toBool());
        m_checkBox->blockSignals(false);
    }
}

void EnabledPropertyEditor::setMixedValue(bool mixed) {
    PropertyEdit::setMixedValue(mixed);
    if(mixed && m_checkBox) {
        m_checkBox->setChecked(false);
    }
}
