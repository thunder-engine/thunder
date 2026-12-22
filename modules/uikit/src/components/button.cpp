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
#include "button.h"

#include "canvas.h"

#include "stylesheet.h"

#include <resources/material.h>
#include <resources/font.h>

namespace {
    const char *gOverride("mainTexture");
    const char *gColor("mainColor");

    const char *gUseSDF("useSdf");

    const char *gDefaultSprite(".engine/DefaultUI.shader");
    const char *gDefaultFont(".engine/DefaultFont.shader");

    const char *gCssColor("color");
    const char *gCssIconSize("icon-size");
    const char *gCssFontSize("font-size");

    constexpr float kLeftContentInset = 4.0f;
    constexpr float kIconTextSpacing = 4.0f;
}

/*!
    \class Button
    \brief The Button class represents a push button class.
    \inmodule Gui

    The Button class represents a push button element in a graphical user interface (GUI).
    It is a fundamental UI component that allows users to trigger actions or commands through a simple click or press.
*/

Button::Button() :
        m_textColor(Vector4(1.0f)),
        m_iconSize(16.0f),
        m_textOffset(Vector2(0.0f)),
        m_font(Engine::loadResource<Font>(".engine/Roboto.ttf")),
        m_iconMesh(Engine::objectCreate<Mesh>()),
        m_textMesh(Engine::objectCreate<Mesh>()),
        m_fontMaterial(nullptr),
        m_iconMaterial(nullptr),
        m_fontSize(12),
        m_rotation(0.0f),
        m_translated(false),
        m_dirtyIcon(true),
        m_dirtyText(true),
        m_alignment(Alignment::Center | Alignment::Middle) {

    m_textMesh->makeDynamic();

    Material *fontMaterial = Engine::loadResource<Material>(gDefaultFont);
    if(fontMaterial) {
        m_fontMaterial = fontMaterial->createInstance();
        int sdf = 0;
        m_fontMaterial->setInteger(gUseSDF, &sdf);
        Vector4 color(1.0f);
        m_fontMaterial->setVector4(gColor, &color);
        fontMaterial->subscribe(&Button::materialUpdated, this);
    }

    Material *spriteMaterial = Engine::loadResource<Material>(gDefaultSprite);
    if(spriteMaterial) {
        m_iconMaterial = spriteMaterial->createInstance();

        Vector4 color(1.0f);
        m_iconMaterial->setVector4(gColor, &color);
        spriteMaterial->subscribe(&Button::materialUpdated, this);
    }
}

Button::~Button() {
    if(m_font) {
        m_font->unsubscribe(this);
    }
    if(m_fontMaterial) {
        m_fontMaterial->material()->unsubscribe(this);
    }
    if(m_iconMaterial) {
        m_iconMaterial->material()->unsubscribe(this);
    }

    delete m_textMesh;

    delete m_iconMaterial;
    delete m_fontMaterial;
}
/*!
    Returns the text displayed on the button.
*/
TString Button::text() const {
    return m_text;
}
/*!
    Sets the \a text displayed on the button.
*/
void Button::setText(const TString &text) {
    m_text = text;
    m_dirtyText = true;
    repaint();
}
/*!
    Returns the font which will be used to draw a text.
*/
Font *Button::font() const {
    return m_font;
}
/*!
    Changes the \a font which will be used to draw a text.
*/
void Button::setFont(Font *font) {
    if(m_font != font) {
        if(m_font) {
            m_font->unsubscribe(this);
        }

        m_font = font;
        if(m_font) {
            m_font->subscribe(&Button::fontUpdated, this);
        }

        m_dirtyText = true;
        repaint();
    }
}
/*!
    Returns the size of the font.
*/
int Button::fontSize() const {
    return m_fontSize;
}
/*!
    Changes the \a size of the font.
*/
void Button::setFontSize(int size) {
    if(m_fontSize != size) {
        m_fontSize = size;
        m_dirtyText = true;
        repaint();

#ifdef SHARED_DEFINE
        if(!isSubWidget() && isEnableCssUpdate()) {
            StyleSheet::setStyleProperty(this, gCssFontSize, TString::number(m_fontSize) + "px");
        }
#endif
    }
}
/*!
    Returns the normal color of the button.
*/
Vector4 Button::textColor() const {
    return m_textColor;
}
/*!
    Sets the normal \a color of the button.
*/
void Button::setTextColor(const Vector4 &color) {
    m_textColor = color;

    if(m_fontMaterial) {
        m_fontMaterial->setVector4(gColor, &m_textColor);
    }
    repaint();

#ifdef SHARED_DEFINE
    if(!isSubWidget() && isEnableCssUpdate()) {
        StyleSheet::setStyleProperty(this, gCssColor, StyleSheet::toColor(m_textColor));
    }
#endif
}
/*!
    Returns the size of the icon.
*/
Vector2 Button::iconSize() const {
    return m_iconSize;
}

int Button::alignment() const {
    return m_alignment;
}

void Button::setAlignment(int alignment) {
    if(m_alignment != alignment) {
        m_alignment = alignment;
        m_dirtyText = true;
        repaint();
    }
}

/*!
    Sets the \a size of the icon.
*/
void Button::setIconSize(const Vector2 &size) {
    m_iconSize = size;
    m_dirtyIcon = true;
    repaint();

#ifdef SHARED_DEFINE
    if(!isSubWidget() && isEnableCssUpdate()) {
        updateStyleProperty(gCssIconSize, m_iconSize.v, 2);
    }
#endif
}
/*!
    Sets icon rotation \a angle.
*/
void Button::setIconRotation(float angle) {
    m_rotation = angle;
}

float Button::contentWidth() const {
    float result = 0.0f;
    if(m_font) {
        result += m_font->textWidth(m_text, m_fontSize, 0);
    }

    if(icon()) {
        result += m_iconSize.x;
    }

    return result;
}

void Button::setTextOffset(const Vector2 &offset) {
    if(m_textOffset != offset) {
        m_textOffset = offset;
        m_dirtyText = true;
        repaint();
    }
}

/*!
    \internal
*/
void Button::draw() {
    AbstractButton::draw();

    Vector2 size(Button::size());

    Matrix4 mat(worldTransform());

    Vector2 scl(worldScale());
    mat[12] += size.x * 0.5f * scl.x;
    mat[13] += size.y * 0.5f * scl.y;
    Matrix4 baseMat(mat);

    uint32_t hash = Button::hash();
    Mathf::hashCombine(hash, mat[12]);
    Mathf::hashCombine(hash, mat[13]);

    float offset = 0.0f;
    Canvas *canvas = Button::canvas();
    if(m_fontMaterial && !m_text.isEmpty()) {
        if(m_dirtyText && m_font) {
            m_textMesh->setName(name());
            Font::Settings settings = {m_fontSize, m_alignment, 0, m_textColor};
            settings.offset = m_textOffset;
            m_font->composeMesh(m_textMesh, m_translated ? Engine::translate(m_text) : m_text, settings);

            m_fontMaterial->setTexture(gOverride, m_font->page());

            m_dirtyText = false;
        }

        auto &vertices = m_textMesh->vertices();
        if(!vertices.empty()) {
            offset = icon() ? vertices.front().x - m_iconSize.x : 0.0f;
            if(m_alignment & Alignment::Left) {
                mat[12] += -size.x * 0.5f + padding().w + border().w +
                           kLeftContentInset + kIconTextSpacing +
                           (icon() ? m_iconSize.x : 0.0f);
            } else if(m_alignment & Alignment::Right) {
                mat[12] += size.x * 0.5f - padding().y - border().y;
            }
        }
        Matrix4 textTransform(canvas ? canvas->snapTextTransform(mat) : mat);
        uint32_t textHash = hash;
        Mathf::hashCombine(textHash, textTransform[12]);
        Mathf::hashCombine(textHash, textTransform[13]);
        m_fontMaterial->setTransform(textTransform, 0, textHash);
        canvas->drawMesh(m_textMesh, m_fontMaterial);
    }

    if(icon() && m_iconMaterial) {
        if(m_dirtyIcon) {
            m_iconMaterial->setTexture(gOverride, icon()->texture());
            m_dirtyIcon = false;
        }

        Mesh *iconMesh = icon()->composeMesh(m_iconMesh, Sprite::Simple, m_iconSize);
        Matrix4 iconMat(mat);
        if(m_alignment & Alignment::Left) {
            iconMat = baseMat;
            iconMat[12] += (-size.x * 0.5f + padding().w + border().w +
                            kLeftContentInset + m_iconSize.x * 0.5f) * scl.x;
            mat = iconMat;
        } else {
            mat[12] += offset * scl.x;
        }
        Matrix3 rot;
        rot.rotate(Vector3(0.0f, 0.0f, 1.0f), m_rotation);

        Mathf::hashCombine(hash, offset);
        Mathf::hashCombine(hash, m_rotation);

        if(iconMesh) {
            Vector2 nativeSize(iconMesh->bound().extent.x * 2.0f, iconMesh->bound().extent.y * 2.0f);
            Matrix4 scale;
            if(nativeSize.x > 0.0f) {
                scale[0] = m_iconSize.x / nativeSize.x;
            }
            if(nativeSize.y > 0.0f) {
                scale[5] = m_iconSize.y / nativeSize.y;
            }

            Mathf::hashCombine(hash, scale[0]);
            Mathf::hashCombine(hash, scale[5]);
            m_iconMaterial->setTransform((m_alignment & Alignment::Left ? iconMat : mat) * rot * scale, 0, hash);
            canvas->drawMesh(iconMesh, m_iconMaterial);
        }
    }
}
/*!
    \internal
    Applies style settings assigned to widget.
*/
void Button::applyStyle() {
    AbstractButton::applyStyle();

    bool pixels;
    setIconSize(styleBlock2Length(gCssIconSize, m_iconSize, pixels));

    const TString alignment = styleValue("text-align").trimmed().toLower();
    if(alignment == "left") {
        setAlignment(Alignment::Left | Alignment::Middle);
    } else if(alignment == "right") {
        setAlignment(Alignment::Right | Alignment::Middle);
    } else if(alignment == "center") {
        setAlignment(Alignment::Center | Alignment::Middle);
    }

    TString value = styleValue(gCssColor);
    if(!value.isEmpty()) {
        setTextColor(StyleSheet::toColor(value));
    }
}
/*!
    \internal
    Internal method called to compose the button component by adding background, label, and icon components.
*/
void Button::composeComponent() {
    AbstractButton::composeComponent();

    blockSignals(true);
    setSize(Vector2(100.0f, 30.0f));
    blockSignals(false);
}

void Button::iconChanged() {
    m_dirtyIcon = true;
    Widget::iconChanged();
}
/*!
    \internal
*/
void Button::fontUpdated(int state, void *ptr) {
    if(state == Resource::Ready) {
        Button *p = static_cast<Button *>(ptr);
        p->m_dirtyText = true;
        p->repaint();
    }
}

void Button::materialUpdated(int state, void *ptr) {
    Button *button = static_cast<Button *>(ptr);
    if(!button) {
        return;
    }

    if(state == Material::ToBeDeleted) {
        if(button->m_fontMaterial && button->m_fontMaterial->material()->state() == state) {
            delete button->m_fontMaterial;
            button->m_fontMaterial = nullptr;
        }
        if(button->m_iconMaterial && button->m_iconMaterial->material()->state() == state) {
            delete button->m_iconMaterial;
            button->m_iconMaterial = nullptr;
        }
    }

    button->m_dirtyText = true;
    button->m_dirtyIcon = true;
    button->repaint();

}
