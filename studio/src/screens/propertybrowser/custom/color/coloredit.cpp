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
#include "coloredit.h"
#include "colorpicker.h"

#include <components/button.h>

#include <log.h>
#include <metatype.h>

ColorPropertyEditor::ColorPropertyEditor() :
        m_color(1.0f) {
    m_button = Widget::createWidget<Button>("ColorValue", this);
    if(!m_button) {
        aError() << "Unable to create the color property editor button.";
        return;
    }

    m_button->setSize(Vector2(0.0f, 24.0f));
    connect(m_button, _SIGNAL(clicked()), this, _SLOT(onColorClicked()));
    addEditor(m_button);
}

ColorPropertyEditor::~ColorPropertyEditor() {
    ColorPicker *picker = ColorPicker::instance();
    if(picker && picker->colorChangedReceiver() == this) {
        picker->setColorChangedReceiver(nullptr, nullptr);
        picker->hide();
    }
}

Variant ColorPropertyEditor::data() const {
    return Variant(m_color);
}

void ColorPropertyEditor::setData(const Variant &data) {
    if(data.isValid() && data.userType() == MetaType::VECTOR4) {
        m_color = data.toVector4();
        if(m_button) {
            m_button->setBackgroundColor(m_color);
            m_button->setHighlightedColor(m_color + Vector4(0.05f));
        }
    }
}

void ColorPropertyEditor::setMixedValue(bool mixed) {
    PropertyEdit::setMixedValue(mixed);
    if(m_button) {
        m_button->setText(mixed ? TString("Multiple Values") : TString());
    }
}

void ColorPropertyEditor::onColorClicked() {
    if(!m_button) {
        return;
    }
    ColorPicker *picker = ColorPicker::instance();
    if(picker->isVisible() && picker->colorChangedReceiver() == this) {
        picker->hide();
        return;
    }

    picker->setColorChangedReceiver(this, _SLOT(onColorChanged(Vector4)));
    picker->setColor(m_color);
    picker->show(m_button);
}

void ColorPropertyEditor::onColorChanged(const Vector4 &color) {
    m_color = color;
    if(m_button) {
        m_button->setBackgroundColor(m_color);
        m_button->setHighlightedColor(m_color + Vector4(0.05f));
    }
    editFinished();
}

PropertyEdit *ColorPropertyEditor::createEditor(uint32_t type, const TString &editor) {
    if(type == MetaType::VECTOR4 && editor == "Color") {
        return new ColorPropertyEditor();
    }
    return nullptr;
}
