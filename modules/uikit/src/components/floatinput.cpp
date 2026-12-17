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
#include "components/floatinput.h"

#include "button.h"
#include "lineedit.h"

#include <resources/sprite.h>

#include <sstream>

namespace {
    const char *gIncrease("increase");
    const char *gDecrease("decrease");
    const char *gInput("input");
    const float gButtonWidth = 20.0f;
};

/*!
    \class FloatInput
    \brief The FloatInput class represents a user interface element for entering and displaying floating-point values.
    \inmodule Gui

    The FloatInput class represents a user interface element designed for entering and displaying floating-point values.
    This class is used in graphical user interface (GUI) applications where users need to input decimal numbers, such as 3.14, 0.001, or -42.56.
*/

FloatInput::FloatInput() :
        m_value(0.0f),
        m_singleStep(1.0f),
        m_minimum(0.0f),
        m_maximum(99.99f) {
}
/*!
    Returns the current value of the FloatInput.
*/
float FloatInput::value() const {
    return m_value;
}
/*!
    Sets the \a value of the FloatInput within the specified minimum and maximum limits.
*/
void FloatInput::setValue(float value) {
    m_value = CLAMP(value, m_minimum, m_maximum);

    std::ostringstream ss;
    ss << m_value;
    LineEdit *text = static_cast<LineEdit *>(subWidget(gInput));
    if(text) {
        text->setText(ss.str());
    }
}
/*!
    Returns the minimum allowed value.
*/
float FloatInput::minimum() const {
    return m_minimum;
}
/*!
    Sets the \a minimum allowed value.
*/
void FloatInput::setMinimum(float minimum) {
    m_minimum = minimum;
}
/*!
    Returns the maximum allowed value.
*/
float FloatInput::maximum() const {
    return m_maximum;
}
/*!
    Sets the \a maximum allowed value.
*/
void FloatInput::setMaximum(float maximum) {
    m_maximum = maximum;
}
/*!
    Returns the single step value for incrementing or decrementing the FloatInput value.
*/
float FloatInput::singleStep() const {
    return m_singleStep;
}
/*!
    Sets the single \a step value for incrementing or decrementing the FloatInput value.
*/
void FloatInput::setSingleStep(float step) {
    m_singleStep = step;

    Button *increaseBtn = increaseButton();
    if(increaseBtn) {
        increaseBtn->setEnabled(m_singleStep != 0.0f);
    }

    Button *decreaseBtn = decreaseButton();
    if(decreaseBtn) {
        decreaseBtn->setEnabled(m_singleStep != 0.0f);
    }

    repaint();
}
/*!
    Returns the corners radiuses.
*/
Vector4 FloatInput::corners() const {
    return m_cornerRadius;
}
/*!
    Sets the \a corners radiuses.
*/
void FloatInput::setCorners(Vector4 corners) {
    m_cornerRadius = corners;

    const bool rounded = !m_buttonsVisible;
    LineEdit *edit = input();
    Button *decreaseBtn = decreaseButton();
    if(decreaseBtn) {
        Vector4 corners = m_cornerRadius;
        corners.y = corners.z = 0.0f;
        if(decreaseBtn->corners() != corners) {
            decreaseBtn->setCorners(corners);
        }
        if(edit) {
            Vector4 border(edit->border());
            border.y = 0.0f;
            decreaseBtn->setBorder(border);
            decreaseBtn->setBorderColor(edit->borderColor());
        }
    }

    Button *increaseBtn = increaseButton();
    if(increaseBtn) {
        Vector4 corners = m_cornerRadius;
        corners.x = corners.w = 0.0f;
        if(increaseBtn->corners() != corners) {
            increaseBtn->setCorners(corners);
        }
        if(edit) {
            Vector4 border(edit->border());
            border.w = 0.0f;
            increaseBtn->setBorder(border);
            increaseBtn->setBorderColor(edit->borderColor());
        }
    }

    if(edit) {
        Vector4 corners(rounded ? m_cornerRadius : Vector4(0.0f));
        if(edit->corners() != corners) {
            edit->setCorners(corners);
        }
    }
}
/*!
    Returns the increase value button.
*/
Button *FloatInput::increaseButton() const {
    return static_cast<Button *>(subWidget(gIncrease));
}
/*!
    Sets the increase value \a button.
*/
void FloatInput::setIncreaseButton(Button *button) {
    setSubWidget(button);
}
/*!
    Returns the decrease value button.
*/
Button *FloatInput::decreaseButton() const {
    return static_cast<Button *>(subWidget(gDecrease));
}
/*!
    Sets the decrease value \a button.
*/
void FloatInput::setDecreaseButton(Button *button) {
    setSubWidget(button);
}
/*!
    Returns the input field component.
*/
LineEdit *FloatInput::input() const {
    return static_cast<LineEdit *>(subWidget(gInput));
}
/*!
    Sets the \a input field component.
*/
void FloatInput::setInput(LineEdit *input) {
    setSubWidget(input);
}
/*!
    Slot method called when the increase button is clicked. Increments the FloatInput value.
*/
void FloatInput::onIncrease() {
    setValue(m_value + m_singleStep);
}
/*!
    Slot method called when the decrease button is clicked. Decrements the FloatInput value.
*/
void FloatInput::onDecrease() {
    setValue(m_value - m_singleStep);
}
/*!
    Slot method called when editing of the input text is finished. Updates the FloatInput value based on the entered text.
*/
void FloatInput::onEditingFinished() {
    LineEdit *current = input();
    if(current) {
        TString text = current->text();
        if(!text.isEmpty()) {
            setValue(text.toFloat());
        } else {
            setValue(value());
        }
    }
}

void FloatInput::update(const Vector2 &pos) {
    Widget::update(pos);

    const bool visible = isHovered(pos) || Widget::focusWidget() == input();
    if(m_buttonsVisible == visible) {
        return;
    }

    m_buttonsVisible = visible;
    if(Button *button = decreaseButton()) {
        button->setVisible(visible);
    }
    if(Button *button = increaseButton()) {
        button->setVisible(visible);
    }
    if(LineEdit *edit = input()) {
        const float buttonWidth = visible ? gButtonWidth : 0.0f;
        edit->setMargin(Vector4(0.0f, buttonWidth, 0.0f, buttonWidth));
    }
    setCorners(m_cornerRadius);
}

void FloatInput::applyStyle() {
    Widget::applyStyle();
    setCorners(m_cornerRadius);
}

/*!
    \internal
    Internal method to compose the FloatInput component, creating and setting up the buttons and input text.
*/
void FloatInput::composeComponent() {
    Widget::composeComponent();

    LineEdit *input = Widget::createWidget<LineEdit>(gInput, this);
    if(input) {
        connect(input, _SIGNAL(focusOut()), this, _SLOT(onEditingFinished()));
        connect(input, _SIGNAL(editingFinished()), this, _SLOT(onEditingFinished()));

        setValue(m_value);
        setInput(input);

        input->setAlignment(Alignment::Center | Alignment::Middle);
        input->setSize(Vector2(0.0f));
        input->setMargin(Vector4(0.0f));
        input->setAnchors(Vector2(0.0f), Vector2(1.0f));
    }

    Sprite *arrow = Engine::loadResource<Sprite>(".engine/ui.png/Arrow");

    Button *decreaseBtn = Widget::createWidget<Button>(gDecrease, this);
    if(decreaseBtn) {
        connect(decreaseBtn, _SIGNAL(clicked()), this, _SLOT(onDecrease()));

        decreaseBtn->setIconSize(Vector2(16.0f, 8.0f));
        setDecreaseButton(decreaseBtn);

        decreaseBtn->setIcon(arrow);
        decreaseBtn->setIconRotation(-90.0f);
        decreaseBtn->setSize(Vector2(gButtonWidth, 0.0f));
        decreaseBtn->setAnchors(Vector2(0.0f), Vector2(0.0f, 1.0f));
        decreaseBtn->setPivot(Vector2(0.0f));
        decreaseBtn->setVisible(false);
    }

    Button *increaseBtn = Widget::createWidget<Button>(gIncrease, this);
    if(increaseBtn) {
        connect(increaseBtn, _SIGNAL(clicked()), this, _SLOT(onIncrease()));

        increaseBtn->setIconSize(Vector2(16.0f, 8.0f));
        setIncreaseButton(increaseBtn);

        increaseBtn->setIcon(arrow);
        increaseBtn->setIconRotation(90.0f);
        increaseBtn->setSize(Vector2(gButtonWidth, 0.0f));
        increaseBtn->setAnchors(Vector2(1.0f, 0.0f), Vector2(1.0f));
        increaseBtn->setPivot(Vector2(1.0f, 1.0f));
        increaseBtn->setVisible(false);
    }

    setSize(Vector2(100.0f, 20.0f));
    setCorners(Vector4(4.0f));
}
