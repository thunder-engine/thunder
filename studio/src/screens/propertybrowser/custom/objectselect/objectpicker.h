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
#ifndef OBJECTPICKER_H
#define OBJECTPICKER_H

#include <components/dialog.h>
#include <modelindex.h>

class ContentTree;
class ContentTreeProxyModel;
class Label;
class LineEdit;
class ListView;
class ObjectHierarchyModel;
class ReferenceObjectFilterProxyModel;
class Scene;
class TreeView;

class ObjectPicker : public Dialog {
    A_OBJECT(ObjectPicker, Dialog, Studio)
    A_METHODS(
        A_SLOT(ObjectPicker::onSearchChanged),
        A_SLOT(ObjectPicker::onIndexActivated),
        A_SLOT(ObjectPicker::onSelectClicked),
        A_SLOT(ObjectPicker::onClearClicked),
        A_SLOT(ObjectPicker::onCancelClicked),
        A_SIGNAL(ObjectPicker::objectSelected),
        A_SIGNAL(ObjectPicker::clearRequested)
    )
    A_NOENUMS()
    A_NOPROPERTIES()
public:
    ObjectPicker();
    ~ObjectPicker() override;

    static ObjectPicker *instance();

    bool open(Widget *anchor, bool resource, const TString &type, Scene *scene);

    void objectSelected(Object *object);
    void clearRequested();

    void update(const Vector2 &pos) override;

private:
    void updateFilter();
    void onSearchChanged();
    void onIndexActivated(const ModelIndex &index);
    void onSelectClicked();
    void onClearClicked();
    void onCancelClicked();

    Label *m_title = nullptr;
    LineEdit *m_search = nullptr;
    TreeView *m_tree = nullptr;
    ListView *m_assetList = nullptr;
    ContentTree *m_assetModel = nullptr;
    ContentTreeProxyModel *m_assetProxy = nullptr;
    ObjectHierarchyModel *m_sceneModel = nullptr;
    ReferenceObjectFilterProxyModel *m_sceneFilter = nullptr;
    TString m_appliedSearch;
    bool m_resource = false;
    bool m_ready = false;
};

#endif // OBJECTPICKER_H
