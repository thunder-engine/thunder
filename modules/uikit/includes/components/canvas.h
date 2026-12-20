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
#ifndef CANVAS_H
#define CANVAS_H

#include <uikit.h>

#include <widget.h>
#include <uidocument.h>
#include <stylesheet.h>
#include <input.h>

#include <vector>

class CommandBuffer;
class Widget;
class RenderTarget;
class Texture;
class Mesh;
class MaterialInstance;
class Menu;
class Action;
class TopMost;

class UIKIT_EXPORT Canvas : public Widget {
    A_OBJECT(Canvas, Widget, General)

    A_PROPERTIES(
        A_PROPERTYEX(UiDocument *, document, Canvas::document, Canvas::setDocument, "editor=Asset"),
        A_PROPERTYEX(StyleSheet *, styleSheet, Canvas::styleSheet, Canvas::setStyleSheet, "editor=Asset"),
        A_PROPERTY(float, contentScale, Canvas::contentScale, Canvas::setContentScale)
    )
    A_METHODS(
        A_METHOD(void, Canvas::fromBuffer),
        A_SIGNAL(Canvas::documentLoaded)
    )
    A_NOENUMS()

public:
    Canvas();
    ~Canvas();

    void markDirty();

    void update(const Vector2 &position) override;
    bool dispatchNativeDragEvent(const Vector2 &position, NativeDragEvent event);
    void setCursorShape(Input::CursorShape shape);
    void setCursorOverride(Widget *owner, Input::CursorShape shape);
    void restoreCursorOverride(Widget *owner);
    bool isPopupInputCaptured() const;
    void showTopMost(TopMost *widget);
    void hideTopMost(TopMost *widget);
    bool isDrawingTopMost() const;
    bool registerShortcut(Widget *owner, Object *receiver, const TString &shortcut,
                          const char *slot, const VariantList &arguments = VariantList());
    void unregisterShortcuts(Widget *owner);

    void draw() override;
    virtual void draw(CommandBuffer *buffer);

    void drawRect(MaterialInstance *material, Widget *transform);

    void drawMesh(Mesh *mesh, MaterialInstance *material);

    using Widget::setSize;
    virtual void setSize(int width, int height);

    void setClipRegion(const Vector4 &region);
    void disableClip();
    // Scales the rendered content from the canvas origin without changing widget layout geometry.
    float contentScale() const;
    void setContentScale(float scale);
    Vector2 mapToContent(const Vector2 &position) const;
    Vector2 mapFromContent(const Vector2 &position) const;
    Matrix4 snapTextTransform(const Matrix4 &transform) const;

    virtual Texture *texture() const;

    Canvas *canvas() override;

    void skipRenderResult(bool skip);

    UiDocument *document() const;
    void setDocument(UiDocument *document);

    StyleSheet *styleSheet() const;
    void setStyleSheet(StyleSheet *style);

    TString documentStyle() const;
    void fromBuffer(const TString &buffer);
    void documentLoaded();

    void resolveStyleSheet(Widget *widget);

protected:
    virtual void drawOverlay(CommandBuffer *buffer);
    RenderTarget *renderTarget() const;

private:
    struct ShortcutEntry {
        Menu *menu;
        Widget *owner;
        Action *action;
        int keyCode;
        int modifiers;
        Object *receiver;
        int method;
        VariantList arguments;
    };

    struct CursorOverride {
        Widget *owner;
        Input::CursorShape shape;
    };

    void requestResize(int width, int height);
    void resizeTexture(int width, int height);

    Canvas *rootCanvas();
    std::vector<TopMost *> orderedTopMostWidgets() const;
    void cleanHierarchy(Widget *widget);
    Canvas *shortcutManager();
    void registerShortcut(Menu *menu, Action *action);
    void unregisterShortcuts(Menu *menu);
    void refreshShortcuts();
    bool triggerShortcut(int keyCode);

    static void materialUpdated(int state, void *ptr);

private:
    friend class Menu;
    friend class TopMost;

    std::vector<TopMost *> m_topMostWidgets;
    Widget *m_topMostPressedWidget = nullptr;
    bool m_topMostClickCaptured = false;

    Vector2 m_lastPosition;

    TString m_documentStyle;

    RenderTarget *m_target;

    Texture *m_texture;

    CommandBuffer *m_buffer;

    MaterialInstance *m_finalMaterial;

    UiDocument *m_document;

    StyleSheet *m_styleSheet;

    bool m_dirty;

    bool m_skipRenderResult;

    float m_contentScale;

    bool m_resizePending = false;
    int m_pendingResizeWidth = 0;
    int m_pendingResizeHeight = 0;
    float m_pendingResizeTime = 0.0f;

    bool m_lastPositionValid;
    bool m_drawingTopMost = false;
    std::vector<ShortcutEntry> m_shortcuts;
    Input::CursorShape m_cursorShape = Input::CURSOR_ARROW;
    std::vector<CursorOverride> m_cursorOverrides;

};

#endif // CANVAS_H
