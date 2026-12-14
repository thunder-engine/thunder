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
#ifndef PASTEOBJECTS_H
#define PASTEOBJECTS_H

#include "../objectcontroller.h"

class PasteObjects : public UndoCommand {
public:
    PasteObjects(const VariantList &data, ObjectController *ctrl, const TString &name = "Paste Object",
                 UndoCommand *group = nullptr, Object *parent = nullptr,
                 const Vector3 &position = Vector3(), bool placeAtPosition = false);
    void undo() override;
    void redo() override;

    Object *buildObject(const Variant &data, Object *parent, bool generate);

    void placeAtPosition(Object *object, Object *parent);

    void detachObjectUUID(Object *object, uint32_t uuid);

protected:
    VariantList m_data;

    std::unordered_map<uint32_t, uint32_t> m_uuidPairs;

    std::list<uint32_t> m_selected;

    ObjectController *m_controller;

    uint32_t m_parent;

    uint32_t m_prefab;
    Vector3 m_position;
    bool m_placeAtPosition;

};

#endif // PASTEOBJECTS_H
