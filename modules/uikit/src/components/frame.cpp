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
#include "frame.h"

#include "canvas.h"

#include "stylesheet.h"

#include <resources/sprite.h>
#include <resources/mesh.h>
#include <resources/material.h>

#include <commandbuffer.h>
#include <gizmos.h>

namespace {
    const char *gBackgroundColor("backgroundColor");
    const char *gBorderWidth("borderWidth");
    const char *gBorderRadius("borderRadius");
    const char *gBorderColor("borderColor");

    const char *gOverride("mainTexture");
    const char *gColor("mainColor");

    const char *gCssBackgroundColor("background-color");
    const char *gCssBackgroundImage("background-image");
    const char *gCssBorderColor("border-color");
    const char *gCssBorderRadius("border-radius");

    const char *gDefaultSprite(".engine/DefaultUI.shader");
    const char *gDefaultFrame(".engine/Frame.shader");
}

/*!
    \class Frame
    \brief The Frame class represents a graphical frame or border with customizable corners, border width, and border color.
    \inmodule Gui

    The Frame class represents a graphical frame or border used in user interfaces.
    It is designed to visually group or contain other UI elements, providing a clear separation or visual boundary.
    The frame can have customizable corners, border width, and border color, making it a versatile element for organizing and structuring content within an application.
*/
Frame::Frame() :
        Widget(),
        m_borderRadius(0.0f),
        m_backgroundColor(0.0f, 0.0f, 0.0f, 0.2f),
        m_borderColor(0.8f),
        m_backgroundImage(nullptr),
        m_backgroundMesh(nullptr),
        m_imageMaterial(nullptr),
        m_frameMaterial(nullptr),
        m_materialHeight(-1.0f),
        m_dirtyBackground(true) {

    Material *spriteMaterial = Engine::loadResource<Material>(gDefaultSprite);
    if(spriteMaterial) {
        m_imageMaterial = spriteMaterial->createInstance();
        m_imageMaterial->setVector4(gColor, &m_backgroundColor);

        spriteMaterial->subscribe(&Frame::materialUpdated, this);
    }

    Material *frameMaterial = Engine::loadResource<Material>(gDefaultFrame);
    if(frameMaterial) {
        m_frameMaterial = frameMaterial->createInstance();

        Vector4 width(0.0f);
        m_frameMaterial->setVector4(gBorderWidth, &width);
        m_frameMaterial->setVector4(gBorderRadius, &m_borderRadius);
        m_frameMaterial->setVector4(gBorderColor, &m_borderColor);
        m_frameMaterial->setVector4(gBackgroundColor, &m_backgroundColor);

        frameMaterial->subscribe(&Frame::materialUpdated, this);
    }
}

Frame::~Frame() {
    delete m_backgroundImage;
    delete m_backgroundMesh;

    if(m_imageMaterial) {
        m_imageMaterial->material()->unsubscribe(this);
    }
    delete m_imageMaterial;
    m_imageMaterial = nullptr;

    if(m_frameMaterial) {
        m_frameMaterial->material()->unsubscribe(this);
    }
    delete m_frameMaterial;
    m_frameMaterial = nullptr;
}

/*!
    \internal
*/
void Frame::draw() {
    drawBackground();

    Widget::draw();
}
/*!
    \internal
*/
void Frame::drawBackground() {
    worldTransform();
    if(size().y != m_materialHeight) {
        boundChanged(size());
    }

    if(m_dirtyBackground) {
        if(m_backgroundImage && m_imageMaterial) {
            m_backgroundMesh = Engine::objectCreate<Mesh>();
            m_backgroundMesh->makeDynamic();

            Vector2 size(Frame::size());
            m_backgroundImage->composeMesh(m_backgroundMesh, Sprite::Sliced, size);

            m_imageMaterial->setTexture(gOverride, m_backgroundImage->texture());
        }
        m_dirtyBackground = false;
    }

    Canvas *canvas = Frame::canvas();
    if(m_backgroundImage && m_imageMaterial && m_backgroundMesh) {
        Matrix4 mat(worldTransform());

        const Vector3Vector &verts(m_backgroundMesh->vertices());
        Vector2 scl(worldScale());
        mat[12] -= verts[0].x * scl.x;
        mat[13] -= verts[0].y * scl.y;

        uint32_t hash = Frame::hash();
        Mathf::hashCombine(hash, mat[12]);
        Mathf::hashCombine(hash, mat[13]);

        m_imageMaterial->setTransform(mat, 0, hash);

        canvas->drawMesh(m_backgroundMesh, m_imageMaterial);
    } else if(m_frameMaterial) {
        canvas->drawRect(m_frameMaterial, this);
    }
}
/*!
    \internal
    Applies style settings assigned to widget.
*/
void Frame::applyStyle() {
    Widget::applyStyle();

    blockSignals(true);
    // Background color
    TString value = styleValue(gCssBackgroundColor);
    if(!value.isEmpty()) {
        setBackgroundColor(StyleSheet::toColor(value));
    }

    // Border color
    value = styleValue(gCssBorderColor);
    if(!value.isEmpty()) {
        setBorderColor(StyleSheet::toColor(value));
    }

    // Background Image
    value = styleValue(gCssBackgroundImage);
    if(!value.isEmpty()) {
        setBackgroundImage(Engine::loadResource<Sprite>(value));
    }

    // Border radius
    bool pixels;
    Vector4 radius(corners());
    radius = styleBlock4Length(gCssBorderRadius, radius, pixels);

    radius.x = styleLength("border-top-left-radius", radius.x, pixels);
    radius.y = styleLength("border-top-right-radius", radius.y, pixels);
    radius.z = styleLength("border-bottom-left-radius", radius.z, pixels);
    radius.w = styleLength("border-bottom-right-radius", radius.w, pixels);

    setCorners(radius);

    blockSignals(false);
}
/*!
    Returns the corners radiuses of the frame.
*/
Vector4 Frame::corners() const {
    return m_borderRadius;
}
/*!
    Sets the \a corners radiuses of the frame.
*/
void Frame::setCorners(const Vector4 &corners) {
    m_borderRadius = corners;
    if(m_frameMaterial) {
        Vector4 normCorners(m_borderRadius / size().y);
        m_frameMaterial->setVector4(gBorderRadius, &normCorners);
    }
    repaint();

#ifdef SHARED_DEFINE
    if(!isSubWidget() && isEnableCssUpdate()) {
        updateStyleProperty(gCssBorderRadius, m_borderRadius.v, 4);
    }
#endif
}
/*!
    Returns the color of the frame to be drawn.
*/
Vector4 Frame::backgroundColor() const {
    return m_backgroundColor;
}
/*!
    Changes the \a color of the frame to be drawn.
*/
void Frame::setBackgroundColor(const Vector4 &color) {
    m_backgroundColor = color;
    if(m_frameMaterial) {
        m_frameMaterial->setVector4(gBackgroundColor, &m_backgroundColor);
    }

    if(m_imageMaterial) {
        m_imageMaterial->setVector4(gColor, &m_backgroundColor);
    }
    repaint();

#ifdef SHARED_DEFINE
    if(!isSubWidget() && isEnableCssUpdate()) {
        StyleSheet::setStyleProperty(this, gCssBackgroundColor, StyleSheet::toColor(m_backgroundColor));
    }
#endif
}
/*!
    Returns border color of the frame.
*/
Vector4 Frame::borderColor() const {
    return m_borderColor;
}
/*!
    Sets the border \a color of the frame.
*/
void Frame::setBorderColor(const Vector4 &color) {
    m_borderColor = color;

    if(m_frameMaterial) {
        m_frameMaterial->setVector4(gBorderColor, &color);
    }
    repaint();

#ifdef SHARED_DEFINE
    if(!isSubWidget() && isEnableCssUpdate()) {
        StyleSheet::setStyleProperty(this, gCssBorderColor, StyleSheet::toColor(m_borderColor));
    }
#endif
}
/*!
    Returns background image.
*/
Sprite *Frame::backgroundImage() const {
    return m_backgroundImage;
}
/*!
    Sets background \a image.
*/
void Frame::setBackgroundImage(Sprite *image) {
    if(m_backgroundImage != image) {
        m_backgroundImage = image;

        m_dirtyBackground = true;
        repaint();

#ifdef SHARED_DEFINE
        if(!isSubWidget() && isEnableCssUpdate()) {
            StyleSheet::setStyleProperty(this, gCssBackgroundImage, Engine::reference(m_backgroundImage));
        }
#endif
    }
}
/*!
    Callback method called when the \a size of the frame changed.
    Updates material properties based on corner radius and border width.
*/
void Frame::boundChanged(const Vector2 &size) {
    Widget::boundChanged(size);

    m_materialHeight = size.y;
    if(m_frameMaterial) {
        Vector4 normCorners(m_borderRadius / MAX(size.y, 1.0f));
        m_frameMaterial->setVector4(gBorderRadius, &normCorners);

        Vector4 normBorders(border() / MAX(size.y, 1.0f));
        m_frameMaterial->setVector4(gBorderWidth, &normBorders);
        repaint();
    }
}
/*!
    \internal
*/
void Frame::materialUpdated(int state, void *ptr) {
    Frame *frame = static_cast<Frame *>(ptr);
    if(!frame) {
        return;
    }

    if(state == Material::ToBeDeleted) {
        if(frame->m_frameMaterial && frame->m_frameMaterial->material()->state() == state) {
            delete frame->m_frameMaterial;
            frame->m_frameMaterial = nullptr;
        }
        if(frame->m_imageMaterial && frame->m_imageMaterial->material()->state() == state) {
            delete frame->m_imageMaterial;
            frame->m_imageMaterial = nullptr;
        }
    } else {
        frame->boundChanged(frame->size());
    }

    frame->m_dirtyBackground = true;
    frame->repaint();
}
