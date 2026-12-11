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
#ifndef WIDGETTOOL_H
#define WIDGETTOOL_H

#include <editor/editortool.h>

class Widget;

class WidgetToolController {
public:
    virtual ~WidgetToolController() = default;

    virtual Widget *widgetToolSelected() const = 0;
    virtual bool widgetToolIsDragging() const = 0;
    virtual void widgetToolSetDragging(bool dragging) = 0;
    virtual void widgetToolSelectAt(const Vector2 &position) = 0;
    virtual void widgetToolCommit(Widget *widget, const VariantMap &before,
                                  const VariantMap &after) = 0;
    virtual void widgetToolNotifyChanged() = 0;
};

class WidgetTool : public EditorTool {
public:
    explicit WidgetTool(WidgetToolController *controller);

    void update(bool pivot, bool local, bool snap) override;
    void setUIKitView(Widget *view);
    void updateUIKit(const Vector2 &viewPosition, const Vector2 &contentPosition,
                     float contentScale, bool snap);
    void drawUIKitGizmos(Widget *widget, float contentScale);
    void resetUIKitCursor();

    void beginControl() override;
    void endControl() override;
    void cancelControl() override;

    void setTranslation(const Vector3 &position);

protected:
    TString icon() const override;
    TString image() const override;
    TString name() const override;

    TString component() const override;

    void applyControl(Widget *widget, Widget *parent, const Vector3 &center,
                      const Vector2 &minAnchor, bool snap);
    bool snapHelperX(Vector2 &min, Vector2 &max, const Vector2 &point, bool isMove) const;
    bool snapHelperY(Vector2 &min, Vector2 &max, const Vector2 &point, bool isMove) const;

    void snapSolver(Vector2 &min, Vector2 &max, const Vector2 &minAnchor, Widget *rect, Widget *parent, const Vector2 &translation) const;

    void drawAnchors(const Vector3 &center, const Vector3 &size, const Vector2 &minAnchor,
                     const Vector2 &maxAnchor, float scale = 1.0f);

protected:
    AABBox m_savedBox;

    Vector3 m_world;
    Vector3 m_savedWorld;
    Vector3 m_position;

    Vector3 m_translationPosition;
    Vector2 m_min;
    Vector2 m_max;

    WidgetToolController *m_controller;
    VariantMap m_propertiesBefore;
    Widget *m_uiView;
    float m_uiScale;
    bool m_uiCursorActive;

    float m_sensor;

};

#endif // WIDGETTOOL_H
