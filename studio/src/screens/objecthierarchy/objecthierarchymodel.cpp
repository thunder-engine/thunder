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
#include "objecthierarchymodel.h"

#include <object.h>
#include <objectsystem.h>
#include <component.h>
#include <invalid.h>
#include <components/scene.h>

ObjectHierarchyModel::ObjectHierarchyModel() :
        m_root(nullptr) {
}

Object *ObjectHierarchyModel::root() const {
    return m_root;
}

void ObjectHierarchyModel::setRoot(Object *root) {
    m_root = root;
}

Object *ObjectHierarchyModel::objectForIndex(const ModelIndex &index) const {
    return index.isValid() ? Engine::findObject(index.internalId()) : m_root;
}

int ObjectHierarchyModel::rowCount(const ModelIndex &parentIndex) const {
    Object *parentObject = objectForIndex(parentIndex);
    if(!parentObject) {
        return 0;
    }

    int result = 0;
    for(Object *child : parentObject->getChildren()) {
        if(child && !dynamic_cast<Component *>(child) && !dynamic_cast<Invalid *>(child)) {
            ++result;
        }
    }
    return result;
}

int ObjectHierarchyModel::columnCount(const ModelIndex &parentIndex) const {
    A_UNUSED(parentIndex);
    return 1;
}

ModelIndex ObjectHierarchyModel::index(int row, int column, const ModelIndex &parentIndex) const {
    if(row < 0 || column != 0) {
        return ModelIndex();
    }
    Object *parentObject = objectForIndex(parentIndex);
    if(!parentObject) {
        return ModelIndex();
    }

    int visibleRow = 0;
    for(Object *child : parentObject->getChildren()) {
        if(!child || dynamic_cast<Component *>(child) || dynamic_cast<Invalid *>(child)) {
            continue;
        }
        if(visibleRow == row) {
            return createIndex(row, column, child->uuid());
        }
        ++visibleRow;
    }
    return ModelIndex();
}

ModelIndex ObjectHierarchyModel::parent(const ModelIndex &modelIndex) const {
    Object *item = objectForIndex(modelIndex);
    Object *parentObject = item ? item->parent() : nullptr;
    if(!parentObject || parentObject == m_root) {
        return ModelIndex();
    }
    Object *grandParent = parentObject->parent();
    if(!grandParent) {
        return ModelIndex();
    }
    int row = 0;
    for(Object *sibling : grandParent->getChildren()) {
        if(!sibling || dynamic_cast<Component *>(sibling) || dynamic_cast<Invalid *>(sibling)) {
            continue;
        }
        if(sibling == parentObject) {
            return createIndex(row, 0, parentObject->uuid());
        }
        ++row;
    }
    return ModelIndex();
}

Variant ObjectHierarchyModel::data(const ModelIndex &modelIndex, int role) const {
    if(!modelIndex.isValid()) {
        return Variant();
    }
    Object *item = objectForIndex(modelIndex);
    if(!item) {
        return Variant();
    }
    if(role == UserRole) {
        return Variant(TString::number(static_cast<long long>(item->uuid())) + ":" + item->name());
    }
    if(role != DisplayRole && role != ToolTipRole && role != EditRole) {
        return Variant();
    }
    TString label = item->name();
    Scene *scene = dynamic_cast<Scene *>(item);
    if(scene && scene->isModified()) {
        label += " *";
    }
    return Variant(label);
}

ModelIndex ObjectHierarchyModel::indexForObject(const Object *object) const {
    if(!object || !m_root || object == m_root) {
        return ModelIndex();
    }
    return findObjectIndex(object, ModelIndex());
}

ModelIndex ObjectHierarchyModel::findObjectIndex(const Object *object, const ModelIndex &parentIndex) const {
    Object *parentObject = objectForIndex(parentIndex);
    if(!parentObject) {
        return ModelIndex();
    }

    int row = 0;
    for(Object *child : parentObject->getChildren()) {
        if(!child || dynamic_cast<Component *>(child) || dynamic_cast<Invalid *>(child)) {
            continue;
        }
        ModelIndex itemIndex = createIndex(row, 0, child->uuid());
        if(child == object) {
            return itemIndex;
        }
        ModelIndex result = findObjectIndex(object, itemIndex);
        if(result.isValid()) {
            return result;
        }
        ++row;
    }
    return ModelIndex();
}
