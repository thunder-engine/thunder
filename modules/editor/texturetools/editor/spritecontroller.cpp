/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0
*/
#include "spritecontroller.h"

#include <algorithm>

#include <components/canvas.h>
#include <components/widget.h>
#include <editor/asseteditor.h>
#include <editor/undostack.h>
#include <gizmos.h>
#include <input.h>
#include <sprite.h>

#include "tools/spritetool.h"

SpriteController::SpriteController() :
        m_spriteTool(new SpriteTool(this)),
        m_view(nullptr),
        m_editor(nullptr),
        m_settings(nullptr),
        m_width(0),
        m_height(0),
        m_world(0.0f),
        m_scale(0.0f),
        m_zoom(1.0f),
        m_offset(0.0f),
        m_panPosition(0.0f),
        m_panButton(-1),
        m_drag(false),
        m_panning(false),
        m_undoRedo(nullptr) {
}

SpriteController::~SpriteController() {
    setView(nullptr);
    delete m_spriteTool;
}

void SpriteController::setView(Widget *view) {
    if(m_view == view) {
        return;
    }

    m_view = view;
    m_spriteTool->setUIKitView(view);
    m_panning = false;
    m_panButton = -1;
    updateViewGeometry();
}

void SpriteController::updateViewGeometry() {
    if(!m_view || m_width == 0 || m_height == 0 ||
       m_view->size().x <= 0.0f || m_view->size().y <= 0.0f) {
        m_scale = 0.0f;
        m_spriteTool->setUIKitTransform(m_scale, m_offset);
        if(m_view) {
            m_view->repaint();
        }
        return;
    }

    const float availableWidth = std::max(1.0f, m_view->size().x - 32.0f);
    const float availableHeight = std::max(1.0f, m_view->size().y - 32.0f);
    const float fitScale = std::min(availableWidth / m_width, availableHeight / m_height);
    m_scale = fitScale * m_zoom;
    m_spriteTool->setUIKitTransform(m_scale, m_offset);
    m_view->repaint();
}

void SpriteController::drawGizmos(CommandBuffer *buffer, float displayScale) {
    if(!buffer) {
        return;
    }

    Gizmos::init();
    Gizmos::clear();
    m_spriteTool->drawUIKitGizmos(displayScale);
    Gizmos::render(buffer);
}

Vector2 SpriteController::pointerPosition() {
    const Vector4 mouse(Input::mousePosition());
    Vector2 contentPosition(mouse.x, mouse.y);
    if(Canvas *uiCanvas = m_view->canvas()) {
        contentPosition = uiCanvas->mapToContent(contentPosition);
    }
    const Vector3 localPosition(m_view->worldTransform().inverse() *
                                Vector3(contentPosition, 0.0f));
    return Vector2(localPosition.x - m_view->size().x * 0.5f,
                   localPosition.y - m_view->size().y * 0.5f);
}

void SpriteController::update(const Vector2 &position) {
    if(!m_editor || !m_editor->isActive()) {
        return;
    }

    if(!m_view) {
        m_spriteTool->resetUIKitCursor();
        return;
    }

    m_spriteTool->refreshUIKitOverlay();

    const bool active = m_drag || m_spriteTool->isCreatingUIKit();
    if(!active && !m_view->isHovered(position)) {
        m_spriteTool->resetUIKitCursor();
        return;
    }

    if(m_width == 0 || m_height == 0 || m_scale <= 0.0f) {
        m_spriteTool->resetUIKitCursor();
        return;
    }

    const Vector2 localPosition = pointerPosition();
    const int panButton = Input::isMouseButtonDown(Input::MOUSE_RIGHT) ? Input::MOUSE_RIGHT :
                          Input::isMouseButtonDown(Input::MOUSE_MIDDLE) ? Input::MOUSE_MIDDLE : -1;
    if(panButton != -1 && !m_panning && !m_drag && !m_spriteTool->isCreatingUIKit()) {
        m_panning = true;
        m_panButton = panButton;
        m_panPosition = localPosition;
    }
    if(m_panning) {
        m_spriteTool->resetUIKitCursor();
        if(Input::isMouseButton(m_panButton)) {
            m_offset += localPosition - m_panPosition;
            m_panPosition = localPosition;
            m_spriteTool->setUIKitTransform(m_scale, m_offset);
            m_view->repaint();
        } else {
            m_panning = false;
            m_panButton = -1;
        }
        return;
    }

    const float scrollDelta = Input::mouseScrollDelta();
    if(scrollDelta != 0.0f) {
        m_zoom = std::max(0.1f, std::min(m_zoom * (scrollDelta > 0.0f ? 1.1f : 1.0f / 1.1f), 32.0f));
        updateViewGeometry();
    }

    const Vector2 point((localPosition.x - m_offset.x) / m_scale + m_width * 0.5f,
                        (localPosition.y - m_offset.y) / m_scale + m_height * 0.5f);
    const float tolerance = 6.0f / m_scale;
    const bool nearImage = point.x >= -tolerance && point.x <= m_width + tolerance &&
                           point.y >= -tolerance && point.y <= m_height + tolerance;
    const bool insideImage = point.x >= 0.0f && point.x <= m_width &&
                             point.y >= 0.0f && point.y <= m_height;
    const Vector2 clamped(std::max(0.0f, std::min(point.x, static_cast<float>(m_width))),
                          std::max(0.0f, std::min(point.y, static_cast<float>(m_height))));
    setWorld(Vector3(clamped, 0.0f));

    const float contentScale = m_view->canvas() ? m_view->canvas()->contentScale() : 1.0f;
    m_spriteTool->updateUIKit(m_view, position, point, clamped, m_scale,
                              contentScale, nearImage, insideImage);
}

void SpriteController::setSettings(TextureImportSettings *settings) {
    if(m_settings != settings) {
        m_settings = settings;
        m_spriteTool->setSettings(settings);
        m_key.clear();
        m_spriteTool->refreshUIKitOverlay();
    }
}

void SpriteController::setSize(uint32_t width, uint32_t height) {
    m_width = width;
    m_height = height;
    m_zoom = 1.0f;
    m_offset = Vector2(0.0f);
    updateViewGeometry();
}

bool SpriteController::isSelected(const TString &key) const {
    return m_key == key;
}

void SpriteController::selectElement(const TString &key) {
    m_key = key;
    m_spriteTool->refreshUIKitOverlay();
    emitSignal(_SIGNAL(selectionChanged()));
}

TString SpriteController::selectedElement() const {
    return m_key;
}

void SpriteController::setDrag(bool drag) {
    m_drag = drag;
}

UndoStack *SpriteController::undoRedo() const {
    return m_undoRedo;
}

Object::ObjectList SpriteController::selected() {
    if(m_settings && !m_key.isEmpty()) {
        auto it = m_settings->elements().find(m_key);
        if(it != m_settings->elements().end()) {
            return {it->second};
        }
    }
    return Object::ObjectList();
}

void SpriteController::selectionChanged() {
    emitSignal(_SIGNAL(selectionChanged()));
}

void SpriteController::updated() {
    m_spriteTool->refreshUIKitOverlay();
    emitSignal(_SIGNAL(updated()));
}
