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
#include "abstractbutton.h"

#include "canvas.h"

#include "stylesheet.h"

#include <resources/material.h>

#include <timer.h>
#include <log.h>

namespace {
    const char *gBackgroundColor("backgroundColor");
    const char *gColor("mainColor");

    const char *gCssBackgroundColor("background-color");
}
/*!
    \class AbstractButton
    \brief The AbstractButton class represents a base class for interactive buttons in a graphical user interface.
    \inmodule Gui

    The AbstractButton class provides a foundation for creating interactive buttons within a graphical user interface.
    It allows customization of various visual properties and handles user interaction events.
    Internal methods are marked as internal and are intended for use within the framework rather than by external code.
*/

enum ButtonState {
    Idle,
    Hovered,
    Pressed
};

AbstractButton::AbstractButton() :
        m_highlightedColor(Vector4(0.6f, 0.6f, 0.6f, 1.0f)),
        m_pressedColor(Vector4(0.7f, 0.7f, 0.7f, 1.0f)),
        m_currentColor(m_backgroundColor),
        m_fadeStartColor(m_backgroundColor),
        m_fadeDuration(0.1f),
        m_currentFade(1.0f),
        m_hovered(false),
        m_checkable(false),
        m_checked(false),
        m_exclusive(false) {
}

AbstractButton::~AbstractButton() {

}
/*!
    \internal
*/
void AbstractButton::setHovered(bool hover, bool instant) {
    if(m_pressed) {
        m_hovered = hover;
        return;
    }

    if(m_hovered != hover) {
        if(!hover && instant) {
            updateBackgroundColor(m_checked ? m_pressedColor : m_backgroundColor);
            m_fadeStartColor = m_currentColor;
            m_currentFade = 1.0f;
        } else {
            m_fadeStartColor = m_currentColor;
            m_currentFade = 0.0f;
        }
        m_hovered = hover;
    }
}

void AbstractButton::setBackgroundColor(const Vector4 &color) {
    Frame::setBackgroundColor(color);
    if(!m_hovered && !m_pressed && m_currentFade >= 1.0f) {
        m_currentColor = color;
        m_fadeStartColor = color;
    }
}
/*!
    Returns the color used when the button is highlighted.
*/
Vector4 AbstractButton::highlightedColor() const {
    return m_highlightedColor;
}
/*!
    Sets the \a color used when the button is highlighted.
*/
void AbstractButton::setHighlightedColor(const Vector4 &color) {
    m_highlightedColor = color;
    repaint();
}
/*!
    Returns the color used when the button is pressed.
*/
Vector4 AbstractButton::pressedColor() const {
    return m_pressedColor;
}
/*!
    Sets the \a color used when the button is pressed.
*/
void AbstractButton::setPressedColor(const Vector4 &color) {
    m_pressedColor = color;
    repaint();
}
/*!
    Returns true if the button is checkable; otherwise, false.
*/
bool AbstractButton::isCheckable() const {
    return m_checkable;
}
/*!
    Sets whether the button is \a checkable.
*/
void AbstractButton::setCheckable(bool checkable) {
    m_checkable = checkable;
}
/*!
    Returns true if the button is checked; otherwise, false.
*/
bool AbstractButton::isChecked() const {
    return m_checked;
}
/*!
    Sets the \a checked state of the button.
*/
void AbstractButton::setChecked(bool checked) {
    m_checked = checked;

    updateBackgroundColor(checked ? m_pressedColor : m_backgroundColor);
    m_fadeStartColor = m_currentColor;
    m_currentFade = 1.0f;

    checkStateSet();

    toggled(m_checked);
}
/*!
    Returns true if the button is in exclusive mode; otherwise, false.
*/
bool AbstractButton::isExclusive() const {
    return m_exclusive;
}
/*!
    Sets whether the button is in \a exclusive mode.
*/
void AbstractButton::setExclusive(bool exclusive) {
    m_exclusive = exclusive;
}
/*!
    This signal is emitted when the button is pressed down.
*/
void AbstractButton::pressed() {
    emitSignal(_SIGNAL(pressed()));
}
/*!
    This signal is emitted when the button is activated (i.e., pressed down then released while the mouse cursor is inside the button).
*/
void AbstractButton::clicked() {
    emitSignal(_SIGNAL(clicked()));
}
/*!
    This signal is emitted whenever a checkable button changes its state. checked is true if the button is \a checked, or false if the button is unchecked.
*/
void AbstractButton::toggled(bool checked) {
    emitSignal(_SIGNAL(toggled(bool)), checked);
}
/*!
    \internal
    Internal method called to update the button's visual appearance and handle user interaction.
*/
void AbstractButton::update(const Vector2 &pos) {
    Widget::update(pos);

    setHovered(isHovered(pos));
    if(m_pressed && !Widget::isMouseButtonPressed(Input::MOUSE_LEFT)) {
        m_pressed = false;
    }

    Vector4 color(m_checked ? m_pressedColor : m_backgroundColor);
    if(m_pressed) {
        color = m_pressedColor;
    } else if(m_hovered) {
        color = m_highlightedColor;
    }

    if(m_currentFade < 1.0f) {
        m_currentFade += 1.0f / m_fadeDuration * Timer::deltaTime();
        m_currentFade = CLAMP(m_currentFade, 0.0f, 1.0f);

        updateBackgroundColor(MIX(m_fadeStartColor, color, m_currentFade));
    }
}

bool AbstractButton::onMouseDown(int x, int y) {
    A_UNUSED(x);
    A_UNUSED(y);
    m_pressed = true;
    m_fadeStartColor = m_currentColor;
    m_currentFade = 0.0f;
    Widget::setFocusWidget(this);
    if(m_checkable) {
        setChecked(!m_checked);
    }
    pressed();
    return true;
}

bool AbstractButton::onMouseUp(int x, int y) {
    A_UNUSED(x);
    A_UNUSED(y);
    const bool wasPressed = m_pressed;
    m_pressed = false;
    if(wasPressed && isHovered(mousePosition())) {
        m_fadeStartColor = m_currentColor;
        m_currentFade = 0.0f;
        clicked();
    }
    return true;
}
/*!
    \internal
    Internal method to handle the button's checked state, ensuring exclusivity in exclusive mode.
*/
void AbstractButton::checkStateSet() {
    if(m_exclusive && m_checked) {
        Widget *parent = parentWidget();
        if(parent) {
            for(Widget *sibling : parent->childWidgets()) {
                AbstractButton *button = dynamic_cast<AbstractButton *>(sibling);
                if(button && button != this && button->isExclusive()) {
                    button->setChecked(false);
                }
            }
        }
    }
}
/*!
    \internal
*/
int AbstractButton::stateIndex(const TString &state) {
    if(state == "hover") {
        return Hovered;
    } else if(state == "pressed") {
        return Pressed;
    }
    return -1;
}

void AbstractButton::applyStyle() {
    Frame::applyStyle();

    TString value = styleValue(gCssBackgroundColor, Hovered);
    if(!value.isEmpty()) {
        setHighlightedColor(StyleSheet::toColor(value));
    }

    value = styleValue(gCssBackgroundColor, Pressed);
    if(!value.isEmpty()) {
        setPressedColor(StyleSheet::toColor(value));
    }
}
/*!
    \internal
*/
void AbstractButton::updateBackgroundColor(const Vector4 &color) {
    m_currentColor = color;
    if(m_backgroundImage) {
        if(m_imageMaterial) {
            m_imageMaterial->setVector4(gColor, &color);
        }
    } else {
        if(m_frameMaterial) {
            m_frameMaterial->setVector4(gBackgroundColor, &color);
        }
    }
    repaint();
}
