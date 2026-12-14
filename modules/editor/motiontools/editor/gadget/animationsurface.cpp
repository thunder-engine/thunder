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
#include "animationsurface.h"

#include "animationedit.h"
#include "animationcontroller.h"
#include "widgets/animationruler.h"
#include "widgets/animationtrackview.h"
#include "widgets/animationtimeline.h"

#include <amath.h>
#include <canvas.h>
#include <engine.h>
#include <log.h>
#include <resources/animationclip.h>
#include <resources/material.h>
#include <pipelinecontext.h>

#include <widget.h>
#include <abstractscrollarea.h>
#include <frame.h>
#include <layout.h>
#include <scrollbar.h>

namespace {
    const int RowHeight = AnimationTrackView::TrackHeight;
    const float ScrollBarExtent = 16.0f;
    const Vector4 PlayheadColor(0.9f, 0.18f, 0.18f, 1.0f);
}

class ScrollArea : public AbstractScrollArea {
    A_OBJECT(ScrollArea, AbstractScrollArea, UI)
    A_METHODS(
        A_SIGNAL(ScrollArea::sizeChanged),
        A_SIGNAL(ScrollArea::verticalScrollChanged),
        A_SIGNAL(ScrollArea::horizontalScrollChanged)
    )
    A_NOENUMS()

public:
    void refreshScrollRange() {
        updateScrollRange();
    }

    void sizeChanged();
    void verticalScrollChanged(int value);
    void horizontalScrollChanged(int value);

protected:
    void onVScrollChanged(int value) override {
        AbstractScrollArea::onVScrollChanged(value);
        emitSignal(_SIGNAL(verticalScrollChanged(int)), value);
    }

    void onHScrollChanged(int value) override {
        AbstractScrollArea::onHScrollChanged(value);
        emitSignal(_SIGNAL(horizontalScrollChanged(int)), value);
    }

    void boundChanged(const Vector2 &size) override {
        AbstractScrollArea::boundChanged(size);
        emitSignal(_SIGNAL(sizeChanged()));
    }
};

AnimationSurface::AnimationSurface(AnimationEdit *editor) :
        m_editor(editor),
        m_model(nullptr),
        m_trackView(new AnimationTrackView(editor)),
        m_gridBackground(new Frame),
        m_playheadMaterial(nullptr),
        m_rulerView(new AnimationRuler(editor)),
        m_timelineLayout(new Layout),
        m_rulerScrollArea(new ScrollArea),
        m_scrollArea(new ScrollArea),
        m_scrollContent(new Widget),
        m_clip(nullptr),
        m_position(0),
        m_fitClipPending(false) {
    Material *frameShader = Engine::loadResource<Material>(".engine/Frame.shader");
    if(frameShader) {
        m_playheadMaterial = frameShader->createInstance();
        if(m_playheadMaterial) {
            const Vector4 zero(0.0f);
            m_playheadMaterial->setVector4("borderWidth", &zero);
            m_playheadMaterial->setVector4("borderRadius", &zero);
            m_playheadMaterial->setVector4("borderColor", &zero);
            m_playheadMaterial->setVector4("backgroundColor", &PlayheadColor);
        } else {
            Log(Log::ERR) << "Unable to create the animation surface playhead material.";
        }
    } else {
        Log(Log::ERR) << "Unable to load the animation surface playhead material.";
    }

    setName("AnimationSurface");
    setHorizontalPolicy(Widget::Expanding);
    setVerticalPolicy(Widget::Expanding);
    m_timelineLayout->setOrientation(Widget::Vertical);
    m_timelineLayout->setSpacing(0);
    setLayout(m_timelineLayout);

    m_rulerScrollArea->setName("AnimationRulerHeader");
    m_rulerScrollArea->setParent(this);
    m_rulerScrollArea->setSize(Vector2(0.0f, AnimationRuler::RulerHeight));
    m_rulerScrollArea->setHorizontalPolicy(Widget::Expanding);
    m_rulerScrollArea->setVerticalPolicy(Widget::Fixed);
    m_rulerScrollArea->setBackgroundColor(Vector4(0.0f, 0.0f, 0.0f, 0.0f));
    m_rulerScrollArea->setContent(m_rulerView);

    m_scrollArea->setParent(this);
    m_scrollArea->setHorizontalPolicy(Widget::Expanding);
    m_scrollArea->setVerticalPolicy(Widget::Expanding);
    m_scrollArea->setBackgroundColor(Vector4(0.0f, 0.0f, 0.0f, 0.0f));
    ScrollBar *verticalScrollBar = Widget::createWidget<ScrollBar>(
                "TimelineVerticalScroll", m_scrollArea);
    if(verticalScrollBar) {
        m_scrollArea->setVerticalScrollBar(verticalScrollBar);
        verticalScrollBar->setSingleStep(RowHeight);
    } else {
        Log(Log::ERR) << "Unable to create the animation timeline vertical scroll bar.";
    }
    ScrollBar *horizontalScrollBar = Widget::createWidget<ScrollBar>(
                "TimelineHorizontalScroll", m_scrollArea);
    if(horizontalScrollBar) {
        m_scrollArea->setHorizontalScrollBar(horizontalScrollBar);
        horizontalScrollBar->setSingleStep(40);
    } else {
        Log(Log::ERR) << "Unable to create the animation timeline horizontal scroll bar.";
    }
    m_scrollArea->setContent(m_scrollContent);

    m_gridBackground->setName("AnimationTimelineBackground");
    m_gridBackground->setParent(m_scrollContent);
    m_gridBackground->setAnchors(Vector2(0.0f), Vector2(0.0f));
    m_gridBackground->setPivot(Vector2(0.0f));
    m_gridBackground->setBackgroundColor(Vector4(0.18f, 0.18f, 0.18f, 1.0f));
    m_scrollContent->setSubWidget(m_gridBackground);

    m_trackView->setParent(m_scrollContent);
    m_trackView->setAnchors(Vector2(0.0f), Vector2(0.0f));
    m_trackView->setPivot(Vector2(0.0f));
    m_trackView->setRuler(m_rulerView);

    Object::connect(m_scrollArea, _SIGNAL(sizeChanged()), m_editor,
                    _SLOT(onTimelineSizeChanged()));
    Object::connect(m_scrollArea, _SIGNAL(verticalScrollChanged(int)), m_editor,
                    _SLOT(onTimelineVerticalScrollChanged(int)));
    Object::connect(m_scrollArea, _SIGNAL(horizontalScrollChanged(int)), m_editor,
                    _SLOT(onTimelineHorizontalScrollChanged(int)));
    m_trackView->setTimeStateChangedCallback([this]() {
        m_rulerView->setTimeState(m_trackView->pixelsPerSecond(), m_trackView->timeOffset());
    });
    m_rulerView->setTimeStateChangedCallback([this]() {
        m_trackView->setTimeState(m_rulerView->pixelsPerSecond(), m_rulerView->timeOffset());
    });
    const auto scrollTimeline = [this](int delta) {
        ScrollBar *horizontalScrollBar = m_scrollArea->horizontalScrollBar();
        if(horizontalScrollBar) {
            horizontalScrollBar->setValue(horizontalScrollBar->value() + delta);
        }
    };
    m_trackView->setHorizontalScrollCallback(scrollTimeline);
    m_rulerView->setHorizontalScrollCallback(scrollTimeline);
    const auto contentWidthChanged = [this]() {
        m_editor->onTimelineSizeChanged();
    };
    m_trackView->setContentWidthChangedCallback(contentWidthChanged);
    m_rulerView->setContentWidthChangedCallback(contentWidthChanged);
}

AnimationSurface::~AnimationSurface() {
    delete m_playheadMaterial;
}

void AnimationSurface::setModel(AnimationController *model) {
    m_model = model;
    AnimationClip *clip = m_model ? m_model->clip() : nullptr;
    const bool clipChanged = m_clip != clip;
    m_clip = clip;
    m_rulerView->setDurationMilliseconds(clip ? clip->duration() : 0);
    if(clipChanged) {
        m_trackView->resetTimeOffset();
        resetTrackScroll();
        m_fitClipPending = clip && clip->duration() > 0;
        fitClipToView();
    }
    refresh();
}

void AnimationSurface::setPosition(uint32_t position) {
    m_position = position;
    repaint();
}

void AnimationSurface::setSelection(int row, int key) {
    m_trackView->setSelection(row, key);
}

void AnimationSurface::setTrackOrder(const std::vector<int> &rows) {
    m_trackView->setTrackOrder(rows);
}

void AnimationSurface::syncVerticalScroll(int value) {
    if(m_scrollArea->verticalScrollBar()) {
        m_scrollArea->verticalScrollBar()->setValue(value);
    }
}

void AnimationSurface::syncHorizontalScroll(int value) {
    Vector3 position(m_rulerView->position());
    position.x = static_cast<float>(-value);
    m_rulerView->setPosition(position);
    updateRulerScrollState();
}

void AnimationSurface::updateRulerScrollState() {
    const ScrollBar *horizontalScrollBar = m_scrollArea->horizontalScrollBar();
    const float scrollOffset = horizontalScrollBar ?
                static_cast<float>(horizontalScrollBar->value()) : 0.0f;
    const Vector4 padding = m_rulerScrollArea->padding();
    const Vector4 border = m_rulerScrollArea->border();
    float viewportWidth = MAX(0.0f, m_rulerScrollArea->size().x -
                              padding.w - padding.y - border.w - border.y);
    if(horizontalScrollBar && horizontalScrollBar->pageStep() > 0) {
        viewportWidth = MIN(viewportWidth,
                            static_cast<float>(horizontalScrollBar->pageStep()));
    }
    m_rulerView->setScrollState(scrollOffset, viewportWidth);
}

void AnimationSurface::refresh() {
    const float scrollHeight = m_scrollArea->size().y;
    const bool hasClip = m_model && m_model->clip();
    m_trackView->setModel(m_model);
    const float timelineWidth = m_trackView->contentWidth(0.0f);
    float contentWidth = MAX(m_scrollArea->size().x, timelineWidth);
    float contentHeight = 0.0f;
    m_scrollContent->setSize(Vector2(contentWidth, contentHeight));
    m_scrollArea->refreshScrollRange();
    if(m_scrollArea->horizontalScrollBar()) {
        contentWidth = MAX(timelineWidth,
                           static_cast<float>(m_scrollArea->horizontalScrollBar()->pageStep()));
        m_scrollContent->setSize(Vector2(contentWidth, contentHeight));
        m_scrollArea->refreshScrollRange();
    }

    const AnimationTracks *tracks = hasClip ? &m_model->clip()->tracks() : nullptr;
    contentHeight = tracks ?
                static_cast<float>(tracks->size() * RowHeight) : 0.0f;
    m_scrollContent->setSize(Vector2(contentWidth, contentHeight));
    m_scrollArea->refreshScrollRange();
    const float viewportHeight = m_scrollArea->verticalScrollBar() ?
                static_cast<float>(m_scrollArea->verticalScrollBar()->pageStep()) : scrollHeight;
    contentHeight = MAX(contentHeight, viewportHeight);
    m_scrollContent->setSize(Vector2(contentWidth, contentHeight));
    m_scrollArea->refreshScrollRange();

    const bool verticalScrollVisible = m_scrollArea->verticalScrollBar() &&
            m_scrollArea->verticalScrollBar()->isVisible();
    m_rulerScrollArea->setPadding(Vector4(0.0f, verticalScrollVisible ? ScrollBarExtent : 0.0f,
                                          0.0f, 0.0f));

    m_gridBackground->setPosition(Vector3(0.0f, 0.0f, 0.0f));
    m_gridBackground->setSize(Vector2(contentWidth, contentHeight));

    m_trackView->setPosition(Vector3(0.0f, 0.0f, 0.0f));
    m_trackView->setSize(Vector2(contentWidth, contentHeight));
    m_trackView->refresh();

    m_rulerView->setSize(Vector2(contentWidth, AnimationRuler::RulerHeight));
    m_rulerView->setPosition(Vector3(-static_cast<float>(
                                        m_scrollArea->horizontalScrollBar() ?
                                        m_scrollArea->horizontalScrollBar()->value() : 0),
                                     0.0f, 0.0f));
    m_rulerView->refresh();
    updateRulerScrollState();
}

void AnimationSurface::draw() {
    Widget::draw();

    Canvas *uiCanvas = canvas();
    AnimationClip *clip = m_model ? m_model->clip() : nullptr;
    if(!uiCanvas || !m_playheadMaterial || !clip || clip->duration() <= 0) {
        return;
    }

    const ScrollBar *horizontalScrollBar = m_scrollArea->horizontalScrollBar();
    const float scrollOffset = horizontalScrollBar ?
                static_cast<float>(horizontalScrollBar->value()) : 0.0f;
    const float viewportWidth = horizontalScrollBar ?
                static_cast<float>(horizontalScrollBar->pageStep()) : m_scrollArea->size().x;
    const float time = static_cast<float>(m_position) / 1000.0f;
    const float contentX = m_trackView->timeOriginOffset() +
            (time - m_trackView->timeOffset()) * m_trackView->pixelsPerSecond();
    if(contentX + 1.0f < scrollOffset || contentX - 1.0f > scrollOffset + viewportWidth) {
        return;
    }

    const Vector3 worldPoint = m_trackView->worldTransform() * Vector3(contentX, 0.0f, 0.0f);
    const Vector3 localPoint = worldTransform().inverse() * worldPoint;
    const float bottomInset = horizontalScrollBar && horizontalScrollBar->isVisible() ?
                horizontalScrollBar->size().y : 0.0f;
    const float lineHeight = MAX(0.0f, size().y - bottomInset);
    if(lineHeight <= 0.0f) {
        return;
    }

    Matrix4 transform;
    transform[0] = 2.0f;
    transform[5] = lineHeight;
    transform[12] = localPoint.x + 1.0f;
    transform[13] = bottomInset + lineHeight * 0.5f;
    transform = worldTransform() * transform;

    uint32_t transformHash = hash();
    Mathf::hashCombine(transformHash, transform[0]);
    Mathf::hashCombine(transformHash, transform[5]);
    Mathf::hashCombine(transformHash, transform[12]);
    Mathf::hashCombine(transformHash, transform[13]);
    m_playheadMaterial->setTransform(transform, 0, transformHash);
    uiCanvas->setClipRegion(clipRegion());
    uiCanvas->drawMesh(PipelineContext::defaultPlane(), m_playheadMaterial);
    uiCanvas->disableClip();
}

bool AnimationSurface::isHorizontalScrollBarVisible() const {
    const ScrollBar *scrollBar = m_scrollArea->horizontalScrollBar();
    return scrollBar && scrollBar->isVisible();
}

void AnimationSurface::boundChanged(const Vector2 &size) {
    Widget::boundChanged(size);
    if(m_fitClipPending) {
        fitClipToView();
    }
    refresh();
}

void AnimationSurface::resetTrackScroll() {
    if(m_scrollArea->verticalScrollBar()) {
        m_scrollArea->verticalScrollBar()->setValue(0);
    }
    if(m_scrollArea->horizontalScrollBar()) {
        m_scrollArea->horizontalScrollBar()->setValue(0);
    }
}

void AnimationSurface::fitClipToView() {
    if(!m_clip || m_clip->duration() <= 0) {
        m_fitClipPending = false;
        return;
    }

    float viewportWidth = m_scrollArea->size().x;
    if(ScrollBar *horizontalScrollBar = m_scrollArea->horizontalScrollBar()) {
        viewportWidth = MIN(viewportWidth,
                            static_cast<float>(horizontalScrollBar->pageStep()));
    }
    if(viewportWidth <= 0.0f) {
        return;
    }

    const float duration = static_cast<float>(m_clip->duration()) / 1000.0f;
    float pixelsPerSecond = MAX(viewportWidth / duration, 10.0f);
    for(int iteration = 0; iteration < 16; ++iteration) {
        const float minorTickPixels = AnimationTimeline::minorTickStep(pixelsPerSecond) *
                pixelsPerSecond;
        pixelsPerSecond = MAX((viewportWidth - 4.0f * minorTickPixels) / duration, 10.0f);
    }
    pixelsPerSecond = MIN(pixelsPerSecond, 5000.0f);
    if(pixelsPerSecond <= 0.0f) {
        return;
    }

    const float originOffset = 2.0f * AnimationTimeline::minorTickStep(pixelsPerSecond) *
            pixelsPerSecond;
    m_trackView->setTimeState(pixelsPerSecond, 0.0f);
    m_trackView->setTimeOriginOffset(originOffset);
    m_rulerView->setTimeState(pixelsPerSecond, 0.0f);
    m_rulerView->setTimeOriginOffset(originOffset);
    updateRulerScrollState();
    resetTrackScroll();
    m_fitClipPending = false;
}
