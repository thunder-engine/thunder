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
#ifndef WIDGET_H
#define WIDGET_H

#include <object.h>
#include <uikit.h>
#include <astring.h>
#include <sprite.h>

class StyleSheet;

class Canvas;

class KeyEvent {
public:
    enum Modifier {
        Shift = 0x0001,
        Control = 0x0002,
        Alt = 0x0004,
        Super = 0x0008
    };

    KeyEvent(int keyCode, bool isPressed, bool isRepeat = false, int modifiers = 0);

    int keyCode() const;
    bool isPressed() const;
    bool isRepeat() const;
    int modifiers() const;

    bool isShiftPressed() const;
    bool isControlPressed() const;
    bool isAltPressed() const;

private:
    int m_keyCode;
    bool m_isPressed;
    bool m_isRepeat;
    int m_modifiers;
};

class Layout;

class UIKIT_EXPORT Widget : public Object {
    A_OBJECT(Widget, Object, UI)

    A_PROPERTIES(
        A_PROPERTYEX(Sprite *, icon, Widget::icon, Widget::setIcon, "editor=Asset"),
        A_PROPERTY(bool, enabled, Widget::isEnabled, Widget::setEnabled),
        A_PROPERTY(bool, visible, Widget::isVisible, Widget::setVisible),
        A_PROPERTYEX(Vector3, position, Widget::position, Widget::setPosition, "css=-uikit-position"),
        A_PROPERTY(float, rotation, Widget::rotation, Widget::setRotation),
        A_PROPERTY(float, scale, Widget::scale, Widget::setScale),
        A_PROPERTYEX(Vector2, size, Widget::size, Widget::setSize, "css=-uikit-size"),
        A_PROPERTY(Vector2, minimumSize, Widget::minimumSize, Widget::setMinimumSize),
        A_PROPERTYEX(Vector2, minAnchors, Widget::minAnchors, Widget::setMinAnchors, "css=-uikit-min-anchors"),
        A_PROPERTYEX(Vector2, maxAnchors, Widget::maxAnchors, Widget::setMaxAnchors, "css=-uikit-max-anchors"),
        A_PROPERTYEX(Vector2, pivot, Widget::pivot, Widget::setPivot, "css=-uikit-pivot"),
        A_PROPERTYEX(Vector4, margin, Widget::margin, Widget::setMargin, "css=margin"),
        A_PROPERTYEX(Vector4, border, Widget::border, Widget::setBorder, "css=border-width"),
        A_PROPERTYEX(Vector4, padding, Widget::padding, Widget::setPadding, "css=padding")
    )
    A_METHODS(
        A_SLOT(Widget::lower),
        A_SLOT(Widget::raise),
        A_SIGNAL(Widget::contextMenuRequested)
    )
    A_ENUMS(
        A_ENUM(Orientation,
            A_VALUE(Horizontal),
            A_VALUE(Vertical)
        )
    )

public:
    enum DragOperation {
        DragMove,
        DragCopy
    };

    enum Orientation {
        Horizontal,
        Vertical
    };

    enum SizePolicy {
        Fixed = 0,
        Preferred,
        Expanding
    };

    Widget();
    ~Widget() override;

    static Widget *createWidget(const TString &type, const TString &name, Object *parent = nullptr);
    template<typename T>
    static T *createWidget(const TString &name, Object *parent = nullptr) {
        return dynamic_cast<T *>(createWidget(T::metaClass()->name(), name, parent));
    }

    TString style() const;
    void setStyle(const TString &style);

    const StringList &classes() const;
    void addClass(const TString &name);

    Widget *parentWidget() const;
    std::list<Widget *> &childWidgets();

    bool isEnabled() const;
    virtual void setEnabled(bool enabled);
    bool isVisible() const;
    void setVisible(bool visible);

    Sprite *icon() const;
    void setIcon(Sprite *icon);

    Vector3 position() const;
    void setPosition(const Vector3 &position);
    float rotation() const;
    void setRotation(float rotation);
    float scale() const;
    void setScale(float scale);
    Vector3 worldPosition() const;
    float worldRotation() const;
    float worldScale() const;
    const Matrix4 &worldTransform() const;
    const std::list<Widget *> &children() const;

    virtual int stateIndex(const TString &state);

    Vector2 size() const;
    void setSize(const Vector2 &size);
    Vector2 minimumSize() const;
    void setMinimumSize(const Vector2 &size);
    Vector2 pivot() const;
    void setPivot(const Vector2 &pivot);
    Vector2 minAnchors() const;
    void setMinAnchors(const Vector2 &anchors);
    Vector2 maxAnchors() const;
    void setMaxAnchors(const Vector2 &anchors);
    void setAnchors(const Vector2 &minimum, const Vector2 &maximum);
    Vector4 margin() const;
    void setMargin(const Vector4 &margin);
    Vector4 border() const;
    void setBorder(const Vector4 &border);
    Vector4 padding() const;
    void setPadding(const Vector4 &padding);
    Vector2 mapFromGlobal(float x, float y);
    Layout *layout() const;
    void setLayout(Layout *layout);
    AABBox bound() const;
    int verticalPolicy() const;
    void setVerticalPolicy(SizePolicy policy);
    int horizontalPolicy() const;
    void setHorizontalPolicy(SizePolicy policy);
    Vector2 sizeHint() const;
    Vector4 clipRegion() const;

    virtual Canvas *canvas();

    bool isSubWidget() const;

    virtual void draw();

    virtual bool isHovered(const Vector2 &pos);

    virtual void update(const Vector2 &pos);

    // Call from a context-menu handler to stop propagation to parent widgets.
    void acceptContextMenuEvent();

    static Widget *focusWidget();

    static Vector2 mousePosition();
    static bool isDragActive();
    static TString dragMimeType();
    static bool isMouseButtonPressed(int button);
    static void clearMouseButtonPressed(int button);
    static bool isKeyPressed(int keyCode);
    static bool isKeyDown(int keyCode);
    static bool isKeyUp(int keyCode);
    static bool isShiftPressed();
    static bool isControlPressed();
    static bool isAltPressed();
    static bool setDragCandidate(Widget *source, const TString &mimeType, const TString &data,
                                 DragOperation operation = DragMove);
    static void finishDrag(bool dropped);
    static void cancelDragCandidate(Widget *source = nullptr);

    void repaint();

    virtual bool onMouseDown(int x, int y);
    virtual bool onMouseUp(int x, int y);
    virtual bool onMouseMove(int x, int y);
    virtual bool onMouseDoubleClick(int x, int y);
    virtual bool onMouseWheel(int delta, bool horizontal);
    virtual bool onDrop(const TString &mimeType, const TString &data, int x, int y);
    virtual bool onKeyPress(KeyEvent *event);
    virtual bool onKeyRelease(KeyEvent *event);
    virtual void onTextInput(const TString &text);

    Widget *subWidget(const TString &name) const;
    void setSubWidget(Widget *widget);
    void setParent(Object *parent, int32_t position = -1, bool force = false) override;
    const ObjectList &getChildren() const override;

public: // slots
    void lower();

    void raise();

public: // signals
    void contextMenuRequested(const Vector2 &position);

protected:
    virtual void drawSub();

    uint32_t hash() const;

    void resetContextMenuEvent();
    bool isContextMenuEventAccepted() const;

    virtual void boundChanged(const Vector2 &size);

    virtual void applyStyle();

    void onHierarchyUpdated();
    virtual void composeComponent();

    void dispatchKeyEvent(KeyEvent *event);
    void dispatchTextInput(const TString &text);
    bool dispatchMouseEvent(const Vector2 &pos, Event::Type type, int button);
    virtual bool dispatchContextMenuEvent(const Vector2 &pos);
    bool dispatchMouseWheelEvent(const Vector2 &pos, int delta, bool horizontal);
    virtual void onContextMenuRequested(const Vector2 &position);
    virtual void onDragFinished(bool dropped) { A_UNUSED(dropped); }

    TString styleValue(const TString &property, int state = 0);

    float styleLength(const TString &property, float value, bool &pixels, int state = 0);
    Vector2 styleBlock2Length(const TString &property, const Vector2 &value, bool &pixels, int state = 0);
    Vector4 styleBlock4Length(const TString &property, const Vector4 &value, bool &pixels, int state = 0);

    static void setFocusWidget(Widget *widget);

    void updateStyleProperty(const TString &name, const float *v, int32_t size);

protected:
    virtual void childAdded(Widget *child);
    virtual void iconChanged();

    static void iconUpdated(int state, void *ptr);

    bool isEnableCssUpdate() const;

protected:
    std::unordered_map<int32_t, std::unordered_map<TString, TString>> m_styleRules;

    std::list<Widget *> m_childWidgets;

    mutable Vector2 m_size;

private:
    static void beginInputFrame();

    void addStyleRule(const TString &property, const TString &value, int state = 0);
    void applyGeometryStyle();
    bool isDirty() const;
    void setDirty(bool dirty) const;
    void markDirty();
    void markSizeDirty();
    void setLayoutSize(const Vector2 &size);
    void cleanDirty() const;
    void cleanDirtySize();
    void makeSubWidget(bool enable);
    void clearCursorOverrides();

private:
    friend class Canvas;
    friend class StyleSheet;
    friend class Layout;

    StringList m_classes;
    TString m_style;

    mutable Matrix4 m_worldTransform;
    Vector3 m_position;
    float m_rotation;
    float m_scale;
    mutable float m_worldRotation;
    mutable float m_worldScale;

    Vector2 m_pivot;
    Vector2 m_minimumSize;
    Vector4 m_anchors;
    Vector4 m_margin;
    Vector4 m_border;
    Vector4 m_padding;

    Sprite *m_icon;
    Canvas *m_canvas;
    Layout *m_layout;
    Layout *m_attachedLayout;

    mutable uint32_t m_hash;
    mutable int m_flags;
    bool m_contextMenuEventAccepted;

    static Widget *m_focusWidget;
    static Widget *m_dragSource;
    static TString m_dragMimeType;
    static TString m_dragData;
    static DragOperation m_dragOperation;
    static Vector2 m_mousePosition;
    static Vector2 m_dragStartPosition;
    static bool m_dragCandidate;
    static bool m_dragActive;
};

#endif // WIDGET_H
