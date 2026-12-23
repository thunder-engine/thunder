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
#include "pastewidget.h"

#include <components/component.h>
#include "../uiedit.h"

PasteWidget::PasteWidget(UiEdit *editor, const TString &name, UndoCommand *group) :
        UndoCommand(name, group),
        m_data(editor->m_copyData),
        m_editor(editor) {

}

void PasteWidget::undo() {
    for(auto it : m_objects) {
        Object *object = Engine::findObject(it);
        if(object) {
            delete object;
        }
    }

    m_editor->setSelection(nullptr);
    for(auto uuid : m_selected) {
        Object *object = Engine::findObject(uuid);
        if(object) {
            m_editor->setSelection(object);
        }
    }

    m_editor->objectsHierarchyChanged(m_editor->m_documentRoot);
}

void PasteWidget::redo() {
    m_objects.clear();
    m_selected.clear();

    for(auto it : m_editor->selected()) {
        m_selected.push_back(it->uuid());
    }

    Engine::blockObjectCache(true);
    Object *object = Engine::toObject(m_data);
    Engine::blockObjectCache(false);

    Object::ObjectList objects;
    Object::enumObjects(object, objects);

    for(auto it : objects) {
        uint32_t oldUuid = it->uuid();

        Engine::blockObjectCache(true);
        Engine::replaceUUID(it, Engine::generateUUID());
        Engine::blockObjectCache(false);

        auto uuid = m_uuidBinds.find(oldUuid);
        if(uuid == m_uuidBinds.end()) {
            uint32_t newUuid = Engine::generateUUID();
            Engine::replaceUUID(it, newUuid);

            m_uuidBinds[oldUuid] = newUuid;
        } else {
            Engine::replaceUUID(it, uuid->second);
        }
    }

    for(auto it : objects) {
        const MetaObject *meta = it->metaObject();
        for(int i = 0; i < meta->propertyCount(); i++) {
            MetaProperty property = meta->property(i);

            TString editor = UiEdit::propertyTag(property, "editor=");
            if(editor == "Component") {
                Variant value = property.read(it);
                Component *component = (value.data() == nullptr) ? nullptr : *(reinterpret_cast<Component **>(value.data()));
                if(component) {
                    auto componentUuid = m_uuidBinds.find(component->uuid());
                    if(componentUuid != m_uuidBinds.end()) {
                        Object *newComponent = Engine::findObject(componentUuid->second);
                        if(newComponent) {
                            property.write(it, Variant(value.userType(), &newComponent));
                        }
                    }
                }
            }
        }
    }

    m_objects.push_back(object->uuid());

    m_editor->setSelection(object);

    m_editor->objectsHierarchyChanged(m_editor->m_documentRoot);
}
