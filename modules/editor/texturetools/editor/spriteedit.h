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
#ifndef SPRITEEDIT_H
#define SPRITEEDIT_H

#include <editor/asseteditor.h>

class Resource;
class SpriteController;
class TextureConverter;
class Widget;

class SpriteEdit : public AssetEditor {
    A_OBJECT(SpriteEdit, AssetEditor, Editor)
    A_METHODS(
        A_SLOT(SpriteEdit::onUpdateTemplate)
    )
    A_NOENUMS()
    A_NOPROPERTIES()

public:
    SpriteEdit();
    ~SpriteEdit() override;

    StringList suffixes() const override;
    TString assetType() const override;
    Object::ObjectList selected() const override;

    void onActivated() override;

    void onUpdateTemplate();

protected:
    bool isModified() const override;
    void onObjectsChanged(const TString &property, const Variant &value) override;
    void loadAsset(AssetConverterSettings *settings) override;
    void saveAsset(const TString &path = TString()) override;

private:
    void updatePreview();
    static void resourceUpdated(int state, void *ptr);

private:
    Resource *m_resource;
    TextureConverter *m_converter;
    SpriteController *m_controller;
    Widget *m_preview;
};

#endif // SPRITEEDIT_H
