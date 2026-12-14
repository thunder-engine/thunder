#include "animationtrackview.h"

#include <cmath>
#include <cstring>
#include <utility>

#include <engine.h>
#include <pipelinecontext.h>
#include <resources/material.h>

#include <canvas.h>
#include "../animationcontroller.h"
#include "../animationedit.h"
#include "animationruler.h"
#include "animationtimeline.h"

namespace {
    const Vector4 gClipColor(0.02f, 0.32f, 0.50f, 0.25f);
    const Vector4 gKeyColor(0.95f, 0.95f, 0.95f, 1.0f);
    const Vector4 gSelectedKeyColor(1.0f, 0.7f, 0.1f, 1.0f);
}

AnimationTrackView::AnimationTrackView(AnimationEdit *editor) :
        m_editor(editor),
        m_model(nullptr),
        m_ruler(nullptr),
        m_dragClip(nullptr),
        m_keyMesh(Engine::objectCreate<Mesh>("TimelineKey")),
        m_frameMaterial(nullptr),
        m_instanceStride(0),
        m_rectTransformHash(0),
        m_keyTransformHash(0),
        m_selectedRow(-1),
        m_selectedKey(-1),
        m_pixelsPerSecond(600.0f),
        m_timeOffset(0.0f),
        m_timeOriginOffset(0.0f),
        m_mouseX(0.0f),
        m_panLastX(0.0f),
        m_dragPosition(0.0f),
        m_initialDragPosition(0.0f),
        m_dragRow(-1),
        m_dragKey(-1),
        m_draggingKey(false),
        m_panning(false),
        m_rectTransformApplied(false),
        m_keyTransformApplied(false) {

    Material *frameShader = dynamic_cast<Material *>(Engine::loadResource<Material>(".engine/Frame.shader"));
    if(frameShader) {
        m_frameMaterial = frameShader->createInstance();
        const Vector4 zero(0.0f);
        m_frameMaterial->setVector4("borderWidth", &zero);
        m_frameMaterial->setVector4("borderRadius", &zero);
        m_frameMaterial->setVector4("borderColor", &zero);
        m_instanceStride = m_frameMaterial->instanceSize();
    }

    m_keyMesh->setVertices({
        Vector3(0.0f, 0.5f, 0.0f),
        Vector3(0.5f, 0.0f, 0.0f),
        Vector3(0.0f, -0.5f, 0.0f),
        Vector3(-0.5f, 0.0f, 0.0f)
    });
    m_keyMesh->setUv0({
        Vector2(0.5f, 1.0f),
        Vector2(1.0f, 0.5f),
        Vector2(0.5f, 0.0f),
        Vector2(0.0f, 0.5f)
    });
    m_keyMesh->setColors(Vector4Vector(4, Vector4(1.0f)));
    m_keyMesh->setIndices({ 0, 1, 2, 0, 2, 3 });
    m_keyMesh->recalcBounds();

    setPivot(Vector2(0.0f));
}

AnimationTrackView::~AnimationTrackView() {
    delete m_keyMesh;
    delete m_frameMaterial;
}

void AnimationTrackView::setModel(AnimationController *model) {
    if(m_model != model) {
        m_model = model;
    }
}

void AnimationTrackView::setSelection(int row, int key) {
    if(m_selectedRow != row || m_selectedKey != key) {
        m_selectedRow = row;
        m_selectedKey = key;
    }
}

void AnimationTrackView::setTrackOrder(const std::vector<int> &rows) {
    if(m_trackOrder != rows) {
        m_trackOrder = rows;
        refresh();
    }
}

void AnimationTrackView::resetTimeOffset() {
    m_timeOffset = 0.0f;
    refresh();
    notifyTimeStateChanged();
}

float AnimationTrackView::pixelsPerSecond() const {
    return m_pixelsPerSecond;
}

float AnimationTrackView::timeOffset() const {
    return m_timeOffset;
}

float AnimationTrackView::timeOriginOffset() const {
    return m_timeOriginOffset;
}

void AnimationTrackView::setTimeOriginOffset(float offset) {
    if(m_timeOriginOffset != offset) {
        m_timeOriginOffset = offset;
        refresh();
    }
}

void AnimationTrackView::setTimeState(float pixelsPerSecond, float timeOffset) {
    if(m_pixelsPerSecond != pixelsPerSecond || m_timeOffset != timeOffset) {
        m_pixelsPerSecond = pixelsPerSecond;
        m_timeOffset = timeOffset;
        refresh();
    }
}

void AnimationTrackView::setRuler(AnimationRuler *ruler) {
    m_ruler = ruler;
}

void AnimationTrackView::setTimeStateChangedCallback(std::function<void()> callback) {
    m_timeStateChanged = std::move(callback);
}

void AnimationTrackView::setHorizontalScrollCallback(std::function<void(int)> callback) {
    m_horizontalScroll = std::move(callback);
}

float AnimationTrackView::contentWidth(float minimumWidth) const {
    const AnimationClip *clip = m_model ? m_model->clip() : nullptr;
    const float duration = clip ? static_cast<float>(clip->duration()) / 1000.0f : 0.0f;
    const float rightMargin = clip ?
                2.0f * AnimationTimeline::minorTickStep(m_pixelsPerSecond) *
                m_pixelsPerSecond : 0.0f;
    return MAX(minimumWidth,
               duration * m_pixelsPerSecond + m_timeOriginOffset + rightMargin);
}

void AnimationTrackView::setContentWidthChangedCallback(std::function<void()> callback) {
    m_contentWidthChanged = std::move(callback);
}

void AnimationTrackView::refresh() {
    const float width = size().x;
    const float height = size().y;

    m_rectInstances.clear();
    m_keyInstances.clear();

    AnimationTracks *tracks = (m_model && m_model->clip()) ? &m_model->clip()->tracks() : nullptr;
    if(tracks) {
        const int visibleRows = MAX(0, static_cast<int>(height / TrackHeight));
        const size_t totalRows = m_trackOrder.empty() ? tracks->size() : m_trackOrder.size();
        const size_t rowCount = MIN(totalRows, static_cast<size_t>(visibleRows));

        for(size_t visualRow = 0; visualRow < rowCount; ++visualRow) {
            const int row = trackAtVisualRow(static_cast<int>(visualRow));
            if(row < 0 || static_cast<size_t>(row) >= tracks->size()) {
                continue;
            }
            const float y = height - static_cast<float>(visualRow + 1) * TrackHeight;
            const float rowHeight = MIN(static_cast<float>(TrackHeight), height - y);
            const Vector4 rowColor = (visualRow % 2) ?
                    Vector4(0.31f, 0.31f, 0.31f, 0.18f) :
                    Vector4(0.27f, 0.27f, 0.27f, 0.18f);
            appendRect(m_rectInstances, 0.0f, y, width, rowHeight, rowColor);

            const AnimationTrack &track = tracks->at(static_cast<size_t>(row));
            const float duration = static_cast<float>(track.duration()) / 1000.0f;
            const float clipStart = timeToX(0.0f);
            const float clipEnd = timeToX(duration);
            const float visibleStart = MAX(clipStart, 0.0f);
            const float visibleEnd = MIN(clipEnd, width);
            if(visibleEnd > visibleStart) {
                appendRect(m_rectInstances, visibleStart, y + 2.0f,
                           visibleEnd - visibleStart, MAX(rowHeight - 4.0f, 0.0f), gClipColor);
            }
        }
    }

    if(tracks) {
        const int visibleRows = MAX(0, static_cast<int>(height / TrackHeight));
        const size_t totalRows = m_trackOrder.empty() ? tracks->size() : m_trackOrder.size();
        const size_t rowCount = MIN(totalRows, static_cast<size_t>(visibleRows));
        for(size_t visualRow = 0; visualRow < rowCount; ++visualRow) {
            const int row = trackAtVisualRow(static_cast<int>(visualRow));
            if(row < 0 || static_cast<size_t>(row) >= tracks->size()) {
                continue;
            }
            const float y = height - static_cast<float>(visualRow + 1) * TrackHeight;
            const float rowHeight = MIN(static_cast<float>(TrackHeight), height - y);
            const float duration = static_cast<float>(
                        tracks->at(static_cast<size_t>(row)).duration()) / 1000.0f;
            const auto &keys = tracks->at(static_cast<size_t>(row)).curve().m_keys;
            for(size_t key = 0; key < keys.size(); ++key) {
                const bool previewDrag = m_draggingKey && m_model &&
                        m_model->clip() == m_dragClip && !m_model->isReadOnly() &&
                        row == m_dragRow && key == static_cast<size_t>(m_dragKey);
                const float position = previewDrag ? m_dragPosition : keys[key].m_position;
                const float x = timeToX(position * duration);
                if(x < -6.0f || x > width + 6.0f) {
                    continue;
                }
                const Vector4 color = (row == m_selectedRow &&
                                       key == static_cast<size_t>(m_selectedKey)) ?
                        gSelectedKeyColor : gKeyColor;
                appendKey(x, y + rowHeight * 0.5f, color);
            }
        }
    }

    m_rectTransformApplied = false;
    m_keyTransformApplied = false;

    repaint();
}

void AnimationTrackView::draw() {
    Canvas *uiCanvas = canvas();
    if(uiCanvas) {
        const Matrix4 currentTransform(worldTransform());
        const uint32_t currentHash = hash();
        if(m_frameMaterial) {
            updateInstanceTransform(m_rectInstances, m_rectTransform, m_rectTransformHash,
                                    m_rectTransformApplied, currentTransform, currentHash);
            updateInstanceTransform(m_keyInstances, m_keyTransform, m_keyTransformHash,
                                    m_keyTransformApplied, currentTransform, currentHash);
            drawInstances(uiCanvas, PipelineContext::defaultPlane(), m_rectInstances);
        }
        if(m_ruler) {
            m_ruler->drawGrid(uiCanvas, currentTransform, size().y);
        }
        if(m_frameMaterial) {
            drawInstances(uiCanvas, m_keyMesh, m_keyInstances);
        }
        Widget::draw();
    }
}

bool AnimationTrackView::onMouseDown(int x, int y) {
    m_mouseX = static_cast<float>(x);
    y = static_cast<int>(size().y) - y;
    if(Widget::isShiftPressed()) {
        m_panning = true;
        m_panLastX = Widget::mousePosition().x;
        return true;
    }

    if(!m_model || !m_model->clip()) {
        return false;
    }
    const int visualRow = (static_cast<int>(size().y) - y) / TrackHeight;
    const int row = trackAtVisualRow(visualRow);
    AnimationTracks &tracks = m_model->clip()->tracks();
    if(row < 0 || static_cast<size_t>(row) >= tracks.size()) {
        return false;
    }

    AnimationTrack &track = tracks[row];
    const float duration = static_cast<float>(track.duration());
    int index = 0;
    for(const auto &key : track.curve().m_keys) {
        const float keyX = timeToX(key.m_position * duration / 1000.0f);
        if(std::fabs(keyX - m_mouseX) < 8.0f) {
            m_editor->selectKey(row, index);
            if(m_model->isReadOnly()) {
                return true;
            }
            m_dragRow = row;
            m_dragKey = index;
            m_dragClip = m_model->clip();
            m_dragPosition = key.m_position;
            m_initialDragPosition = key.m_position;
            m_originalTracks = tracks;
            m_draggingKey = true;
            return true;
        }
        ++index;
    }

    if(m_editor->isKeyCreationMode()) {
        const float time = MAX(0.0f, timeAt(m_mouseX)) * 1000.0f;
        m_editor->insertKey(row, duration > 0.0f ? time / duration : 0.0f);
        return true;
    }

    m_editor->selectKey(row, -1);
    return true;
}

bool AnimationTrackView::onMouseMove(int x, int y) {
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
    if(m_draggingKey && (!m_model || !m_model->clip() || m_model->clip() != m_dragClip ||
                         m_model->isReadOnly())) {
        m_draggingKey = false;
        m_dragClip = nullptr;
        m_originalTracks.clear();
        refresh();
        return true;
    }
    if(m_draggingKey && m_model && m_model->clip() && m_dragRow >= 0) {
        AnimationTracks &tracks = m_model->clip()->tracks();
        if(static_cast<size_t>(m_dragRow) < tracks.size()) {
            AnimationTrack &track = tracks[m_dragRow];
            const float duration = static_cast<float>(track.duration());
            if(duration > 0.0f && static_cast<size_t>(m_dragKey) < track.curve().m_keys.size()) {
                const float time = std::round(MAX(0.0f, timeAt(m_mouseX)) * 100.0f) / 100.0f;
                m_dragPosition = time * 1000.0f / duration;
                refresh();
            }
        }
        return true;
    }
    return false;
}

bool AnimationTrackView::onMouseUp(int x, int y) {
    A_UNUSED(x);
    A_UNUSED(y);
    if(m_panning) {
        m_panning = false;
        return true;
    }
    if(m_draggingKey) {
        m_draggingKey = false;
        if(m_model && m_model->clip() == m_dragClip && !m_model->isReadOnly() &&
           m_dragPosition != m_initialDragPosition) {
            m_editor->moveKey(m_dragRow, m_dragKey, m_dragPosition, m_originalTracks);
        }
        m_dragClip = nullptr;
        m_originalTracks.clear();
        refresh();
        return true;
    }
    return false;
}

bool AnimationTrackView::onMouseWheel(int delta, bool horizontal) {
    if(horizontal || Widget::isShiftPressed()) {
        if(m_horizontalScroll) {
            m_horizontalScroll(-delta * 40);
        }
        return true;
    }

    const float oldScale = m_pixelsPerSecond;
    const float zoom = std::pow(1.1f, static_cast<float>(delta));
    m_pixelsPerSecond = MIN(MAX(oldScale * zoom, 10.0f), 5000.0f);
    refresh();
    notifyTimeStateChanged();
    if(m_contentWidthChanged) {
        m_contentWidthChanged();
    }
    return true;
}

void AnimationTrackView::boundChanged(const Vector2 &size) {
    Image::boundChanged(size);
    refresh();
}

float AnimationTrackView::timeAt(float x) const {
    return m_timeOffset + (x - m_timeOriginOffset) / m_pixelsPerSecond;
}

float AnimationTrackView::timeToX(float time) const {
    return m_timeOriginOffset + (time - m_timeOffset) * m_pixelsPerSecond;
}

int AnimationTrackView::trackAtVisualRow(int row) const {
    if(row < 0) {
        return -1;
    }
    if(m_trackOrder.empty()) {
        return row;
    }
    return static_cast<size_t>(row) < m_trackOrder.size() ? m_trackOrder[row] : -1;
}

void AnimationTrackView::notifyTimeStateChanged() {
    if(m_timeStateChanged) {
        m_timeStateChanged();
    }
}

void AnimationTrackView::appendInstance(ByteArray &buffer, float x, float y, float width,
                                      float height, const Vector4 &color) {
    if(width <= 0.0f || height <= 0.0f) {
        return;
    }
    if(!m_frameMaterial) {
        return;
    }

    const uint32_t uniformSize = m_frameMaterial->material()->uniformSize();
    if(m_instanceStride < uniformSize || uniformSize < sizeof(Matrix4)) {
        return;
    }
    m_frameMaterial->setVector4("backgroundColor", &color);

    const ByteArray &uniform = m_frameMaterial->rawUniformBuffer();
    if(uniform.size() < uniformSize) {
        return;
    }

    Matrix4 transform;
    transform[0] = width;
    transform[5] = height;
    transform[12] = x + width * 0.5f;
    transform[13] = y + height * 0.5f;

    const size_t offset = buffer.size();
    buffer.resize(offset + m_instanceStride);
    std::memcpy(buffer.data() + offset, uniform.data(), uniformSize);
    std::memcpy(buffer.data() + offset, &transform, sizeof(Matrix4));
}

void AnimationTrackView::appendRect(ByteArray &buffer, float x, float y, float width, float height,
                                  const Vector4 &color) {
    appendInstance(buffer, x, y, width, height, color);
}

void AnimationTrackView::appendKey(float x, float y, const Vector4 &color) {
    appendInstance(m_keyInstances, x - 5.0f, y - 5.0f, 10.0f, 10.0f, color);
}

void AnimationTrackView::updateInstanceTransform(ByteArray &buffer, Matrix4 &appliedTransform,
                                                uint32_t &appliedHash, bool &isApplied,
                                                const Matrix4 &currentTransform, uint32_t currentHash) {
    if(buffer.empty() || m_instanceStride < sizeof(Matrix4)) {
        appliedTransform = currentTransform;
        appliedHash = currentHash;
        isApplied = true;
        return;
    }
    if(isApplied && appliedHash == currentHash) {
        return;
    }

    const Matrix4 delta = isApplied ? currentTransform * appliedTransform.inverse() : currentTransform;
    for(size_t offset = 0; offset + sizeof(Matrix4) <= buffer.size(); offset += m_instanceStride) {
        Matrix4 instanceTransform;
        std::memcpy(&instanceTransform, buffer.data() + offset, sizeof(Matrix4));
        instanceTransform = delta * instanceTransform;
        std::memcpy(buffer.data() + offset, &instanceTransform, sizeof(Matrix4));
    }
    appliedTransform = currentTransform;
    appliedHash = currentHash;
    isApplied = true;
}

void AnimationTrackView::drawInstances(Canvas *uiCanvas, Mesh *mesh, ByteArray &buffer) {
    if(!m_frameMaterial) {
        return;
    }
    m_frameMaterial->setInstanceBuffer(nullptr);
    if(!mesh || buffer.empty()) {
        return;
    }
    m_frameMaterial->setInstanceBuffer(&buffer);
    uiCanvas->drawMesh(mesh, m_frameMaterial);
    m_frameMaterial->setInstanceBuffer(nullptr);
}
