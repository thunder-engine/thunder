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
#ifndef SCENECOMPOSERHIERARCHYDELEGATE_H
#define SCENECOMPOSERHIERARCHYDELEGATE_H

#include <components/itemviewdelegate.h>

class Actor;
class Sprite;

class SceneComposerHierarchyDelegate : public ItemViewDelegate {
    A_OBJECT(SceneComposerHierarchyDelegate, ItemViewDelegate, Editor)

    A_METHODS(
        A_SLOT(SceneComposerHierarchyDelegate::onDelegateAreaClicked)
    )
    A_NOENUMS()
    A_NOPROPERTIES()

public:
    SceneComposerHierarchyDelegate();

    void setView(AbstractItemView *view) override;

protected:
    void appendIcons(const Item &item, std::vector<Icon> &icons) const override;
    TString hitTest(const Item &item, const Vector2 &position) const override;

private:
    void onDelegateAreaClicked(const ModelIndex &index, const TString &area);
    Actor *actorForIndex(const ModelIndex &index) const;

private:
    AbstractItemView *m_connectedView;
    Sprite *m_selectableSprite;
    Sprite *m_unselectableSprite;
    Sprite *m_visibleSprite;
    Sprite *m_hiddenSprite;
};

#endif // SCENECOMPOSERHIERARCHYDELEGATE_H
