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
#ifndef ITEMVIEWDELEGATE_H
#define ITEMVIEWDELEGATE_H

#include <object.h>
#include <font.h>
#include <modelindex.h>
#include <widget.h>

#include <unordered_map>
#include <vector>

class AbstractItemView;
class Canvas;
class MaterialInstance;
class Mesh;
class Sprite;
class Texture;

class UIKIT_EXPORT ItemViewDelegate : public Widget {
    A_OBJECT(ItemViewDelegate, Widget, Delegates)

    A_NOMETHODS()
    A_NOENUMS()
    A_NOPROPERTIES()

public:
    enum DropIndicator {
        NoDropIndicator,
        DropBefore,
        DropAfter,
        DropOn
    };

    struct Item {
        ModelIndex index;
        Vector2 position;
        Vector2 size;
        int depth = 0;
        int indentation = 0;
        bool hasChildren = false;
        bool expanded = false;
        bool selected = false;
        bool hovered = false;
        DropIndicator dropIndicator = NoDropIndicator;
        bool iconMode = false;
        Vector4 textColor = Vector4(1.0f);
    };

    struct Icon {
        Sprite *sprite = nullptr;
        Vector2 position;
        Vector2 size;

        Icon() = default;
        Icon(Sprite *value, const Vector2 &pos, const Vector2 &extent) :
                sprite(value),
                position(pos),
                size(extent) {
        }
    };

    ItemViewDelegate();
    ~ItemViewDelegate() override;

    virtual void setView(AbstractItemView *view);
    void setItems(const std::vector<Item> &items);
    virtual void updateItem(Item &item) const;
    bool beginEditing(AbstractItemView *view, const ModelIndex &index);

    Font *font() const;
    int fontSize() const;

    virtual TString hitTest(const Item &item, const Vector2 &position) const;
    virtual void draw(Canvas *canvas, const Matrix4 &transform);

protected:
    void draw() override;
    virtual void appendIcons(const Item &item, std::vector<Icon> &icons) const;

private:
    Mesh *iconMesh(Texture *texture);
    MaterialInstance *iconMaterial(Texture *texture);
    void appendQuad(Mesh *mesh, const Vector2 &position, const Vector2 &size, const Vector4 &color);
    TString elideText(const TString &text, float width) const;

protected:
    AbstractItemView *m_view;
    std::vector<Item> m_items;
    Font *m_font;
    int m_fontSize;

private:
    Mesh *m_backgroundMesh;
    Mesh *m_textMesh;
    MaterialInstance *m_backgroundMaterial;
    MaterialInstance *m_textMaterial;
    std::unordered_map<Texture *, Mesh *> m_iconMeshes;
    std::unordered_map<Texture *, MaterialInstance *> m_iconMaterials;
};

#endif // ITEMVIEWDELEGATE_H
