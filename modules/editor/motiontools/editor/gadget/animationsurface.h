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
#ifndef ANIMATIONSURFACE_H
#define ANIMATIONSURFACE_H

#include <widget.h>

#include <vector>

class Frame;
class Canvas;
class MaterialInstance;
class Layout;
class AnimationClip;
class AnimationController;
class AnimationEdit;
class AnimationRuler;
class AnimationTrackView;
class ScrollArea;

class AnimationSurface : public Widget {
public:
    explicit AnimationSurface(AnimationEdit *editor);
    ~AnimationSurface() override;

    void setModel(AnimationController *model);
    void setPosition(uint32_t position);
    void setSelection(int row, int key);
    void setTrackOrder(const std::vector<int> &rows);
    void syncVerticalScroll(int value);
    void syncHorizontalScroll(int value);
    void refresh();
    void resetTrackScroll();
    void fitClipToView();
    bool isHorizontalScrollBarVisible() const;
    void draw() override;

protected:
    void boundChanged(const Vector2 &size) override;

private:
    void updateRulerScrollState();

private:
    AnimationEdit *m_editor;
    AnimationController *m_model;
    AnimationTrackView *m_trackView;
    Frame *m_gridBackground;
    MaterialInstance *m_playheadMaterial;
    AnimationRuler *m_rulerView;
    Layout *m_timelineLayout;
    ScrollArea *m_rulerScrollArea;
    ScrollArea *m_scrollArea;
    Widget *m_scrollContent;
    AnimationClip *m_clip;
    uint32_t m_position;
    bool m_fitClipPending;
};

#endif // ANIMATIONSURFACE_H
