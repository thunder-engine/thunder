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
#include "animationruler.h"

#include <cmath>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <utility>

#include "animationtimeline.h"
#include "../animationedit.h"

#include <amath.h>
#include <canvas.h>
#include <engine.h>
#include <log.h>
#include <resources/font.h>
#include <resources/material.h>
#include <resources/mesh.h>

namespace {
    const char *gFontTextureProperty("mainTexture");
    const char *gUseSdfProperty("useSdf");
    const char *gColor("mainColor");
    const Vector4 gLabelColor(0.95f, 0.95f, 0.95f, 1.0f);
    const Vector4 gMajorGridColor(0.7f, 0.7f, 0.7f, 0.28f);
    const Vector4 gMinorGridColor(0.55f, 0.55f, 0.55f, 0.12f);


    TString formatTime(float time, bool showMinutes) {
        const std::uint64_t ticks = static_cast<std::uint64_t>(
                    std::llround(static_cast<double>(MAX(0.0f, time)) * 10000.0));
        const std::uint64_t totalSeconds = ticks / 10000;
        const std::uint64_t seconds = showMinutes ? totalSeconds % 60 : totalSeconds;
        const std::uint64_t fraction = ticks % 10000;

        std::ostringstream stream;
        stream << std::setfill('0');
        if(showMinutes) {
            stream << std::setw(2) << totalSeconds / 60 << ':';
        }
        stream << std::setw(2) << seconds << '.' << std::setw(4) << fraction;
        return TString(stream.str());
    }
}

AnimationRuler::AnimationRuler(AnimationEdit *editor) :
        m_editor(editor),
        m_durationMilliseconds(0),
        m_pixelsPerSecond(600.0f),
        m_timeOffset(0.0f),
        m_timeOriginOffset(0.0f),
        m_scrollOffset(0.0f),
        m_viewportWidth(0.0f),
        m_mouseX(0.0f),
        m_panLastX(0.0f),
        m_scrubbing(false),
        m_panning(false),
        m_font(Engine::loadResource<Font>(".engine/Roboto.ttf")),
        m_labelMesh(Engine::objectCreate<Mesh>("AnimationRulerLabels")),
        m_labelMaterial(nullptr),
        m_gridMesh(Engine::objectCreate<Mesh>("AnimationRulerGrid")),
        m_gridMaterial(nullptr),
        m_labelsDirty(true),
        m_gridDirty(true),
        m_labelRangeValid(false),
        m_firstLabelIndex(0),
        m_lastLabelIndex(0) {
    setPivot(Vector2(0.0f));

    if(m_labelMesh) {
        m_labelMesh->makeDynamic();
    }
    if(m_gridMesh) {
        m_gridMesh->makeDynamic();
    }

    if(m_font) {
        m_font->subscribe(&AnimationRuler::fontUpdated, this);
    }

    Material *fontMaterial = Engine::loadResource<Material>(".engine/DefaultFont.shader");
    if(fontMaterial) {
        m_labelMaterial = fontMaterial->createInstance();
        if(m_labelMaterial) {
            const int sdf = 0;
            m_labelMaterial->setInteger(gUseSdfProperty, &sdf);
            Vector4 color(1.0f);
            m_labelMaterial->setVector4(gColor, &color);
            fontMaterial->subscribe(&AnimationRuler::materialUpdated, this);
        }
    }

    Material *gridMaterial = Engine::loadResource<Material>(".engine/Link.shader");
    if(gridMaterial) {
        m_gridMaterial = gridMaterial->createInstance();
        gridMaterial->subscribe(&AnimationRuler::gridMaterialUpdated, this);
    }

}

AnimationRuler::~AnimationRuler() {
    if(m_font) {
        m_font->unsubscribe(this);
    }
    if(m_labelMaterial) {
        m_labelMaterial->material()->unsubscribe(this);
    }
    if(m_gridMaterial) {
        m_gridMaterial->material()->unsubscribe(this);
    }
    delete m_labelMesh;
    delete m_labelMaterial;
    delete m_gridMesh;
    delete m_gridMaterial;
}

void AnimationRuler::setTimeState(float pixelsPerSecond, float timeOffset) {
    if(m_pixelsPerSecond != pixelsPerSecond || m_timeOffset != timeOffset) {
        m_pixelsPerSecond = pixelsPerSecond;
        m_timeOffset = timeOffset;
        m_labelsDirty = true;
        m_gridDirty = true;
        refresh();
    }
}

void AnimationRuler::setTimeOriginOffset(float offset) {
    if(m_timeOriginOffset != offset) {
        m_timeOriginOffset = offset;
        m_labelsDirty = true;
        m_gridDirty = true;
        refresh();
    }
}

void AnimationRuler::setDurationMilliseconds(int duration) {
    if(m_durationMilliseconds != duration) {
        m_durationMilliseconds = duration;
        m_labelsDirty = true;
        refresh();
    }
}

float AnimationRuler::pixelsPerSecond() const {
    return m_pixelsPerSecond;
}

float AnimationRuler::timeOffset() const {
    return m_timeOffset;
}

void AnimationRuler::setScrollState(float offset, float viewportWidth) {
    if(m_scrollOffset != offset || m_viewportWidth != viewportWidth) {
        m_scrollOffset = offset;
        m_viewportWidth = viewportWidth;
        m_gridDirty = true;
        refresh();
    }
}

void AnimationRuler::setTimeStateChangedCallback(std::function<void()> callback) {
    m_timeStateChanged = std::move(callback);
}

void AnimationRuler::setContentWidthChangedCallback(std::function<void()> callback) {
    m_contentWidthChanged = std::move(callback);
}

void AnimationRuler::setHorizontalScrollCallback(std::function<void(int)> callback) {
    m_horizontalScroll = std::move(callback);
}

void AnimationRuler::refresh() {
    const float visibleWidth = MIN(m_viewportWidth,
                                   MAX(0.0f, size().x - m_scrollOffset));
    if(visibleWidth <= 0.0f || m_pixelsPerSecond <= 0.0f) {
        if(m_labelMesh) {
            m_labelMesh->clear();
        }
        m_labelsDirty = false;
        m_labelRangeValid = false;
        if(m_gridMesh) {
            m_gridMesh->clear();
        }
        m_gridDirty = false;
        return;
    }

    const float majorStep = AnimationTimeline::majorTickStep(m_pixelsPerSecond);
    const float startTime = timeAt(m_scrollOffset);
    const float endTime = timeAt(m_scrollOffset + visibleWidth);
    const long long firstLabel = MAX(0LL,
                static_cast<long long>(std::floor(startTime / majorStep)) - 1);
    const long long lastLabel =
            static_cast<long long>(std::ceil(endTime / majorStep)) + 1;
    if(m_gridDirty) {
        rebuildGrid(startTime, endTime);
    }
    if(m_labelsDirty || !m_labelRangeValid || firstLabel != m_firstLabelIndex ||
       lastLabel != m_lastLabelIndex) {
        rebuildLabels(firstLabel, lastLabel);
    }

}

void AnimationRuler::draw() {
    if(m_labelsDirty) {
        refresh();
    }

    if(Canvas *uiCanvas = canvas()) {
        drawGrid(uiCanvas, worldTransform(), RulerHeight);
    }

    Widget::draw();

    Canvas *uiCanvas = canvas();
    if(uiCanvas && m_labelMesh && !m_labelMesh->isEmpty() && m_labelMaterial && m_font) {
        Matrix4 transform(worldTransform());
        transform = uiCanvas->snapTextTransform(transform);

        uint32_t transformHash = hash();
        Mathf::hashCombine(transformHash, transform[12]);
        Mathf::hashCombine(transformHash, transform[13]);
        m_labelMaterial->setTransform(transform, 0, transformHash);
        uiCanvas->drawMesh(m_labelMesh, m_labelMaterial);
    }
}

void AnimationRuler::drawGrid(Canvas *uiCanvas, const Matrix4 &transform, float height) {
    if(!uiCanvas || !m_gridMesh || m_gridMesh->isEmpty() || !m_gridMaterial) {
        return;
    }

    Matrix4 scale;
    scale[5] = height;
    const Matrix4 gridTransform = transform * scale;
    uint32_t transformHash = hash();
    Mathf::hashCombine(transformHash, gridTransform[0]);
    Mathf::hashCombine(transformHash, gridTransform[5]);
    Mathf::hashCombine(transformHash, gridTransform[12]);
    Mathf::hashCombine(transformHash, gridTransform[13]);
    m_gridMaterial->setTransform(gridTransform, 0, transformHash);
    uiCanvas->drawMesh(m_gridMesh, m_gridMaterial);
}

void AnimationRuler::rebuildLabels(long long firstLabel, long long lastLabel) {
    if(!m_labelMesh) {
        m_labelsDirty = false;
        m_labelRangeValid = false;
        return;
    }

    m_labelMesh->clear();
    if(!m_font || m_font->state() != Resource::Ready || !m_labelMaterial) {
        m_labelsDirty = false;
        m_labelRangeValid = false;
        return;
    }

    Font::Settings settings;
    settings.size = 10;
    settings.alignment = Alignment::Center | Alignment::Middle;
    settings.flags = Font::Additive;
    settings.color = gLabelColor;
    settings.boundaries.y = static_cast<float>(RulerHeight - 7);
    settings.offset.y = -7.0f;

    const float majorStep = AnimationTimeline::majorTickStep(m_pixelsPerSecond);
    const float labelWidth = 76.0f;
    for(long long labelIndex = firstLabel; labelIndex <= lastLabel; ++labelIndex) {
        const float time = static_cast<float>(labelIndex) * majorStep;
        const float x = m_timeOriginOffset +
                (time - m_timeOffset) * m_pixelsPerSecond;
        settings.offset.x = x - labelWidth * 0.5f;
        settings.boundaries.x = settings.offset.x + labelWidth;
        m_font->composeMesh(m_labelMesh,
                            formatTime(time, m_durationMilliseconds >= 60000),
                            settings);
    }

    m_labelMaterial->setTexture(gFontTextureProperty, m_font->page());
    m_labelsDirty = false;
    m_labelRangeValid = true;
    m_firstLabelIndex = firstLabel;
    m_lastLabelIndex = lastLabel;
}

void AnimationRuler::rebuildGrid(float startTime, float endTime) {
    if(!m_gridMesh) {
        m_gridDirty = false;
        return;
    }

    const float minorStep = AnimationTimeline::minorTickStep(m_pixelsPerSecond);
    const long long firstTick =
            static_cast<long long>(std::floor(startTime / minorStep)) - 1;
    const long long lastTick =
            static_cast<long long>(std::ceil(endTime / minorStep)) + 1;

    Vector3Vector vertices;
    Vector2Vector uvs;
    Vector4Vector colors;
    IndexVector indices;
    for(long long tick = firstTick; tick <= lastTick; ++tick) {
        const float time = static_cast<float>(tick) * minorStep;
        const float x = m_timeOriginOffset +
                (time - m_timeOffset) * m_pixelsPerSecond;
        const Vector4 color = tick % 10 == 0 ? gMajorGridColor : gMinorGridColor;
        const uint32_t firstVertex = static_cast<uint32_t>(vertices.size());
        vertices.insert(vertices.end(), {
            Vector3(x - 0.5f, 0.0f, 0.0f),
            Vector3(x + 0.5f, 0.0f, 0.0f),
            Vector3(x + 0.5f, 1.0f, 0.0f),
            Vector3(x - 0.5f, 1.0f, 0.0f)
        });
        uvs.insert(uvs.end(), 4, Vector2(0.0f));
        colors.insert(colors.end(), 4, color);
        indices.insert(indices.end(), {
            firstVertex, firstVertex + 1, firstVertex + 2,
            firstVertex, firstVertex + 2, firstVertex + 3
        });
    }

    m_gridMesh->clear();
    if(!vertices.empty()) {
        m_gridMesh->setVertices(vertices);
        m_gridMesh->setUv0(uvs);
        m_gridMesh->setColors(colors);
        m_gridMesh->setIndices(indices);
        m_gridMesh->recalcBounds();
    }
    m_gridDirty = false;
}

bool AnimationRuler::onMouseDown(int x, int y) {
    A_UNUSED(y);
    m_mouseX = static_cast<float>(x);
    if(Widget::isShiftPressed()) {
        m_panning = true;
        m_panLastX = Widget::mousePosition().x;
        return true;
    }
    m_scrubbing = true;
    m_editor->setPosition(static_cast<uint32_t>(MAX(0.0f, timeAt(m_mouseX) * 1000.0f)));
    return true;
}

bool AnimationRuler::onMouseMove(int x, int y) {
    A_UNUSED(y);
    m_mouseX = static_cast<float>(x);
    if(m_panning) {
        const float mouseX = Widget::mousePosition().x;
        if(m_horizontalScroll) {
            m_horizontalScroll(static_cast<int>(std::round(m_panLastX - mouseX)));
        }
        m_panLastX = mouseX;
        return true;
    }
    if(m_scrubbing) {
        m_editor->setPosition(static_cast<uint32_t>(MAX(0.0f, timeAt(m_mouseX) * 1000.0f)));
        return true;
    }
    return false;
}

bool AnimationRuler::onMouseUp(int x, int y) {
    A_UNUSED(x);
    A_UNUSED(y);
    if(m_panning) {
        m_panning = false;
        return true;
    }
    if(m_scrubbing) {
        m_scrubbing = false;
        return true;
    }
    return false;
}

bool AnimationRuler::onMouseWheel(int delta, bool horizontal) {
    if(horizontal || Widget::isShiftPressed()) {
        if(m_horizontalScroll) {
            m_horizontalScroll(-delta * 40);
        }
        return true;
    }

    const float oldScale = m_pixelsPerSecond;
    const float zoom = std::pow(1.1f, static_cast<float>(delta));
    m_pixelsPerSecond = MIN(MAX(oldScale * zoom, 10.0f), 5000.0f);
    m_labelsDirty = true;
    refresh();
    notifyTimeStateChanged();
    if(m_contentWidthChanged) {
        m_contentWidthChanged();
    }
    return true;
}

void AnimationRuler::boundChanged(const Vector2 &size) {
    Widget::boundChanged(size);
    m_labelsDirty = true;
    m_gridDirty = true;
    refresh();
}

float AnimationRuler::timeAt(float x) const {
    return m_timeOffset + (x - m_timeOriginOffset) / m_pixelsPerSecond;
}

void AnimationRuler::notifyTimeStateChanged() {
    if(m_timeStateChanged) {
        m_timeStateChanged();
    }
}

void AnimationRuler::fontUpdated(int state, void *ptr) {
    if(state <= Resource::Ready) {
        AnimationRuler *ruler = static_cast<AnimationRuler *>(ptr);
        ruler->m_labelsDirty = true;
        ruler->repaint();
    }
}

void AnimationRuler::materialUpdated(int state, void *ptr) {
    AnimationRuler *ruler = static_cast<AnimationRuler *>(ptr);
    if(state <= Resource::Ready) {
        ruler->m_labelsDirty = true;
        ruler->repaint();
    } else if(state == Resource::ToBeDeleted) {
        delete ruler->m_labelMaterial;
        ruler->m_labelMaterial = nullptr;
    }
}

void AnimationRuler::gridMaterialUpdated(int state, void *ptr) {
    AnimationRuler *ruler = static_cast<AnimationRuler *>(ptr);
    if(state == Resource::ToBeDeleted) {
        delete ruler->m_gridMaterial;
        ruler->m_gridMaterial = nullptr;
    }
}
