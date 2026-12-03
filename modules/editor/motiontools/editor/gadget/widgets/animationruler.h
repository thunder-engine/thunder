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
#ifndef ANIMATIONRULER_H
#define ANIMATIONRULER_H

#include <widget.h>

#include <functional>

class AnimationEdit;
class Font;
class Mesh;
class MaterialInstance;
class Canvas;

class AnimationRuler : public Widget {
public:
    enum {
        RulerHeight = 18
    };

public:
    explicit AnimationRuler(AnimationEdit *editor);
    ~AnimationRuler() override;

    void setTimeState(float pixelsPerSecond, float timeOffset);
    void setTimeOriginOffset(float offset);
    void setDurationMilliseconds(int duration);
    float pixelsPerSecond() const;
    float timeOffset() const;
    void setScrollState(float offset, float viewportWidth);
    void setTimeStateChangedCallback(std::function<void()> callback);
    void setContentWidthChangedCallback(std::function<void()> callback);
    void setHorizontalScrollCallback(std::function<void(int)> callback);
    void drawGrid(Canvas *canvas, const Matrix4 &transform, float height);

    void refresh();
    void draw() override;

    bool onMouseDown(int x, int y) override;
    bool onMouseMove(int x, int y) override;
    bool onMouseUp(int x, int y) override;
    bool onMouseWheel(int delta, bool horizontal) override;

protected:
    void boundChanged(const Vector2 &size) override;

private:
    float timeAt(float x) const;
    void rebuildLabels(long long firstLabel, long long lastLabel);
    void rebuildGrid(float startTime, float endTime);
    void notifyTimeStateChanged();
    static void fontUpdated(int state, void *ptr);
    static void materialUpdated(int state, void *ptr);
    static void gridMaterialUpdated(int state, void *ptr);

private:
    AnimationEdit *m_editor;
    int m_durationMilliseconds;
    float m_pixelsPerSecond;
    float m_timeOffset;
    float m_timeOriginOffset;
    float m_scrollOffset;
    float m_viewportWidth;
    float m_mouseX;
    float m_panLastX;
    bool m_scrubbing;
    bool m_panning;
    Font *m_font;
    Mesh *m_labelMesh;
    MaterialInstance *m_labelMaterial;
    Mesh *m_gridMesh;
    MaterialInstance *m_gridMaterial;
    bool m_labelsDirty;
    bool m_gridDirty;
    bool m_labelRangeValid;
    long long m_firstLabelIndex;
    long long m_lastLabelIndex;
    std::function<void()> m_timeStateChanged;
    std::function<void()> m_contentWidthChanged;
    std::function<void(int)> m_horizontalScroll;
};

#endif // ANIMATIONRULER_H
