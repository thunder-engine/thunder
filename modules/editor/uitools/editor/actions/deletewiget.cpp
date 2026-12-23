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
#include "deletewiget.h"

#include "../uiedit.h"

DeleteObject::DeleteObject(const Object::ObjectList &objects, UiEdit *editor, const TString &name, UndoCommand *group) :
        UndoCommand(name, group),
        m_editor(editor) {

    for(auto it : objects) {
        m_objects.push_back(it->uuid());
    }
}

void DeleteObject::undo() {
    m_objects.clear();

    for(auto &ref : m_dump) {
        Object *object = Engine::toObject(ref);
        if(object) {
            m_objects.push_back(object->uuid());
        }
    }

    m_editor->setSelection(nullptr);
    for(auto uuid : m_objects) {
        Object *object = Engine::findObject(uuid);
        if(object) {
            m_editor->setSelection(object);
        }
    }

    m_editor->objectsHierarchyChanged(m_editor->m_documentRoot);
}

void DeleteObject::redo() {
    m_dump.clear();

    for(auto it : m_objects)  {
        Object *object = Engine::findObject(it);
        if(object) {
            m_dump.push_back(Engine::toVariant(object));
            delete object;
        }
    }

    m_editor->setSelection(nullptr);

    m_editor->objectsHierarchyChanged(m_editor->m_documentRoot);
}
