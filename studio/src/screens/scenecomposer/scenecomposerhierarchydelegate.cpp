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
#include "scenecomposerhierarchydelegate.h"

#include <actor.h>
#include <resources/sprite.h>
#include <scene.h>
#include <world.h>
#include <abstractitemview.h>

SceneComposerHierarchyDelegate::SceneComposerHierarchyDelegate() :
        m_connectedView(nullptr),
        m_selectableSprite(Engine::loadResource<Sprite>(".editor/hierarchy.png/Selection")),
        m_unselectableSprite(Engine::loadResource<Sprite>(".editor/hierarchy.png/DisableSelection")),
        m_visibleSprite(Engine::loadResource<Sprite>(".editor/hierarchy.png/EyeOpen")),
        m_hiddenSprite(Engine::loadResource<Sprite>(".editor/hierarchy.png/EyeClose")) {
}

void SceneComposerHierarchyDelegate::setView(AbstractItemView *view) {
    if(m_connectedView != view) {
        if(m_connectedView) {
            disconnect(m_connectedView, _SIGNAL(delegateAreaClicked(ModelIndex,TString)),
                       this, _SLOT(onDelegateAreaClicked(ModelIndex,TString)));
        }
        m_connectedView = view;
        if(m_connectedView) {
            connect(m_connectedView, _SIGNAL(delegateAreaClicked(ModelIndex,TString)),
                    this, _SLOT(onDelegateAreaClicked(ModelIndex,TString)));
        }
    }
    ItemViewDelegate::setView(view);
}

void SceneComposerHierarchyDelegate::appendIcons(const Item &item, std::vector<Icon> &icons) const {
    ItemViewDelegate::appendIcons(item, icons);
    Actor *actor = actorForIndex(item.index);
    if(actor) {
        const float left = item.position.x + (item.depth + 1) * item.indentation + 2.0f;
        const float top = item.position.y + (item.size.y - 16.0f) * 0.5f;
        Sprite *selection = (actor->flags() & Actor::Selectable) ? m_selectableSprite : m_unselectableSprite;
        Sprite *visibility = actor->isEnabled() ? m_visibleSprite : m_hiddenSprite;
        icons.push_back({selection, Vector2(left, top), Vector2(16.0f)});
        icons.push_back({visibility, Vector2(left + 18.0f, top), Vector2(16.0f)});
    }
}

TString SceneComposerHierarchyDelegate::hitTest(const Item &item, const Vector2 &position) const {
    Actor *actor = actorForIndex(item.index);
    if(actor) {
        const float left = (item.depth + 1) * item.indentation + 2.0f;
        if(position.x >= left && position.x < left + 16.0f) {
            return "Selectable";
        }
        if(position.x >= left + 18.0f && position.x < left + 34.0f) {
            return "Visible";
        }
    }
    return ItemViewDelegate::hitTest(item, position);
}

Actor *SceneComposerHierarchyDelegate::actorForIndex(const ModelIndex &index) const {
    return index.isValid() ? dynamic_cast<Actor *>(Engine::findObject(index.internalId())) : nullptr;
}

void SceneComposerHierarchyDelegate::onDelegateAreaClicked(const ModelIndex &index, const TString &area) {
    Actor *actor = actorForIndex(index);
    if(!actor) {
        return;
    }
    if(area == "Visible") {
        actor->setEnabled(!actor->isEnabled());
        Scene *scene = actor->scene();
        if(scene && scene->world()) {
            scene->world()->graphUpdated();
        }
    } else if(area == "Selectable") {
        int flags = actor->flags();
        if(flags & Actor::Selectable) {
            flags &= ~Actor::Selectable;
        } else {
            flags |= Actor::Selectable;
        }
        actor->setFlags(flags);
    }
    if(m_connectedView) {
        m_connectedView->refresh();
    }
}
