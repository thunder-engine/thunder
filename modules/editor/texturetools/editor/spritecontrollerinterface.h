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
#ifndef SPRITECONTROLLERINTERFACE_H
#define SPRITECONTROLLERINTERFACE_H

#include <object.h>

#include "../converter/textureconverter.h"

class UndoStack;

class SpriteControllerInterface {
public:
    virtual ~SpriteControllerInterface() = default;

    virtual TextureImportSettings *settings() const = 0;
    virtual void setSettings(TextureImportSettings *settings) = 0;
    virtual void setSize(uint32_t width, uint32_t height) = 0;
    virtual uint32_t width() const = 0;
    virtual uint32_t height() const = 0;
    virtual bool isSelected(const TString &key) const = 0;
    virtual void selectElement(const TString &key) = 0;
    virtual TString selectedElement() const = 0;
    virtual bool isDrag() const = 0;
    virtual void setDrag(bool drag) = 0;
    virtual Vector3 world() const = 0;
    virtual UndoStack *undoRedo() const = 0;
    virtual Object::ObjectList selected() = 0;
    virtual void updated() = 0;
};

#endif // SPRITECONTROLLERINTERFACE_H
