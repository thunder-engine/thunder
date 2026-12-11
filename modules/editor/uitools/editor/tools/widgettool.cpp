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
#include "widgettool.h"

#include <gizmos.h>
#include <input.h>

#include <cmath>

#include <viewport/handles.h>

#include "components/widget.h"
#include "components/canvas.h"

WidgetTool::WidgetTool(WidgetToolController *controller) :
        m_controller(controller),
        m_uiView(nullptr),
        m_uiScale(1.0f),
        m_uiCursorActive(false),
        m_sensor(5.0f) {

}

void WidgetTool::setUIKitView(Widget *view) {
    resetUIKitCursor();
    m_uiView = view;
}

void WidgetTool::resetUIKitCursor() {
    if(m_uiView && m_uiCursorActive) {
        if(Canvas *canvas = m_uiView->canvas()) {
            canvas->restoreCursorOverride(m_uiView);
        }
    }
    m_uiCursorActive = false;
}

void WidgetTool::beginControl() {
    EditorTool::beginControl();

    m_propertiesBefore.clear();
    Widget *rect = m_controller ? m_controller->widgetToolSelected() : nullptr;
    if(!rect) {
        return;
    }

    const MetaObject *meta = rect->metaObject();
    for(int i = 0; i < meta->propertyCount(); i++) {
        MetaProperty property = meta->property(i);
        m_propertiesBefore[property.name()] = property.read(rect);
    }

    m_position = rect->position();
    if(!m_uiView) {
        m_savedWorld = m_world;
    }

    Vector2 pivot(rect->pivot());
    m_min = Vector2(m_position) - (rect->size() * pivot);
    m_max = Vector2(m_position) + (rect->size() * (Vector2(1.0f) - pivot));
}

void WidgetTool::endControl() {
    Widget *widget = m_controller ? m_controller->widgetToolSelected() : nullptr;
    if(!widget || m_propertiesBefore.empty()) {
        return;
    }

    VariantMap propertiesAfter;
    const MetaObject *meta = widget->metaObject();
    for(int i = 0; i < meta->propertyCount(); i++) {
        MetaProperty property = meta->property(i);
        propertiesAfter[property.name()] = property.read(widget);
    }

    m_controller->widgetToolCommit(widget, m_propertiesBefore, propertiesAfter);
    m_propertiesBefore.clear();
    m_controller->widgetToolNotifyChanged();
}

void WidgetTool::cancelControl() {
    Widget *widget = m_controller ? m_controller->widgetToolSelected() : nullptr;
    if(!widget || m_propertiesBefore.empty()) {
        return;
    }

    const MetaObject *meta = widget->metaObject();
    for(int i = 0; i < meta->propertyCount(); i++) {
        MetaProperty property = meta->property(i);
        widget->blockSignals(true);
        property.write(widget, m_propertiesBefore[property.name()]);
        widget->blockSignals(false);
    }
    m_propertiesBefore.clear();
    m_controller->widgetToolNotifyChanged();
}

void WidgetTool::setTranslation(const Vector3 &position) {
    m_translationPosition = position;
}

void WidgetTool::update(bool pivot, bool local, bool snap) {
    EditorTool::update(pivot, local, snap);

    Widget *rect = m_controller ? m_controller->widgetToolSelected() : nullptr;
    if(!rect) {
        return;
    }

    // Anchor cross
    Widget *parent = rect->parentWidget();
    if(parent == nullptr) {
        return;
    }

    Vector4 area(rect->clipRegion());
    Vector3 size(area.z, area.w, 0.0f);
    Vector3 center(area.x + area.z * 0.5f, area.y + area.w * 0.5f, 0.0f);
    if(Canvas *canvas = rect->canvas()) {
        center = Vector3(canvas->mapFromContent(Vector2(center.x, center.y)), 0.0f);
        size *= canvas->contentScale();
    }
    Handles::s_Color = Handles::s_Normal;

    center -= m_translationPosition;

    if(parent->layout()) {
        Gizmos::drawWireRectangle(center, size, Vector4(0.9f));
    } else {
        Vector2 minAnchor(rect->minAnchors());
        Vector2 maxAnchor(rect->maxAnchors());

        drawAnchors(center, size, minAnchor, maxAnchor);

        int axis;
        bool isDrag = m_controller && m_controller->widgetToolIsDragging();
        m_world = Handles::rectTool(center, size, axis, false, isDrag);

        if(isDrag) {
            applyControl(rect, parent, center, minAnchor, true);
        }

        Input::CursorShape shape = Input::CURSOR_ARROW;
        if(Handles::s_Axes == (Handles::TOP | Handles::BOTTOM | Handles::LEFT | Handles::RIGHT)) {
            shape = Input::CURSOR_ALLSIZE;
        } else if(Handles::s_Axes == (Handles::TOP | Handles::RIGHT)) {
            shape = Input::CURSOR_BDIAGSIZE;
        } else if(Handles::s_Axes == (Handles::TOP | Handles::LEFT)) {
            shape = Input::CURSOR_FDIAGSIZE;
        } else if(Handles::s_Axes == (Handles::BOTTOM | Handles::RIGHT)) {
            shape = Input::CURSOR_FDIAGSIZE;
        } else if(Handles::s_Axes == (Handles::BOTTOM | Handles::LEFT)) {
            shape = Input::CURSOR_BDIAGSIZE;
        } else if(Handles::s_Axes == Handles::TOP || Handles::s_Axes == Handles::BOTTOM) {
            shape = Input::CURSOR_VERSIZE;
        } else if(Handles::s_Axes == Handles::LEFT || Handles::s_Axes == Handles::RIGHT) {
            shape = Input::CURSOR_HORSIZE;
        }

        Input::mouseSetCursor(shape);
    }
}

void WidgetTool::updateUIKit(const Vector2 &viewPosition, const Vector2 &contentPosition,
                             float contentScale, bool snap) {
    if(!m_uiView || !m_controller) {
        return;
    }

    m_uiScale = MAX(contentScale * m_uiView->worldScale(), 0.0001f);
    if(!m_controller->widgetToolIsDragging() && !m_uiView->isHovered(viewPosition)) {
        resetUIKitCursor();
        return;
    }

    Widget *widget = m_controller->widgetToolSelected();
    if(!widget && Input::isMouseButtonDown(Input::MOUSE_LEFT)) {
        m_controller->widgetToolSelectAt(contentPosition);
        return;
    }
    if(!widget) {
        resetUIKitCursor();
        return;
    }

    uint8_t axes = 0;
    const Vector4 area(widget->clipRegion());
    const float tolerance = 7.0f / m_uiScale;
    if(widget->parentWidget() && !widget->parentWidget()->layout() &&
       area.z > 0.0f && area.w > 0.0f) {
        const float left = area.x;
        const float right = area.x + area.z;
        const float bottom = area.y;
        const float top = area.y + area.w;
        const bool insideX = contentPosition.x >= left - tolerance &&
                             contentPosition.x <= right + tolerance;
        const bool insideY = contentPosition.y >= bottom - tolerance &&
                             contentPosition.y <= top + tolerance;
        if(insideX && insideY) {
            if(std::abs(contentPosition.x - left) <= tolerance) axes |= Handles::LEFT;
            if(std::abs(contentPosition.x - right) <= tolerance) axes |= Handles::RIGHT;
            if(std::abs(contentPosition.y - bottom) <= tolerance) axes |= Handles::BOTTOM;
            if(std::abs(contentPosition.y - top) <= tolerance) axes |= Handles::TOP;
            if(axes == 0) {
                axes = Handles::LEFT | Handles::RIGHT | Handles::BOTTOM | Handles::TOP;
            }
        }
    }

    if(!m_controller->widgetToolIsDragging()) {
        if(axes == 0) {
            resetUIKitCursor();
        } else {
            Input::CursorShape shape = Input::CURSOR_ALLSIZE;
            if(axes == (Handles::TOP | Handles::RIGHT) ||
               axes == (Handles::BOTTOM | Handles::LEFT)) {
                shape = Input::CURSOR_BDIAGSIZE;
            } else if(axes == (Handles::TOP | Handles::LEFT) ||
                      axes == (Handles::BOTTOM | Handles::RIGHT)) {
                shape = Input::CURSOR_FDIAGSIZE;
            } else if(axes == Handles::TOP || axes == Handles::BOTTOM ||
                      axes == (Handles::TOP | Handles::BOTTOM)) {
                shape = Input::CURSOR_VERSIZE;
            } else if(axes == Handles::LEFT || axes == Handles::RIGHT ||
                      axes == (Handles::LEFT | Handles::RIGHT)) {
                shape = Input::CURSOR_HORSIZE;
            }
            if(Canvas *canvas = m_uiView->canvas()) {
                canvas->setCursorOverride(m_uiView, shape);
                m_uiCursorActive = true;
            }
        }
    }

    if(Input::isMouseButtonDown(Input::MOUSE_RIGHT) &&
       m_controller->widgetToolIsDragging()) {
        cancelControl();
        m_controller->widgetToolSetDragging(false);
        return;
    }

    if(Input::isMouseButtonDown(Input::MOUSE_LEFT) &&
       !m_controller->widgetToolIsDragging() && m_uiView->isHovered(viewPosition)) {
        if(axes != 0 && widget->parentWidget() && !widget->parentWidget()->layout()) {
            Handles::s_Axes = axes;
            Widget *parent = widget->parentWidget();
            m_world = Vector3(parent->worldTransform().inverse() *
                              Vector3(contentPosition, 0.0f));
            beginControl();
            m_savedWorld = m_world;
            m_controller->widgetToolSetDragging(true);
        } else {
            m_controller->widgetToolSelectAt(contentPosition);
            return;
        }
    }

    if(m_controller->widgetToolIsDragging()) {
        if(Input::isMouseButton(Input::MOUSE_LEFT)) {
            Widget *dragged = m_controller->widgetToolSelected();
            Widget *parent = dragged ? dragged->parentWidget() : nullptr;
            if(parent && !parent->layout()) {
                m_world = Vector3(parent->worldTransform().inverse() *
                                  Vector3(contentPosition, 0.0f));
                const Vector4 dragArea(dragged->clipRegion());
                const Vector3 center(dragArea.x + dragArea.z * 0.5f,
                                     dragArea.y + dragArea.w * 0.5f, 0.0f);
                applyControl(dragged, parent, center, dragged->minAnchors(), snap);
            }
        } else if(Input::isMouseButtonUp(Input::MOUSE_LEFT)) {
            endControl();
            m_controller->widgetToolSetDragging(false);
        }
    }
}

void WidgetTool::drawUIKitGizmos(Widget *widget, float contentScale) {
    if(!widget) {
        return;
    }

    const Vector4 area(widget->clipRegion());
    if(area.z <= 0.0f || area.w <= 0.0f) {
        return;
    }

    const Vector3 center(area.x + area.z * 0.5f, area.y + area.w * 0.5f, 0.0f);
    const Vector2 size(area.z, area.w);
    Handles::s_Color = Handles::s_Normal;
    Gizmos::drawWireRectangle(center, size, Handles::s_Normal);

    Widget *parent = widget->parentWidget();
    if(!parent || parent->layout()) {
        return;
    }

    drawAnchors(center, Vector3(size, 0.0f), widget->minAnchors(),
                widget->maxAnchors(), contentScale);

    const float handleSize = 8.0f / MAX(contentScale, 0.0001f);
    const Vector3 halfSize(handleSize * 0.5f);
    const Vector3 corners[] = {
        Vector3(area.x, area.y, 0.0f),
        Vector3(area.x, area.y + area.w, 0.0f),
        Vector3(area.x + area.z, area.y, 0.0f),
        Vector3(area.x + area.z, area.y + area.w, 0.0f)
    };
    for(const Vector3 &corner : corners) {
        Gizmos::drawSolidBox(corner, halfSize * 2.0f, Handles::s_Normal);
    }
}

void WidgetTool::applyControl(Widget *widget, Widget *parent, const Vector3 &center,
                              const Vector2 &minAnchor, bool snap) {
    if(!widget || !parent) {
        return;
    }

    const Vector3 delta(m_world - m_savedWorld);
    if(delta.length() < 1.0f) {
        return;
    }

    Vector2 minimum(m_min);
    Vector2 maximum(m_max);
    if(Handles::s_Axes & Handles::TOP) maximum.y += delta.y;
    if(Handles::s_Axes & Handles::BOTTOM) minimum.y += delta.y;
    if(Handles::s_Axes & Handles::LEFT) minimum.x += delta.x;
    if(Handles::s_Axes & Handles::RIGHT) maximum.x += delta.x;

    if(snap) {
        snapSolver(minimum, maximum, minAnchor, parent, parent, Vector2(center));
        for(Widget *child : parent->childWidgets()) {
            if(child != widget) {
                snapSolver(minimum, maximum, minAnchor, child, parent, Vector2(center));
            }
        }
    }

    const Vector2 size(maximum - minimum);
    widget->setSize(size);
    widget->setPosition(Vector3(minimum + size * widget->pivot(), m_position.z));
    if(m_controller) {
        m_controller->widgetToolNotifyChanged();
    }
}

void WidgetTool::drawAnchors(const Vector3 &center, const Vector3 &size,
                             const Vector2 &minAnchor, const Vector2 &maxAnchor,
                             float scale) {
    Vector3 lt(center.x - (0.5f - minAnchor.x) * size.x,
               center.y + (maxAnchor.y - 0.5f) * size.y, 0.0f);

    Vector3 lb(center.x - (0.5f - minAnchor.x) * size.x,
               center.y - (0.5f - minAnchor.y) * size.y, 0.0f);

    Vector3 rt(center.x + (maxAnchor.x - 0.5f) * size.x,
               center.y + (maxAnchor.y - 0.5f) * size.y, 0.0f);

    Vector3 rb(center.x + (maxAnchor.x - 0.5f) * size.x,
               center.y - (0.5f - minAnchor.y) * size.y, 0.0f);

    const float markerScale = 1.0f / MAX(scale, 0.0001f);
    const Vector3 cornerA(10.0f * markerScale, -5.0f * markerScale, 0.0f);
    const Vector3 cornerB(5.0f * markerScale, -10.0f * markerScale, 0.0f);
    const Vector3 cornerC(10.0f * markerScale, 5.0f * markerScale, 0.0f);
    const Vector3 cornerD(5.0f * markerScale, 10.0f * markerScale, 0.0f);

    Vector3Vector points = {lt, lt - cornerA, lt - cornerB,
                            lb, lb - cornerC, lb - cornerD,
                            rt, rt + cornerC, rt + cornerD,
                            rb, rb + cornerA, rb + cornerB};
    IndexVector indices = {0, 1, 1, 2, 2, 0,
                           3, 4, 4, 5, 5, 3,
                           6, 7, 7, 8, 8, 6,
                           9,10,10,11,11, 9};

    Gizmos::drawLines(points, indices, Vector4(1.0f));
}

TString WidgetTool::icon() const {
    return ".embedded/composer.png/Transform";
}

TString WidgetTool::image() const {
    return ":/Images/editor/Transform.png";
}

TString WidgetTool::name() const {
    return "Widget Transform";
}

TString WidgetTool::component() const {
    return Widget::metaClass()->name();
}

bool WidgetTool::snapHelperX(Vector2 &min, Vector2 &max, const Vector2 &point, bool isMove) const {
    float extent((max.x - min.x) * 0.5f);
    float center = min.x + extent;

    if(isMove && center > point.x - m_sensor && center < point.x + m_sensor) {
        min.x = point.x - extent;
        max.x = point.x + extent;
        return true;
    }

    if(min.x > point.x - m_sensor && min.x < point.x + m_sensor) {
        min.x = point.x;
        if(isMove) {
            max.x = point.x + extent * 2.0f;
        }
        return true;
    }

    if(max.x > point.x - m_sensor && max.x < point.x + m_sensor) {
        if(isMove) {
            min.x = point.x - extent * 2.0f;
        }
        max.x = point.x;
        return true;
    }

    return false;
}

bool WidgetTool::snapHelperY(Vector2 &min, Vector2 &max, const Vector2 &point, bool isMove) const {
    float extent((max.y - min.y) * 0.5f);
    float center = min.y + extent;

    if(isMove && center > point.y - m_sensor && center < point.y + m_sensor) {
        min.y = point.y - extent;
        max.y = point.y + extent;
        return true;
    }

    if(min.y > point.y - m_sensor && min.y < point.y + m_sensor) {
        min.y = point.y;
        if(isMove) {
            max.y = point.y + extent * 2.0f;
        }
        return true;
    }

    if(max.y > point.y - m_sensor && max.y < point.y + m_sensor) {
        if(isMove) {
            min.y = point.y - extent * 2.0f;
        }
        max.y = point.y;
        return true;
    }

    return false;
}

void WidgetTool::snapSolver(Vector2 &min, Vector2 &max, const Vector2 &minAnchor, Widget *rect, Widget *parent, const Vector2 &translation) const {
    if(rect) {
        Vector2 rectPosition(rect->position());
        rectPosition -= parent->position();
        Vector2 rectPivot(rect->pivot());
        Vector2 rectSize(rect->size());

        Vector2 rectMin(rectPosition - rectSize * rectPivot);
        Vector2 rectMax(rectPosition + rectSize * (Vector2(1.0f) - rectPivot));

        Vector2 shift;
        if(rect == parent) {
            shift = Vector2(rectSize.x * (0.5f - minAnchor.x),
                            rectSize.y * (0.5f - minAnchor.y));
        }

        bool isMove = Handles::s_Axes == (Handles::TOP | Handles::BOTTOM | Handles::LEFT | Handles::RIGHT);

        Vector2 rectExtent((rectMax - rectMin) * 0.5f);
        Vector2 rectCenter(rectMin + rectExtent);

        // Center X
        if(snapHelperX(min, max, rectCenter + shift, isMove)) {
            Vector2 v1(rectCenter.x, MIN(rectMin.y, min.y - shift.y));
            Vector2 v2(rectCenter.x, MAX(rectMax.y, max.y - shift.y));
            Gizmos::drawLines({Vector3(v1 + translation, 0.0f),
                               Vector3(v2 + translation, 0.0f)}, {0, 1}, Handles::s_zColor);
        }

        // Center Y
        if(snapHelperY(min, max, rectCenter + shift, isMove)) {
            Vector2 v1(MIN(rectMin.x, min.x - shift.x), rectCenter.y);
            Vector2 v2(MAX(rectMax.x, max.x - shift.x), rectCenter.y);
            Gizmos::drawLines({Vector3(v1 + translation, 0.0f),
                               Vector3(v2 + translation, 0.0f)}, {0, 1}, Handles::s_zColor);
        }

        // Min X
        if(snapHelperX(min, max, rectMin + shift, isMove)) {
            Vector2 v1(rectMin.x, MIN(rectMin.y, min.y - shift.y));
            Vector2 v2(rectMin.x, MAX(rectMax.y, max.y - shift.y));
            Gizmos::drawLines({Vector3(v1 + translation, 0.0f),
                               Vector3(v2 + translation, 0.0f)}, {0, 1}, Handles::s_zColor);
        }

        // Min Y
        if(snapHelperY(min, max, rectMin + shift, isMove)) {
            Vector2 v1(MIN(rectMin.x, min.x - shift.x), rectMin.y);
            Vector2 v2(MAX(rectMax.x, max.x - shift.x), rectMin.y);
            Gizmos::drawLines({Vector3(v1 + translation, 0.0f),
                               Vector3(v2 + translation, 0.0f)}, {0, 1}, Handles::s_zColor);
        }

        // Max X
        if(snapHelperX(min, max, rectMax + shift, isMove)) {
            Vector2 v1(rectMax.x, MIN(rectMin.y, min.y - shift.y));
            Vector2 v2(rectMax.x, MAX(rectMax.y, max.y - shift.y));
            Gizmos::drawLines({Vector3(v1 + translation, 0.0f),
                               Vector3(v2 + translation, 0.0f)}, {0, 1}, Handles::s_zColor);
        }

        // Max Y
        if(snapHelperY(min, max, rectMax + shift, isMove)) {
            Vector2 v1(MIN(rectMin.x, min.x - shift.x), rectMax.y);
            Vector2 v2(MAX(rectMax.x, max.x - shift.x), rectMax.y);
            Gizmos::drawLines({Vector3(v1 + translation, 0.0f),
                               Vector3(v2 + translation, 0.0f)}, {0, 1}, Handles::s_zColor);
        }
    }
}
