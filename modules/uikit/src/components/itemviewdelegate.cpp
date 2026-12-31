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
#include "components/itemviewdelegate.h"

#include "canvas.h"
#include "components/abstractitemview.h"

#include <engine.h>
#include <pipelinecontext.h>
#include <amath.h>
#include <resources/material.h>
#include <resources/mesh.h>
#include <resources/sprite.h>
#include <resources/texture.h>

#include <algorithm>
#include <cstdint>
#include <string>

/*!
    \class ItemViewDelegate
    \brief The ItemViewDelegate class provides a delegate for rendering items in an item view.
    \since Thunder 1.0
    \inmodule Gui

    ItemViewDelegate is responsible for rendering items in an AbstractItemView.
    It handles drawing items, icons, text, and drop indicators.

    \sa AbstractItemView, ListView, TreeView
 */
namespace {
    const float kIconModeTextHeight = 16.0f;
    const float kIconModeTextOffset = 5.0f;
    const TString kColorUniform("mainColor");
    const TString kTextureUniform("mainTexture");
    const TString kSdfUniform("useSdf");
    const TString kFontResource(".engine/Roboto.ttf");
    const TString kFontShader(".engine/DefaultFont.shader");
    const TString kUiShader(".engine/DefaultUI.shader");
}
/*!
    Constructs a new item view delegate.
 */
ItemViewDelegate::ItemViewDelegate() :
        m_view(nullptr),
        m_font(Engine::loadResource<Font>(kFontResource)),
        m_fontSize(12),
        m_backgroundMesh(Engine::objectCreate<Mesh>()),
        m_textMesh(Engine::objectCreate<Mesh>()),
        m_backgroundMaterial(nullptr),
        m_textMaterial(nullptr) {
    m_backgroundMesh->makeDynamic();
    m_textMesh->makeDynamic();

    Material *uiMaterial = Engine::loadResource<Material>(kUiShader);
    if(uiMaterial) {
        m_backgroundMaterial = uiMaterial->createInstance();
        Vector4 color(1.0f);
        m_backgroundMaterial->setVector4(kColorUniform, &color);
        m_backgroundMaterial->setTexture(kTextureUniform, PipelineContext::whiteTexture());
    }

    Material *fontMaterial = Engine::loadResource<Material>(kFontShader);
    if(fontMaterial) {
        m_textMaterial = fontMaterial->createInstance();
        int sdf = 0;
        m_textMaterial->setInteger(kSdfUniform, &sdf);
    }
}
/*!
    Destroys the item view delegate.
 */
ItemViewDelegate::~ItemViewDelegate() {
    delete m_backgroundMesh;
    delete m_textMesh;

    for(auto &entry : m_iconMeshes) {
        delete entry.second;
    }
    for(auto &entry : m_iconMaterials) {
        delete entry.second;
    }
    delete m_backgroundMaterial;
    delete m_textMaterial;
}
/*!
    Sets the \a view for the delegate.
 */
void ItemViewDelegate::setView(AbstractItemView *view) {
    m_view = view;
}
/*!
    Sets the \a items to be rendered by the delegate.
 */
void ItemViewDelegate::setItems(const std::vector<Item> &items) {
    m_items = items;
}
/*!
    Updates the given \a item.
 */
void ItemViewDelegate::updateItem(Item &item) const {
    A_UNUSED(item);
}
/*!
    Begins editing the item at the given \a index in the specified \a view.
    Returns true if editing was started; otherwise returns false.
 */
bool ItemViewDelegate::beginEditing(AbstractItemView *view, const ModelIndex &index) {
    auto it = std::find_if(m_items.begin(), m_items.end(), [&index](const Item &item) {
        return item.index == index;
    });
    if(it == m_items.end() || !view) {
        return false;
    }

    Vector3 delegatePosition = this->position();
    Vector2 position(it->position.x + delegatePosition.x,
                     it->position.y + delegatePosition.y);
    Vector2 size(it->size);
    if(it->iconMode) {
        position.y += kIconModeTextOffset;
        size.y = kIconModeTextHeight;
    }
    return view->beginEditing(index, position, size);
}
/*!
    Returns the font used by the delegate.
 */
Font *ItemViewDelegate::font() const {
    return m_font;
}
/*!
    Returns the font size used by the delegate.
 */
int ItemViewDelegate::fontSize() const {
    return m_fontSize;
}
/*!
    Returns the hit test result for the given \a item at the specified \a position.
 */
TString ItemViewDelegate::hitTest(const Item &item, const Vector2 &position) const {
    if(item.hasChildren) {
        const float left = item.position.x + item.depth * item.indentation;
        if(position.x >= left && position.x < left + item.indentation) {
            return "Expand";
        }
    }
    return TString();
}
/*!
    Appends icons for the given \a item to the \a icons list.
 */
void ItemViewDelegate::appendIcons(const Item &item, std::vector<Icon> &icons) const {
    if(item.index.isValid() && item.index.model()) {
        Variant decoration = item.index.model()->data(item.index, AbstractItemModel::DecorationRole);
        Sprite *sprite = decoration.isValid() ? decoration.value<Sprite *>() : nullptr;
        if(sprite) {
            if(item.iconMode) {
                const float extent = std::max(1.0f, std::min(item.size.x - 8.0f, item.size.y - 28.0f));
                const float y = item.position.y + (item.size.y - extent - 16.0f) * 0.5f + 16.0f;
                icons.push_back({sprite, Vector2(item.position.x + (item.size.x - extent) * 0.5f, y), Vector2(extent)});
            } else {
                const float extent = std::min(16.0f, item.size.y);
                const float x = item.position.x + (item.depth + 1) * item.indentation;
                icons.push_back({sprite, Vector2(x, item.position.y + (item.size.y - extent) * 0.5f), Vector2(extent)});
            }
        }
    }
}

Mesh *ItemViewDelegate::iconMesh(Texture *texture) {
    Mesh *&mesh = m_iconMeshes[texture];
    if(!mesh) {
        mesh = Engine::objectCreate<Mesh>();
        mesh->makeDynamic();
    }
    return mesh;
}

MaterialInstance *ItemViewDelegate::iconMaterial(Texture *texture) {
    MaterialInstance *&material = m_iconMaterials[texture];
    if(!material) {
        Material *uiMaterial = Engine::loadResource<Material>(kUiShader);
        if(uiMaterial) {
            material = uiMaterial->createInstance();
            Vector4 color(1.0f);
            material->setVector4(kColorUniform, &color);
            material->setTexture(kTextureUniform, texture);
        }
    }
    return material;
}

void ItemViewDelegate::appendQuad(Mesh *mesh, const Vector2 &position, const Vector2 &size, const Vector4 &color) {
    const uint32_t first = static_cast<uint32_t>(mesh->vertices().size());
    const float left = position.x;
    const float bottom = position.y;
    const float right = left + size.x;
    const float top = bottom + size.y;

    mesh->vertices().insert(mesh->vertices().end(), {
        Vector3(left, bottom, 0.0f), Vector3(right, bottom, 0.0f),
        Vector3(right, top, 0.0f), Vector3(left, top, 0.0f)
    });
    mesh->uv0().insert(mesh->uv0().end(), 4, Vector2(0.5f));
    mesh->colors().insert(mesh->colors().end(), 4, color);
    mesh->indices().insert(mesh->indices().end(), {
        first, first + 1, first + 2, first, first + 2, first + 3
    });
}
/*!
    Draws the delegate.
 */
void ItemViewDelegate::draw() {
    draw(canvas(), worldTransform());
    Widget::draw();
}
/*!
    Draws the delegate with the given \a canvas and \a transform.
 */
void ItemViewDelegate::draw(Canvas *canvas, const Matrix4 &transform) {
    if(!canvas || !m_backgroundMaterial || !m_textMaterial || !m_font) {
        return;
    }

    m_backgroundMesh->clear();
    m_textMesh->clear();
    for(auto &entry : m_iconMeshes) {
        entry.second->clear();
    }

    std::vector<Icon> icons;
    for(const Item &item : m_items) {
        if(!item.index.isValid() || !item.index.model()) {
            continue;
        }

        if(item.dropIndicator == NoDropIndicator && item.selected) {
            appendQuad(m_backgroundMesh, item.position, item.size, Vector4(0.01f, 0.6f, 0.9f, 0.8f));
        } else if(item.dropIndicator == NoDropIndicator && item.hovered) {
            appendQuad(m_backgroundMesh, item.position, item.size, Vector4(0.0f, 0.0f, 0.0f, 0.25f));
        }

        if(item.hasChildren) {
            const float x = item.position.x + item.depth * item.indentation + 3.0f;
            const float centerY = item.position.y + item.size.y * 0.5f;
            const uint32_t first = static_cast<uint32_t>(m_backgroundMesh->vertices().size());
            if(item.expanded) {
                m_backgroundMesh->vertices().insert(m_backgroundMesh->vertices().end(), {
                    Vector3(x, centerY + 2.0f, 0.0f),
                    Vector3(x + 8.0f, centerY + 2.0f, 0.0f),
                    Vector3(x + 4.0f, centerY - 3.0f, 0.0f)
                });
            } else {
                m_backgroundMesh->vertices().insert(m_backgroundMesh->vertices().end(), {
                    Vector3(x + 2.0f, centerY + 4.0f, 0.0f),
                    Vector3(x + 2.0f, centerY - 4.0f, 0.0f),
                    Vector3(x + 7.0f, centerY, 0.0f)
                });
            }
            m_backgroundMesh->uv0().insert(m_backgroundMesh->uv0().end(), 3, Vector2(0.5f));
            m_backgroundMesh->colors().insert(m_backgroundMesh->colors().end(), 3, Vector4(0.8f, 0.8f, 0.8f, 1.0f));
            m_backgroundMesh->indices().insert(m_backgroundMesh->indices().end(), {first, first + 1, first + 2});
        }

        if(item.dropIndicator != NoDropIndicator) {
            const float height = (item.dropIndicator == DropBefore || item.dropIndicator == DropAfter) ?
                                 2.0f : item.size.y;
            const float y = item.position.y +
                            ((item.dropIndicator == DropBefore) ? item.size.y - height * 0.5f :
                             (item.dropIndicator == DropAfter) ? -height * 0.5f : 0.0f);
            appendQuad(m_backgroundMesh, Vector2(item.position.x, y), Vector2(item.size.x, height),
                       Vector4(0.02f, 0.52f, 0.95f, 0.75f));
        }

        const size_t firstIcon = icons.size();
        appendIcons(item, icons);

        TString text = item.index.model()->data(item.index, AbstractItemModel::DisplayRole).toString();
        if(item.iconMode) {
            text = elideText(text, item.size.x);
        }
        if(!text.isEmpty()) {
            const size_t firstTextVertex = m_textMesh->vertices().size();
            Font::Settings settings;
            settings.size = item.iconMode ? 12 : m_fontSize;
            settings.alignment = item.iconMode ? (Alignment::Center | Alignment::Bottom) :
                                                 (Alignment::Left | Alignment::Middle);
            settings.flags = Font::Additive;
            settings.color = item.textColor;
            settings.boundaries = item.iconMode ? Vector2(item.size.x, kIconModeTextHeight) :
                                                  Vector2(std::max(item.size.x, 1.0f), item.size.y);

            if(item.iconMode) {
                settings.offset = Vector2(0.0f, -kIconModeTextOffset);
            } else {
                float textX = item.depth * item.indentation;
                textX += item.indentation;
                for(size_t i = firstIcon; i < icons.size(); ++i) {
                    textX = std::max(textX, icons[i].position.x - item.position.x + icons[i].size.x + 5.0f);
                }
                settings.offset = Vector2(textX, 0.0f);
            }

            m_font->composeMesh(m_textMesh, text, settings);
            Vector3 itemOffset(item.position, 0.0f);
            auto &textVertices = m_textMesh->vertices();
            for(size_t i = firstTextVertex; i < textVertices.size(); ++i) {
                textVertices[i] += itemOffset;
            }
        }
    }

    for(const Icon &icon : icons) {
        if(!icon.sprite || !icon.sprite->texture()) {
            continue;
        }
        Mesh *source = icon.sprite->mesh();
        if(!source || source->vertices().empty()) {
            continue;
        }

        Vector2 extent(source->bound().extent);
        if(extent.x <= 0.0f || extent.y <= 0.0f) {
            continue;
        }
        const float scaleX = icon.size.x / (extent.x * 2.0f);
        const float scaleY = icon.size.y / (extent.y * 2.0f);
        const Vector3 first = source->vertices().front();
        Matrix4 iconTransform;
        iconTransform[0] = scaleX;
        iconTransform[5] = scaleY;
        iconTransform[12] = icon.position.x - first.x * scaleX;
        iconTransform[13] = icon.position.y - first.y * scaleY;
        iconMesh(icon.sprite->texture())->batchMesh(*source, &iconTransform);
    }

    uint32_t hash = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(this));
    Mathf::hashCombine(hash, transform[12]);
    Mathf::hashCombine(hash, transform[13]);
    if(!m_backgroundMesh->isEmpty()) {
        m_backgroundMesh->recalcBounds();
        m_backgroundMaterial->setTransform(transform, 0, hash);
        canvas->drawMesh(m_backgroundMesh, m_backgroundMaterial);
    }

    for(auto &entry : m_iconMeshes) {
        if(!entry.second->isEmpty()) {
            MaterialInstance *material = iconMaterial(entry.first);
            if(material) {
                material->setTransform(transform, 0, hash);
                canvas->drawMesh(entry.second, material);
            }
        }
    }

    if(!m_textMesh->isEmpty()) {
        m_textMesh->recalcBounds();
        m_textMaterial->setTexture(kTextureUniform, m_font->page());
        Matrix4 textTransform(canvas->snapTextTransform(transform));
        m_textMaterial->setTransform(textTransform, 0, hash);
        canvas->drawMesh(m_textMesh, m_textMaterial);
    }
}

TString ItemViewDelegate::elideText(const TString &text, float width) const {
    const int size = 12;
    const int flags = Font::Additive;
    if(m_font->textWidth(text, size, flags) <= width) {
        return text;
    }

    const std::u32string ellipsis(1, U'\u2026');
    const TString suffix = TString::fromUtf32(ellipsis);
    if(m_font->textWidth(suffix, size, flags) > width) {
        return TString();
    }

    std::u32string characters = text.toUtf32();
    while(!characters.empty()) {
        characters.pop_back();
        std::u32string elided(characters);
        elided += ellipsis;
        TString result = TString::fromUtf32(elided);
        if(m_font->textWidth(result, size, flags) <= width) {
            return result;
        }
    }
    return suffix;
}
