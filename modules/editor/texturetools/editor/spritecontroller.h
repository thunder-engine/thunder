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
#ifndef SPRITECONTROLLER_H
#define SPRITECONTROLLER_H

#include <object.h>

#include "spritecontrollerinterface.h"

class Widget;
class SpriteTool;
class CommandBuffer;
class AssetEditor;

class SpriteController : public Object, public SpriteControllerInterface {
    A_OBJECT(SpriteController, Object, Editor)
    A_METHODS(
        A_SIGNAL(SpriteController::selectionChanged),
        A_SIGNAL(SpriteController::updated)
    )
    A_NOENUMS()
    A_NOPROPERTIES()

public:
    SpriteController();
    ~SpriteController() override;

    void setView(Widget *view);
    void update(const Vector2 &position);
    void updateViewGeometry();
    void drawGizmos(CommandBuffer *buffer, float displayScale);

    void setEditor(AssetEditor *editor) { m_editor = editor; }
    AssetEditor *editor() const { return m_editor; }

    void setUndoStack(UndoStack *undoRedo) { m_undoRedo = undoRedo; }
    void setWorld(const Vector3 &world) { m_world = world; }
    float viewScale() const { return m_scale; }
    const Vector2 &viewOffset() const { return m_offset; }

    TextureImportSettings *settings() const override { return m_settings; }
    void setSettings(TextureImportSettings *settings) override;
    void setSize(uint32_t width, uint32_t height) override;
    uint32_t width() const override { return m_width; }
    uint32_t height() const override { return m_height; }
    bool isSelected(const TString &key) const override;
    void selectElement(const TString &key) override;
    TString selectedElement() const override;
    bool isDrag() const override { return m_drag; }
    void setDrag(bool drag) override;
    Vector3 world() const override { return m_world; }
    UndoStack *undoRedo() const override;
    Object::ObjectList selected() override;

    void selectionChanged();
    void updated() override;

private:
    Vector2 pointerPosition();

private:
    SpriteTool *m_spriteTool;
    Widget *m_view;
    AssetEditor *m_editor;
    TString m_key;
    TextureImportSettings *m_settings;
    uint32_t m_width;
    uint32_t m_height;
    Vector3 m_world;
    float m_scale;
    float m_zoom;
    Vector2 m_offset;
    Vector2 m_panPosition;
    int m_panButton;
    bool m_drag;
    bool m_panning;
    UndoStack *m_undoRedo;
};

#endif // SPRITECONTROLLER_H
