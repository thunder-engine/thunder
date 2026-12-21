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
#ifndef MATERIALEDIT_H
#define MATERIALEDIT_H

#include <editor/asseteditor.h>
#include <graph/graphview.h>
#include <viewport/viewport.h>

class CameraController;
class Actor;
class Material;
class Mesh;
class ShaderBuilder;
class ShaderGraph;
class Splitter;
class PreviewRender;

class MaterialEdit : public AssetEditor {
    A_OBJECT(MaterialEdit, AssetEditor, Editor)
    A_METHODS(
        A_SLOT(MaterialEdit::onGraphUpdated),
        A_SLOT(MaterialEdit::onPlaneClicked),
        A_SLOT(MaterialEdit::onCubeClicked),
        A_SLOT(MaterialEdit::onSphereClicked)
    )
    A_NOENUMS()
    A_NOPROPERTIES()

public:
    MaterialEdit();
    ~MaterialEdit() override;

    StringList suffixes() const override;
    TString assetType() const override;
    Object::ObjectList selected() const override;
    void onCutAction() override;
    void onCopyAction() override;
    void onPasteAction() override;
    bool isCopyActionAvailable() const;
    bool isPasteActionAvailable() const;

    void onGraphUpdated();
    void onPlaneClicked();
    void onCubeClicked();
    void onSphereClicked();

protected:
    void onActivated() override;
    void onObjectsChanged(const TString &property, const Variant &value) override;
    void loadAsset(AssetConverterSettings *settings) override;
    void saveAsset(const TString &path = TString()) override;
    void discardChanges() override;

private:
    void changeMesh(Mesh *mesh);

private:
    Actor *m_mesh;
    Actor *m_light;

    Material *m_material;

    ShaderGraph *m_graph;
    ShaderBuilder *m_builder;

    CameraController *m_controller;

    Viewport *m_preview;
    GraphView *m_graphView;
    Splitter *m_splitter;
    PreviewRender *m_previewRender;
    bool m_materialReady;
};

#endif // MATERIALEDIT_H
