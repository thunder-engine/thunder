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
#include "spriteedit.h"

#include <algorithm>

#include <components/canvas.h>
#include <components/image.h>
#include <engine.h>
#include <log.h>
#include <material.h>
#include <resource.h>
#include <sprite.h>
#include <systems/resourcesystem.h>
#include <texture.h>

#include <editor/editorgadget.h>

#include "actions/updatesprite.h"
#include "spritecontroller.h"
#include "textureconverter.h"

namespace {
const char *gCheckerboardMaterial(".editor/checkerboard.shader");
}

class SpritePreview : public Widget {
public:
    SpritePreview() :
            m_controller(nullptr),
            m_image(new Image),
            m_checkerboard(nullptr),
            m_textureWidth(0),
            m_textureHeight(0) {
        m_image->setParent(this);

        Material *material = Engine::loadResource<Material>(gCheckerboardMaterial);
        if(material) {
            m_checkerboard = material->createInstance();
        }
        if(!m_checkerboard) {
            aError() << "Unable to load the sprite preview checkerboard material.";
        }
    }

    ~SpritePreview() override {
        if(m_controller) {
            m_controller->setView(nullptr);
        }
        delete m_checkerboard;
    }

    void setController(SpriteController *controller) {
        if(m_controller && m_controller != controller) {
            m_controller->setView(nullptr);
        }
        m_controller = controller;
        if(m_controller) {
            m_controller->setView(this);
        }
        updateImageGeometry();
    }

    void setTexture(Texture *texture) {
        m_image->setTexture(texture);
        m_textureWidth = texture ? texture->width() : 0;
        m_textureHeight = texture ? texture->height() : 0;
        if(m_controller) {
            m_controller->setSize(m_textureWidth, m_textureHeight);
        }
        updateImageGeometry();
    }

    void draw() override {
        Canvas *uiCanvas = canvas();
        if(uiCanvas) {
            uiCanvas->setClipRegion(clipRegion());
        }
        if(uiCanvas && m_checkerboard && m_image &&
           m_textureWidth > 0 && m_textureHeight > 0) {
            Vector2 tileScale(m_textureWidth / 20.0f, m_textureHeight / 20.0f);
            m_checkerboard->setVector2("scale", &tileScale);
            uiCanvas->drawRect(m_checkerboard, m_image);
        }
        Widget::draw();
        if(uiCanvas) {
            uiCanvas->disableClip();
        }
    }

    void update(const Vector2 &position) override {
        Widget::update(position);
        if(m_controller) {
            m_controller->update(position);
        }
        updateImageGeometry();
    }

protected:
    void boundChanged(const Vector2 &) override {
        if(m_controller) {
            m_controller->updateViewGeometry();
        }
        updateImageGeometry();
    }

private:
    void updateImageGeometry() {
        if(!m_image) {
            return;
        }
        const float scale = m_controller ? m_controller->viewScale() : 0.0f;
        const Vector2 offset = m_controller ? m_controller->viewOffset() : Vector2(0.0f);
        const Vector2 imageSize(m_textureWidth * scale, m_textureHeight * scale);
        if(m_image->size() != imageSize) {
            m_image->setSize(imageSize);
        }
        const Vector3 imagePosition(offset, 0.0f);
        if(m_image->position() != imagePosition) {
            m_image->setPosition(imagePosition);
        }
    }

private:
    SpriteController *m_controller;
    Image *m_image;
    MaterialInstance *m_checkerboard;
    uint32_t m_textureWidth;
    uint32_t m_textureHeight;
};

SpriteEdit::SpriteEdit() :
        m_resource(nullptr),
        m_converter(new TextureConverter),
        m_controller(new SpriteController),
        m_preview(new SpritePreview) {

    setName("Sprite Edit");

    m_controller->setUndoStack(m_undoRedo);
    static_cast<SpritePreview *>(m_preview)->setController(m_controller);

    m_preview->setName("SpritePreview");
    m_preview->setParent(this);
    m_preview->setAnchors(Vector2(0.0f), Vector2(1.0f));
    m_preview->setHorizontalPolicy(Widget::Expanding);
    m_preview->setVerticalPolicy(Widget::Expanding);

    connect(m_controller, _SIGNAL(selectionChanged()), this, _SIGNAL(selectionChanged()));
    connect(m_controller, _SIGNAL(updated()), this, _SIGNAL(updated()));
}

SpriteEdit::~SpriteEdit() {
    if(m_resource) {
        m_resource->unsubscribe(this);
    }
    static_cast<SpritePreview *>(m_preview)->setController(nullptr);
    delete m_controller;
    delete m_converter;
    m_resource = nullptr;
}

StringList SpriteEdit::suffixes() const {
    return static_cast<AssetConverter *>(m_converter)->suffixes();
}

TString SpriteEdit::assetType() const {
    return "Sprite";
}

Object::ObjectList SpriteEdit::selected() const {
    return m_controller->selected();
}

bool SpriteEdit::isModified() const {
    return !m_settings.empty() && m_settings.front()->isModified();
}

void SpriteEdit::onObjectsChanged(const TString &property, const Variant &value) {
    EditorGadget *gadget = dynamic_cast<EditorGadget *>(sender());
    if(!gadget || !m_undoRedo) {
        return;
    }

    TString propertyName;
    Object::ObjectList objects = EditorGadget::objectsForProperty(gadget->selected(),
                                                                   property, propertyName);
    if(objects.size() != 1) {
        return;
    }

    if(propertyName != "mode") {
        return;
    }

    Sprite *sprite = dynamic_cast<Sprite *>(objects.front());
    if(!sprite) {
        return;
    }

    const Variant previousValue = sprite->property(propertyName.data());
    if(previousValue == value) {
        return;
    }

    VariantMap previous = ResourceSystem::saveResourceProperties(sprite);
    sprite->setProperty(propertyName.data(), value);
    if(sprite->property(propertyName.data()) == previousValue) {
        return;
    }
    VariantMap updated = ResourceSystem::saveResourceProperties(sprite);
    ResourceSystem::loadResourceProperties(sprite, previous);
    m_undoRedo->push(new UpdateSprite(updated, m_controller));
}

void SpriteEdit::loadAsset(AssetConverterSettings *settings) {
    if(std::find(m_settings.begin(), m_settings.end(), settings) != m_settings.end()) {
        return;
    }

    if(!m_settings.empty()) {
        disconnect(m_settings.front(), _SIGNAL(updated()), this, _SLOT(onUpdateTemplate()));
    }

    AssetEditor::loadAsset(settings);

    if(m_resource) {
        m_resource->unsubscribe(this);
        m_resource = nullptr;
    }

    TextureImportSettings *textureSettings = dynamic_cast<TextureImportSettings *>(settings);
    if(!textureSettings) {
        return;
    }

    m_resource = Engine::loadResource(settings->destination());
    if(!m_resource) {
        return;
    }

    m_resource->subscribe(&SpriteEdit::resourceUpdated, this);
    connect(settings, _SIGNAL(updated()), this, _SLOT(onUpdateTemplate()));
    m_controller->setSettings(textureSettings);

    if(m_resource->state() > Resource::Loading) {
        updatePreview();
    }
}

void SpriteEdit::saveAsset(const TString &) {
    if(!m_settings.empty()) {
        m_settings.front()->saveSettings();
    }
}

void SpriteEdit::onUpdateTemplate() {
    if(!m_settings.empty()) {
        TextureImportSettings *settings = dynamic_cast<TextureImportSettings *>(m_settings.front());
        if(settings) {
            Texture *texture = m_converter->convertTexture(settings);
            if(settings->assetType() == TextureImportSettings::SpriteSheet && texture) {
                m_converter->convertSprite(texture, settings);
            }
        }
    }
}

void SpriteEdit::updatePreview() {
    Texture *texture = nullptr;
    if(Sprite *sprite = dynamic_cast<Sprite *>(m_resource)) {
        texture = sprite->texture();
    } else {
        texture = dynamic_cast<Texture *>(m_resource);
    }

    static_cast<SpritePreview *>(m_preview)->setTexture(texture);
}

void SpriteEdit::resourceUpdated(int state, void *ptr) {
    SpriteEdit *editor = static_cast<SpriteEdit *>(ptr);

    switch(state) {
    case Resource::ToBeUpdated:
    case Resource::Ready:
        if(!editor->m_settings.empty()) {
            editor->m_controller->setSettings(
                    dynamic_cast<TextureImportSettings *>(editor->m_settings.front()));
        }
        editor->updatePreview();
        break;
    case Resource::ToBeDeleted:
        static_cast<SpritePreview *>(editor->m_preview)->setTexture(nullptr);
        editor->m_resource = nullptr;
        editor->m_controller->setSettings(nullptr);
        break;
    default:
        break;
    }
}
