/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#include "booleanedit.h"

#include <components/checkbox.h>
#include <components/label.h>
#include <components/layout.h>

#include <metatype.h>

BooleanPropertyEditor::BooleanPropertyEditor() :
        PropertyEdit() {
    m_checkBox = Widget::createWidget<CheckBox>("BooleanValue", this);
    if(m_checkBox) {
        m_checkBox->setSize(Vector2(20.0f, 20.0f));
        m_checkBox->setHorizontalPolicy(Widget::Fixed);
        m_checkBox->setVerticalPolicy(Widget::Fixed);
        editorLayout()->addWidget(m_checkBox);
        connect(m_checkBox, _SIGNAL(toggled(bool)), this, _SLOT(onToggled(bool)));
    }
    m_mixedLabel = Widget::createWidget<Label>("MixedBooleanValue", this);
    if(m_mixedLabel) {
        m_mixedLabel->setText("Multiple Values");
        m_mixedLabel->setHorizontalPolicy(Widget::Expanding);
        m_mixedLabel->setVerticalPolicy(Widget::Fixed);
        m_mixedLabel->setVisible(false);
        editorLayout()->addWidget(m_mixedLabel);
    }
}

Variant BooleanPropertyEditor::data() const {
    return m_checkBox ? Variant(m_checkBox->isChecked()) : Variant();
}

void BooleanPropertyEditor::setData(const Variant &data) {
    if(m_checkBox && data.isValid()) {
        m_checkBox->blockSignals(true);
        m_checkBox->setChecked(data.toBool());
        m_checkBox->blockSignals(false);
    }
}

void BooleanPropertyEditor::setMixedValue(bool mixed) {
    PropertyEdit::setMixedValue(mixed);
    if(m_checkBox) {
        m_checkBox->setEnabled(!mixed);
        if(mixed) {
            m_checkBox->setChecked(false);
        }
    }
    if(m_mixedLabel) {
        m_mixedLabel->setVisible(mixed);
    }
}

void BooleanPropertyEditor::onToggled(bool checked) {
    A_UNUSED(checked);
    editFinished();
}

PropertyEdit *BooleanPropertyEditor::createEditor(uint32_t type, const TString &editor) {
    if(type == MetaType::BOOLEAN) {
        return new BooleanPropertyEditor();
    }
    return nullptr;
}
