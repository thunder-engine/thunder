/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    You may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#include "colorpicker.h"

#include <components/floatinput.h>
#include <components/label.h>
#include <components/layout.h>
#include <components/lineedit.h>

#include <editor/propertyedit.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <sstream>

#include <log.h>

ColorPicker::ColorPicker() :
        m_color(1.0f) {
    setName("SharedColorPicker");
    setSize(Vector2(240.0f, 180.0f));
    setPadding(Vector4(8.0f));
    setBackgroundColor(Vector4(0.16f, 0.16f, 0.16f, 1.0f));

    Layout *layout = new Layout;
    layout->setOrientation(Widget::Vertical);
    layout->setSpacing(4);
    setLayout(layout);

    Label *title = Widget::createWidget<Label>("ColorPickerTitle", this);
    if(title) {
        title->setText("Color");
        title->setSize(Vector2(0.0f, 20.0f));
        title->setHorizontalPolicy(Widget::Expanding);
        title->setVerticalPolicy(Widget::Fixed);
        layout->addWidget(title);
    } else {
        return;
    }

    static const char *names[] = {"Red", "Green", "Blue", "Alpha"};
    for(size_t i = 0; i < m_channels.size(); ++i) {
        Widget *row = Widget::createWidget<Widget>(TString(names[i]) + "Row", this);
        row->setSize(Vector2(0.0f, 24.0f));
        row->setHorizontalPolicy(Widget::Expanding);
        row->setVerticalPolicy(Widget::Fixed);

        Layout *rowLayout = new Layout;
        rowLayout->setOrientation(Widget::Horizontal);
        rowLayout->setSpacing(4);
        row->setLayout(rowLayout);
        layout->addWidget(row);

        Label *label = Widget::createWidget<Label>(TString(names[i]) + "Label", row);
        label->setText(names[i]);
        label->setSize(Vector2(32.0f, 24.0f));
        label->setAlign(Alignment::Right);
        label->setHorizontalPolicy(Widget::Fixed);
        label->setVerticalPolicy(Widget::Fixed);
        rowLayout->addWidget(label);

        FloatInput *channel = Widget::createWidget<FloatInput>(TString(names[i]) + "Value");
        channel->setSize(Vector2(0.0f, 24.0f));
        channel->setHorizontalPolicy(Widget::Expanding);
        channel->setVerticalPolicy(Widget::Fixed);
        rowLayout->addWidget(channel);
        m_channels[i] = channel;

        if(LineEdit *input = channel->input()) {
            input->setSelectAllOnFocus(true);
            connect(input, _SIGNAL(editingFinished()), this, _SLOT(onChannelEdited()));
            connect(input, _SIGNAL(focusOut()), this, _SLOT(onChannelEdited()));
        }
    }

    Widget *hexRow = Widget::createWidget<Widget>("HexRow", this);
    hexRow->setSize(Vector2(0.0f, 24.0f));
    hexRow->setHorizontalPolicy(Widget::Expanding);
    hexRow->setVerticalPolicy(Widget::Fixed);
    Layout *hexLayout = new Layout;
    hexLayout->setOrientation(Widget::Horizontal);
    hexLayout->setSpacing(4);
    hexRow->setLayout(hexLayout);
    layout->addWidget(hexRow);

    Label *hexLabel = Widget::createWidget<Label>("HexLabel", hexRow);
    hexLabel->setText("Hex");
    hexLabel->setSize(Vector2(32.0f, 24.0f));
    hexLabel->setAlign(Alignment::Right);
    hexLabel->setHorizontalPolicy(Widget::Fixed);
    hexLabel->setVerticalPolicy(Widget::Fixed);
    hexLayout->addWidget(hexLabel);

    m_hexInput = Widget::createWidget<LineEdit>("HexValue", hexRow);
    m_hexInput->setSize(Vector2(0.0f, 24.0f));
    m_hexInput->setHorizontalPolicy(Widget::Expanding);
    m_hexInput->setVerticalPolicy(Widget::Fixed);
    m_hexInput->setSelectAllOnFocus(true);
    m_hexInput->setPlaceholderText("#RRGGBB or #RRGGBBAA");
    hexLayout->addWidget(m_hexInput);
    connect(m_hexInput, _SIGNAL(editingFinished()), this, _SLOT(onHexEdited()));
    connect(m_hexInput, _SIGNAL(focusOut()), this, _SLOT(onHexEdited()));

    syncChannels();
}

ColorPicker::~ColorPicker() {

}

ColorPicker *ColorPicker::instance() {
    static ColorPicker colorPicker;
    return &colorPicker;
}

Vector4 ColorPicker::color() const {
    return m_color;
}

void ColorPicker::setColor(const Vector4 &color) {
    m_color = color;
    syncChannels();
}

Object *ColorPicker::colorChangedReceiver() const {
    return m_receiver;
}

void ColorPicker::setColorChangedReceiver(Object *receiver, const char *slot) {
    const TString nextSlot(slot ? slot : "");
    if(m_receiver == receiver && m_receiverSlot == nextSlot) {
        return;
    }

    if(m_receiver && !m_receiverSlot.isEmpty()) {
        Object::disconnect(this, _SIGNAL(colorChanged(Vector4)), m_receiver, m_receiverSlot.data());
    }
    m_receiver = receiver;
    m_receiverSlot = nextSlot;
    if(m_receiver && !m_receiverSlot.isEmpty() &&
       !Object::connect(this, _SIGNAL(colorChanged(Vector4)), m_receiver, m_receiverSlot.data())) {

        m_receiver = nullptr;
        m_receiverSlot.clear();
    }
}

void ColorPicker::colorChanged(const Vector4 &color) {
    emitSignal(_SIGNAL(colorChanged(Vector4)), Variant::fromValue(color));
}

void ColorPicker::syncChannels() {
    for(size_t i = 0; i < m_channels.size(); ++i) {
        if(m_channels[i]) {
            m_channels[i]->setValue(component(i));
        }
    }
    if(m_hexInput) {
        m_hexInput->setText(colorToHex());
    }
}

void ColorPicker::onChannelEdited() {
    LineEdit *input = dynamic_cast<LineEdit *>(sender());
    for(size_t i = 0; input && i < m_channels.size(); ++i) {
        if(!m_channels[i] || m_channels[i]->input() != input) {
            continue;
        }

        float value = 0.0f;
        if(!PropertyEdit::parseFloat(input->text(), value)) {
            m_channels[i]->setValue(component(i));
            return;
        }
        m_channels[i]->setValue(value);
        if(component(i) != value) {
            setComponent(i, value);
            if(m_hexInput) {
                m_hexInput->setText(colorToHex());
            }
            colorChanged(m_color);
        }
        return;
    }
}

void ColorPicker::onHexEdited() {
    if(sender() != m_hexInput) {
        return;
    }

    Vector4 color;
    if(!colorFromHex(m_hexInput->text(), color)) {
        aWarning() << "Invalid hexadecimal color value.";
        syncChannels();
        return;
    }

    const bool changed = m_color.x != color.x || m_color.y != color.y ||
                         m_color.z != color.z || m_color.w != color.w;
    m_color = color;
    syncChannels();
    if(changed) {
        colorChanged(m_color);
    }
}

TString ColorPicker::colorToHex() const {
    const auto toByte = [](float value) {
        return static_cast<int>(std::lround(std::max(0.0f, std::min(value, 1.0f)) * 255.0f));
    };

    std::ostringstream stream;
    stream << '#' << std::uppercase << std::hex << std::setfill('0')
           << std::setw(2) << toByte(m_color.x)
           << std::setw(2) << toByte(m_color.y)
           << std::setw(2) << toByte(m_color.z)
           << std::setw(2) << toByte(m_color.w);
    return TString(stream.str());
}

bool ColorPicker::colorFromHex(const TString &text, Vector4 &color) const {
    TString value = text.trimmed();
    if(value.startsWith("#")) {
        value.removeFirst();
    }
    if(value.length() != 6 && value.length() != 8) {
        return false;
    }

    uint8_t channels[4] = {0, 0, 0, 255};
    for(int i = 0; i < value.length() / 2; ++i) {
        const int high = hexDigit(value.at(i * 2));
        const int low = hexDigit(value.at(i * 2 + 1));
        if(high < 0 || low < 0) {
            return false;
        }
        channels[i] = static_cast<uint8_t>((high << 4) | low);
    }

    color = Vector4(channels[0] / 255.0f, channels[1] / 255.0f,
                    channels[2] / 255.0f, channels[3] / 255.0f);
    return true;
}

int ColorPicker::hexDigit(char character) {
    if(character >= '0' && character <= '9') {
        return character - '0';
    }
    if(character >= 'a' && character <= 'f') {
        return character - 'a' + 10;
    }
    if(character >= 'A' && character <= 'F') {
        return character - 'A' + 10;
    }
    return -1;
}

float ColorPicker::component(size_t index) const {
    switch(index) {
        case 0: return m_color.x;
        case 1: return m_color.y;
        case 2: return m_color.z;
        case 3: return m_color.w;
        default: return 0.0f;
    }
}

void ColorPicker::setComponent(size_t index, float value) {
    switch(index) {
        case 0: m_color.x = value; break;
        case 1: m_color.y = value; break;
        case 2: m_color.z = value; break;
        case 3: m_color.w = value; break;
        default: break;
    }
}
