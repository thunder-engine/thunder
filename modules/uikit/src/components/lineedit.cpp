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
#include "lineedit.h"

#include "label.h"
#include "frame.h"
#include "canvas.h"

#include <resources/mesh.h>
#include <resources/font.h>
#include <resources/material.h>
#include <resources/sprite.h>

#ifndef THUNDER_MOBILE
#include <clipboard.h>
#endif
#include <input.h>
#include <timer.h>
#include <pipelinecontext.h>

#include <algorithm>
#include <cmath>
#include <iterator>

#define HOLD_TIME 0.1f

namespace {
    const char *gTexture("mainTexture");
    const char *gColor("mainColor");
    const char *gOverride("mainTexture");

    const char *gDefaultFont(".engine/DefaultFont.shader");
    const char *gDefaultSprite(".engine/DefaultSprite.shader");
}

/*!
    \class LineEdit
    \brief The LineEdit class is a UI component that allows users to input text.
    \inmodule Gui

    The LineEdit class provides a user interface for text input, supporting text editing, cursor positioning, and input handling.
    It inherits functionality from the Widget class and extends it to handle text-related features and animations.
*/

LineEdit::LineEdit() :
        m_textColor(1.0f, 1.0f, 1.0f, 1.0f),
        m_selectionColor(0.01f, 0.47f, 0.74f, 1.0f),
        m_cursorMaterial(nullptr),
        m_selectionMaterial(nullptr),
        m_fontMaterial(nullptr),
        m_iconMaterial(nullptr),
        m_font(nullptr),
        m_textMesh(Engine::objectCreate<Mesh>()),
        m_iconMesh(Engine::objectCreate<Mesh>()),
        m_iconSize(16.0f),
        m_cursorPosition(0),
        m_selectionAnchor(0),
        m_fontSize(12),
        m_alignment(Alignment::Left | Alignment::Middle),
        m_textScroll(0.0f),
        m_cursorBlinkRate(0.85f),
        m_cursorBlinkCurrent(0.0f),
        m_cursorRepeatHold(0.0f),
        m_hovered(false),
        m_focused(false),
        m_cursorVisible(false),
        m_mouseSelecting(false),
        m_selectAllOnFocus(false),
        m_textDirty(true),
        m_dirtyIcon(true) {

    setBackgroundColor(Vector4(0.38f, 0.38f, 0.38f, 1.0f));
    m_textMesh->makeDynamic();

    const Vector4 color(1.0f);

    Material *fontMaterial = Engine::loadResource<Material>(gDefaultFont);
    if(fontMaterial) {
        m_fontMaterial = fontMaterial->createInstance();
        m_fontMaterial->setVector4(gColor, &color);
        fontMaterial->subscribe(&LineEdit::materialUpdated, this);
    }

    Material *cursorMaterial = Engine::loadResource<Material>(gDefaultSprite);
    if(cursorMaterial) {
        m_cursorMaterial = cursorMaterial->createInstance();
        m_selectionMaterial = cursorMaterial->createInstance();
        m_cursorMaterial->setTexture(gTexture, PipelineContext::whiteTexture());
        m_selectionMaterial->setTexture(gTexture, PipelineContext::whiteTexture());
        m_cursorMaterial->setVector4(gColor, &color);
        m_selectionMaterial->setVector4(gColor, &m_selectionColor);
        cursorMaterial->subscribe(&LineEdit::materialUpdated, this);
    }

    Material *spriteMaterial = Engine::loadResource<Material>(gDefaultSprite);
    if(spriteMaterial) {
        m_iconMaterial = spriteMaterial->createInstance();
        m_iconMaterial->setVector4(gColor, &color);
        spriteMaterial->subscribe(&LineEdit::materialUpdated, this);
    }

    m_cursorTransform.scale(Vector3(2.0f, 16.0f, 1.0f));
}

LineEdit::~LineEdit() {
    if(m_font) {
        m_font->unsubscribe(this);
    }
    if(m_fontMaterial) {
        m_fontMaterial->material()->unsubscribe(this);
    }
    if(m_cursorMaterial) {
        m_cursorMaterial->material()->unsubscribe(this);
    }
    if(m_selectionMaterial) {
        m_selectionMaterial->material()->unsubscribe(this);
    }
    if(m_iconMaterial) {
        m_iconMaterial->material()->unsubscribe(this);
    }

    delete m_textMesh;
    delete m_iconMesh;
    delete m_fontMaterial;
    delete m_cursorMaterial;
    delete m_selectionMaterial;
    delete m_iconMaterial;
}
/*!
    \internal
*/
void LineEdit::draw() {
    Canvas *canvas = LineEdit::canvas();
    const bool showingPlaceholder = m_text.isEmpty() && !m_placeholderText.isEmpty();
    const TString &displayText = showingPlaceholder ? m_placeholderText : m_text;
    const float iconInset = icon() ? m_iconSize.x + 4.0f : 0.0f;

    if(m_textDirty && m_font && m_fontMaterial) {
        const Vector4 color = showingPlaceholder ? Vector4(0.6f, 0.6f, 0.6f, 1.0f) : m_textColor;
        const Vector4 insets = border() + padding();
        const Vector2 boundaries(MAX(0.0f, size().x - insets.y - insets.w - iconInset), size().y);
        const Font::Settings settings = {m_fontSize, m_alignment, 0, color, boundaries};
        m_font->composeMesh(m_textMesh, displayText, settings);

        m_fontMaterial->setTexture(gTexture, m_font->page());

        m_textDirty = false;
    }

    // Draw background
    Frame::draw();

    if(icon() && m_iconMaterial) {
        if(m_dirtyIcon) {
            m_iconMaterial->setTexture(gOverride, icon()->texture());
            m_dirtyIcon = false;
        }
        Mesh *iconMesh = icon()->composeMesh(m_iconMesh, Sprite::Simple, m_iconSize);
        if(iconMesh) {
            Vector2 nativeSize(iconMesh->bound().extent.x * 2.0f,
                               iconMesh->bound().extent.y * 2.0f);
            Matrix4 transform(worldTransform());
            transform[12] += border().w + padding().w + m_iconSize.x * 0.5f;
            transform[13] += size().y * 0.5f;
            Matrix4 scale;
            if(nativeSize.x > 0.0f) {
                scale[0] = m_iconSize.x / nativeSize.x;
            }
            if(nativeSize.y > 0.0f) {
                scale[5] = m_iconSize.y / nativeSize.y;
            }
            m_iconMaterial->setTransform(transform * scale, 0, hash());
            canvas->drawMesh(iconMesh, m_iconMaterial);
        }
    }

    canvas->setClipRegion(clipRegion());

    const Vector4 insets = border() + padding();
    const float contentWidth = MAX(0.0f, size().x - insets.y - insets.w - iconInset);
    const float cursorPosition = cursorAt(m_cursorPosition);
    m_textScroll = 0.0f;
    const float leftInset = insets.w + iconInset;
    const float rightInset = leftInset + contentWidth;
    float cursorX = leftInset + horizontalAlignmentOffset() + cursorPosition;
    if(m_focused && cursorX > rightInset) {
        m_textScroll = rightInset - cursorX;
    } else if(m_focused && cursorX < leftInset) {
        m_textScroll = leftInset - cursorX;
    }
    m_cursorTransform[12] = cursorPosition + textOffset();
    const float verticalOffset = (insets.z - insets.x) * 0.5f;

    const Vector3Vector &vertices = m_textMesh->vertices();
    float cursorY = size().y * 0.5f;
    if(m_font && !m_text.isEmpty() && !vertices.empty()) {
        float minY = vertices.front().y;
        float maxY = minY;
        for(const Vector3 &vertex : vertices) {
            minY = MIN(minY, vertex.y);
            maxY = MAX(maxY, vertex.y);
        }
        cursorY = (minY + maxY) * 0.5f;
    }
    cursorY += verticalOffset;

    const int32_t selectionStart = MIN(m_cursorPosition, m_selectionAnchor);
    const int32_t selectionEnd = MAX(m_cursorPosition, m_selectionAnchor);
    if(m_focused && selectionStart != selectionEnd && m_selectionMaterial && m_font) {
        const float start = cursorAt(selectionStart) + textOffset();
        const float end = cursorAt(selectionEnd) + textOffset();
        const float width = end - start;
        if(width > 0.0f) {
            Matrix4 selectionTransform;
            selectionTransform.scale(Vector3(width, m_cursorTransform[5], 1.0f));
            selectionTransform[12] = (start + end) * 0.5f;
            selectionTransform[13] = cursorY;

            uint32_t hash = LineEdit::hash();
            Mathf::hashCombine(hash, selectionTransform[12]);
            Mathf::hashCombine(hash, selectionTransform[13]);
            Mathf::hashCombine(hash, width);
            m_selectionMaterial->setTransform(worldTransform() * selectionTransform, 0, hash);
            canvas->drawMesh(PipelineContext::defaultPlane(), m_selectionMaterial);
        }
    }
    // Draw text
    if(m_fontMaterial && !displayText.isEmpty()) {
        Matrix4 m(worldTransform());
        m[12] += border().w + padding().w + iconInset + m_textScroll;
        m[13] += verticalOffset;

        Matrix4 textTransform(canvas ? canvas->snapTextTransform(m) : m);
        uint32_t hash = LineEdit::hash();
        Mathf::hashCombine(hash, textTransform[12]);
        Mathf::hashCombine(hash, textTransform[13]);

        m_fontMaterial->setTransform(textTransform, 0, hash);
        canvas->drawMesh(m_textMesh, m_fontMaterial);
    }

    // Draw cursor
    if(m_cursorVisible && m_cursorMaterial) {
        m_cursorTransform[13] = cursorY;

        uint32_t hash = LineEdit::hash();
        Mathf::hashCombine(hash, m_cursorTransform[12]);
        Mathf::hashCombine(hash, m_cursorTransform[13]);
        m_cursorMaterial->setTransform(worldTransform() * m_cursorTransform, 0, hash);
        canvas->drawRect(m_cursorMaterial, nullptr);
    }
    canvas->disableClip();
}
/*!
    Returns the current text entered into the TextInput.
*/
TString LineEdit::text() const {
    return m_text;
}

int LineEdit::alignment() const {
    return m_alignment;
}

void LineEdit::setAlignment(int alignment) {
    if(m_alignment != alignment) {
        m_alignment = alignment;
        m_textDirty = true;
        recalcCursor();
        repaint();
    }
}
/*!
    Sets the \a text in the TextInput.
*/
void LineEdit::setText(const TString &text) {
    m_text = text;
    m_textDirty = true;
    const int32_t textLength = static_cast<int32_t>(m_text.toUtf32().size());
    if(m_cursorPosition == 0) {
        m_cursorPosition = textLength;
    } else {
        m_cursorPosition = std::min(m_cursorPosition, textLength);
    }
    m_selectionAnchor = m_cursorPosition;
    recalcCursor();
    repaint();
}

void LineEdit::selectAll() {
    m_selectionAnchor = 0;
    m_cursorPosition = static_cast<int32_t>(m_text.toUtf32().size());
    recalcCursor();
    m_cursorVisible = true;
    m_cursorBlinkCurrent = 0.0f;
    repaint();
}

bool LineEdit::selectAllOnFocus() const {
    return m_selectAllOnFocus;
}

void LineEdit::setSelectAllOnFocus(bool enable) {
    m_selectAllOnFocus = enable;
}

/*!
    Returns the font which will be used to draw a text.
*/
TString LineEdit::placeholderText() const {
    return m_placeholderText;
}

void LineEdit::setPlaceholderText(const TString &text) {
    if(m_placeholderText != text) {
        m_placeholderText = text;
        m_textDirty = true;
        repaint();
    }
}

Font *LineEdit::font() const {
    return m_font;
}
/*!
    Changes the \a font which will be used to draw a text.
*/
void LineEdit::setFont(Font *font) {
    if(m_font != font) {
        if(m_font) {
            m_font->unsubscribe(this);
        }

        m_font = font;
        if(m_font) {
            m_font->subscribe(&LineEdit::fontUpdated, this);
        }

        m_textDirty = true;
        repaint();
    }
}
/*!
    Returns color of the text.
*/
Vector4 LineEdit::textColor() const {
    return m_textColor;
}
/*!
    Sets the \a color of the text.
*/
void LineEdit::setTextColor(const Vector4 &color) {
    m_textColor = color;
    m_textDirty = true;
    repaint();
}

Vector2 LineEdit::iconSize() const {
    return m_iconSize;
}

void LineEdit::setIconSize(const Vector2 &size) {
    if(m_iconSize != size) {
        m_iconSize = size;
        m_dirtyIcon = true;
        repaint();
    }
}

void LineEdit::iconChanged() {
    m_dirtyIcon = true;
    Widget::iconChanged();
}

void LineEdit::applyStyle() {
    Frame::applyStyle();

    bool pixels;
    const char *gCssIconSize("icon-size");
    m_iconSize = styleBlock2Length(gCssIconSize, m_iconSize, pixels);
    m_dirtyIcon = true;
    repaint();
}

/*!
    \brief Called when the component receives focus.
    Emits a signal indicating focus has been gained.
*/
void LineEdit::focusIn() {
    emitSignal(_SIGNAL(focusIn()));
}
/*!
    \brief Called when the component loses focus.
    Emits a signal indicating focus has been lost.
*/
void LineEdit::focusOut() {
    emitSignal(_SIGNAL(focusOut()));
}
/*!
    \brief Called when editing is finished (Enter key pressed).
    Emits a signal indicating editing has completed.
*/
void LineEdit::editingFinished() {
    emitSignal(_SIGNAL(editingFinished()));
}

void LineEdit::editingCanceled() {
    emitSignal(_SIGNAL(editingCanceled()));
}
/*!
    \internal
    Overrides the update method to handle text input and cursor animation.
*/
void LineEdit::update(const Vector2 &pos) {
    if(Widget::focusWidget() == this) {
        if(!m_focused) {
            focusIn();
            m_focused = true;
            m_cursorVisible = true;
            repaint();
        }

        bool breakCursorFlashing = false;
        if(Widget::isKeyDown(Input::KEY_ESCAPE)) {
            editingCanceled();
        } else if(Widget::isKeyDown(Input::KEY_ENTER) || Widget::isKeyDown(Input::KEY_KP_ENTER)) {
            editingFinished();
        } else {
            const bool shift = Widget::isShiftPressed();
            const bool control = Widget::isControlPressed();
            const bool super = Widget::isKeyPressed(Input::KEY_LEFT_SUPER) ||
                               Widget::isKeyPressed(Input::KEY_RIGHT_SUPER);
            const bool command = control || super;
            const int32_t textLength = static_cast<int32_t>(m_text.toUtf32().size());

            if(command && Widget::isKeyDown(Input::KEY_A)) {
                m_selectionAnchor = 0;
                m_cursorPosition = textLength;
                recalcCursor();
                breakCursorFlashing = true;
            }
#ifndef THUNDER_MOBILE
            if(command && (Widget::isKeyDown(Input::KEY_C) || Widget::isKeyDown(Input::KEY_X))) {
                if(hasSelection()) {
                    const std::u32string text = m_text.toUtf32();
                    const int32_t start = MIN(m_cursorPosition, m_selectionAnchor);
                    const int32_t end = MAX(m_cursorPosition, m_selectionAnchor);
                    const TString selected = TString::fromUtf32(text.substr(start, end - start));
                    if(Clipboard::setText(selected) && Widget::isKeyDown(Input::KEY_X)) {
                        std::u32string editedText = text;
                        editedText.erase(start, end - start);
                        replaceText(editedText, start);
                        breakCursorFlashing = true;
                    }
                }
            } else if(command && Widget::isKeyDown(Input::KEY_V)) {
                const std::u32string pasted = Clipboard::text().toUtf32();
                std::u32string inserted;
                std::copy_if(pasted.begin(), pasted.end(), std::back_inserter(inserted),
                             [](char32_t character) { return character >= 32; });
                if(!inserted.empty()) {
                    std::u32string editedText = m_text.toUtf32();
                    const int32_t start = MIN(m_cursorPosition, m_selectionAnchor);
                    const int32_t end = MAX(m_cursorPosition, m_selectionAnchor);
                    editedText.erase(start, end - start);
                    editedText.insert(start, inserted);
                    replaceText(editedText, start + static_cast<int32_t>(inserted.size()));
                    breakCursorFlashing = true;
                } else if(hasSelection()) {
                    std::u32string editedText = m_text.toUtf32();
                    const int32_t start = MIN(m_cursorPosition, m_selectionAnchor);
                    const int32_t end = MAX(m_cursorPosition, m_selectionAnchor);
                    editedText.erase(start, end - start);
                    replaceText(editedText, start);
                    breakCursorFlashing = true;
                }
            }
#endif

            const bool backspace = Widget::isKeyPressed(Input::KEY_BACKSPACE);
            const bool deleteForward = Widget::isKeyPressed(Input::KEY_DELETE);
            const bool left = Widget::isKeyPressed(Input::KEY_LEFT);
            const bool right = Widget::isKeyPressed(Input::KEY_RIGHT);
            const bool editingKeyHeld = backspace || deleteForward || left || right;
            if(editingKeyHeld) {
                if(m_cursorRepeatHold <= 0.0f) {
                    if(backspace || deleteForward) {
                        std::u32string text = m_text.toUtf32();
                        int32_t start = MIN(m_cursorPosition, m_selectionAnchor);
                        int32_t end = MAX(m_cursorPosition, m_selectionAnchor);
                        if(start == end) {
                            if(backspace && start > 0) {
                                --start;
                            } else if(deleteForward && end < static_cast<int32_t>(text.size())) {
                                ++end;
                            }
                        }
                        if(start != end) {
                            text.erase(start, end - start);
                            replaceText(text, start);
                        }
                    } else {
                        int32_t target = m_cursorPosition;
                        if(!shift && hasSelection()) {
                            target = left ? MIN(m_cursorPosition, m_selectionAnchor) :
                                             MAX(m_cursorPosition, m_selectionAnchor);
                        } else {
                            target += left ? -1 : 1;
                        }
                        setCursorPosition(target, shift);
                    }
                    m_cursorRepeatHold = HOLD_TIME;
                    breakCursorFlashing = true;
                } else {
                    m_cursorRepeatHold -= Timer::deltaTime();
                }
            } else if(Widget::isKeyUp(Input::KEY_BACKSPACE) || Widget::isKeyUp(Input::KEY_DELETE) ||
                      Widget::isKeyUp(Input::KEY_LEFT) || Widget::isKeyUp(Input::KEY_RIGHT)) {
                m_cursorRepeatHold = 0.0f;
            }

            if(Widget::isKeyDown(Input::KEY_HOME)) {
                setCursorPosition(0, shift);
                breakCursorFlashing = true;
            } else if(Widget::isKeyDown(Input::KEY_END)) {
                setCursorPosition(textLength, shift);
                breakCursorFlashing = true;
            }

            if(m_mouseSelecting) {
                if(!Widget::isMouseButtonPressed(Input::MOUSE_LEFT)) {
                    m_mouseSelecting = false;
                } else {
                    Vector2 mousePosition = Widget::mousePosition();
                    Vector2 localPosition = mapFromGlobal(mousePosition.x, mousePosition.y);
                    setCursorPosition(cursorPositionAt(localPosition.x), true);
                    breakCursorFlashing = true;
                }
            }
        }

        if(breakCursorFlashing) {
            m_cursorVisible = true;
        } else {
            m_cursorBlinkCurrent += Timer::deltaTime();
            if(m_cursorBlinkCurrent >= m_cursorBlinkRate) {
                m_cursorBlinkCurrent = 0.0f;
                m_cursorVisible = !m_cursorVisible;
                repaint();
            }
        }
    } else {
        if(m_focused) {
            focusOut();
            m_focused = false;
            m_cursorVisible = false;
            m_mouseSelecting = false;
            m_selectionAnchor = m_cursorPosition;
            repaint();
        }
    }

    Widget::update(pos);

    bool hover = isHovered(pos);
    if(m_hovered != hover) {
        m_hovered = hover;
        repaint();
    }
    if(Canvas *uiCanvas = canvas()) {
        if(hover && !uiCanvas->isPopupInputCaptured()) {
            uiCanvas->setCursorOverride(this, Input::CURSOR_IBEAM);
        } else {
            uiCanvas->restoreCursorOverride(this);
        }
    }

}

bool LineEdit::onMouseDown(int x, int y) {
    A_UNUSED(y);
    if(!m_focused) {
        Widget::setFocusWidget(this);
        focusIn();
        m_focused = true;
        m_cursorVisible = true;
        if(m_selectAllOnFocus) {
            selectAll();
            return true;
        }
        repaint();
    }
    const bool shift = Widget::isShiftPressed();
    m_mouseSelecting = true;
    setCursorPosition(cursorPositionAt(static_cast<float>(x)), shift);
    return true;
}

bool LineEdit::onMouseUp(int x, int y) {
    A_UNUSED(x);
    A_UNUSED(y);
    m_mouseSelecting = false;
    return true;
}

void LineEdit::onTextInput(const TString &input) {
    if(Widget::isControlPressed() || Widget::isAltPressed()) {
        return;
    }

    std::u32string inserted;
    const std::u32string text = input.toUtf32();
    std::copy_if(text.begin(), text.end(), std::back_inserter(inserted),
                 [](char32_t character) { return character >= 32; });
    if(inserted.empty()) {
        return;
    }

    std::u32string editedText = m_text.toUtf32();
    const int32_t start = MIN(m_cursorPosition, m_selectionAnchor);
    const int32_t end = MAX(m_cursorPosition, m_selectionAnchor);
    editedText.erase(start, end - start);
    editedText.insert(start, inserted);
    replaceText(editedText, start + static_cast<int32_t>(inserted.size()));
    m_cursorVisible = true;
    m_cursorBlinkCurrent = 0.0f;
}

bool LineEdit::hasSelection() const {
    return m_cursorPosition != m_selectionAnchor;
}

int32_t LineEdit::cursorPositionAt(float x) const {
    const std::u32string text = m_text.toUtf32();
    if(!m_font || text.empty()) {
        return 0;
    }

    const float textX = x - textOffset();
    int32_t nearestPosition = 0;
    float nearestDistance = std::abs(textX);
    for(int32_t i = 1; i <= static_cast<int32_t>(text.size()); ++i) {
        const float distance = std::abs(cursorAt(i) - textX);
        if(distance < nearestDistance) {
            nearestDistance = distance;
            nearestPosition = i;
        }
    }
    return nearestPosition;
}

void LineEdit::setCursorPosition(int32_t position, bool selecting) {
    const int32_t textLength = static_cast<int32_t>(m_text.toUtf32().size());
    position = std::max(0, std::min(position, textLength));
    const int32_t previousCursor = m_cursorPosition;
    const int32_t previousAnchor = m_selectionAnchor;

    if(selecting) {
        if(!hasSelection()) {
            m_selectionAnchor = m_cursorPosition;
        }
    } else {
        m_selectionAnchor = position;
    }

    m_cursorPosition = position;
    if(previousCursor != m_cursorPosition || previousAnchor != m_selectionAnchor) {
        recalcCursor();
    }
    if(!m_cursorVisible) {
        repaint();
    }
    m_cursorVisible = true;
    m_cursorBlinkCurrent = 0.0f;
}

void LineEdit::replaceText(const std::u32string &text, int32_t cursorPosition) {
    m_text = TString::fromUtf32(text);
    m_textDirty = true;
    const int32_t textLength = static_cast<int32_t>(text.size());
    m_cursorPosition = std::max(0, std::min(cursorPosition, textLength));
    m_selectionAnchor = m_cursorPosition;
    recalcCursor();
    repaint();
}

/**
    \internal
    Overrides the composeComponent method to create the text input component.
*/
void LineEdit::composeComponent() {
    Widget::composeComponent();

    setFont(Engine::loadResource<Font>(".engine/Roboto.ttf"));
    setText("");

    setSize(Vector2(100.0f, 30.0f));
    setPadding(Vector4(2.0f));

    recalcCursor();
}
/*!
    \internal
*/
void LineEdit::boundChanged(const Vector2 &size) {
    Frame::boundChanged(size);

    m_textDirty = true;
    recalcCursor(false);
}
/*!
    \internal
    Recalculates the cursor position based on the current text and adjusts the text position accordingly.
*/
void LineEdit::recalcCursor(bool ensureCursorVisible) {
    float pos = (m_cursorPosition > 0) ? cursorAt(m_cursorPosition) : 0.0f;

    const Vector4 insets = border() + padding();
    const float leftInset = insets.w;
    const float contentWidth = MAX(0.0f, size().x - insets.y - insets.w);
    m_cursorTransform[12] = pos;
    m_cursorTransform[13] = size().y * 0.5f;
    m_textScroll = 0.0f;

    if(ensureCursorVisible) {
        const float rightInset = leftInset + contentWidth;
        const float cursorX = leftInset + horizontalAlignmentOffset() + pos;
        if(cursorX > rightInset) {
            m_textScroll = rightInset - cursorX;
        } else if(cursorX < leftInset) {
            m_textScroll = leftInset - cursorX;
        }
    }
    m_cursorTransform[12] += textOffset();
    repaint();
}
/*!
    Returns a \a position for virtual cursor.
*/
float LineEdit::cursorAt(int position) const {
    if(!m_font) {
        return 0.0f;
    }
    std::u32string u32 = m_text.toUtf32();
    position = std::max(0, std::min(position, static_cast<int>(u32.size())));
    return m_font->textWidth(TString::fromUtf32(u32.substr(0, position)), m_fontSize, 0);
}
/*!
    Returns the horizontal offset of the text from the widget's origin.
*/
float LineEdit::textOffset() const {
    const float iconInset = icon() ? m_iconSize.x + 4.0f : 0.0f;
    return border().w + padding().w + iconInset + horizontalAlignmentOffset() + m_textScroll;
}

float LineEdit::horizontalAlignmentOffset() const {
    if(!m_font || (m_alignment & (Alignment::Center | Alignment::Right)) == 0) {
        return 0.0f;
    }

    const Vector4 insets = border() + padding();
    const float iconInset = icon() ? m_iconSize.x + 4.0f : 0.0f;
    const float contentWidth = MAX(0.0f, size().x - insets.y - insets.w - iconInset);
    const float textWidth = m_font->textWidth(m_text, m_fontSize, 0);
    const float remainingWidth = MAX(0.0f, contentWidth - textWidth);
    return (m_alignment & Alignment::Center) ? remainingWidth * 0.5f : remainingWidth;
}
/*!
    \internal
*/
void LineEdit::fontUpdated(int state, void *ptr) {
    if(state == Resource::Ready) {
        LineEdit *p = static_cast<LineEdit *>(ptr);
        p->m_textDirty = true;
        p->repaint();
    }
}
/*!
    \internal
*/
void LineEdit::materialUpdated(int state, void *ptr) {
    LineEdit *lineEdit = static_cast<LineEdit *>(ptr);
    if(!lineEdit) {
        return;
    }

    if(state == Material::ToBeDeleted) {
        if(lineEdit->m_fontMaterial && lineEdit->m_fontMaterial->material()->state() == state) {
            delete lineEdit->m_fontMaterial;
            lineEdit->m_fontMaterial = nullptr;
        }
        if(lineEdit->m_cursorMaterial && lineEdit->m_cursorMaterial->material()->state() == state) {
            delete lineEdit->m_cursorMaterial;
            lineEdit->m_cursorMaterial = nullptr;
        }
        if(lineEdit->m_selectionMaterial && lineEdit->m_selectionMaterial->material()->state() == state) {
            delete lineEdit->m_selectionMaterial;
            lineEdit->m_selectionMaterial = nullptr;
        }
        if(lineEdit->m_iconMaterial && lineEdit->m_iconMaterial->material()->state() == state) {
            delete lineEdit->m_iconMaterial;
            lineEdit->m_iconMaterial = nullptr;
        }
    }

    lineEdit->m_textDirty = true;
    lineEdit->m_dirtyIcon = true;
    lineEdit->repaint();
}
