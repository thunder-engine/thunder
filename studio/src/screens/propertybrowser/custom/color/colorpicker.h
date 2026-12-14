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
#ifndef COLORPICKER_H
#define COLORPICKER_H

#include <components/dialog.h>

#include <array>

class FloatInput;
class LineEdit;

class ColorPicker : public Dialog {
    A_OBJECT(ColorPicker, Dialog, Studio)
    A_METHODS(
        A_SLOT(ColorPicker::onChannelEdited),
        A_SLOT(ColorPicker::onHexEdited),
        A_SIGNAL(ColorPicker::colorChanged)
    )
    A_NOENUMS()
    A_NOPROPERTIES()
public:
    ColorPicker();
    ~ColorPicker() override;

    static ColorPicker *instance();

    Vector4 color() const;
    void setColor(const Vector4 &color);
    Object *colorChangedReceiver() const;
    void setColorChangedReceiver(Object *receiver, const char *slot);

    void colorChanged(const Vector4 &color);

private:
    void syncChannels();
    void onChannelEdited();
    void onHexEdited();
    TString colorToHex() const;
    bool colorFromHex(const TString &text, Vector4 &color) const;
    static int hexDigit(char character);
    float component(size_t index) const;
    void setComponent(size_t index, float value);

    Vector4 m_color;
    LineEdit *m_hexInput = nullptr;
    Object *m_receiver = nullptr;
    TString m_receiverSlot;
    std::array<FloatInput *, 4> m_channels{};
};

#endif // COLORPICKER_H
