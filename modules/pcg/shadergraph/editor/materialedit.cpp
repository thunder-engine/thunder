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
#include "materialedit.h"

#include <commandbuffer.h>
#include <engine.h>
#include <global.h>
#include <log.h>
#include <pipelinetask.h>

#include <actor.h>
#include <components/directlight.h>
#include <components/meshrender.h>
#include <components/scene.h>
#include <components/transform.h>
#include <components/world.h>

#include <editor/editorgadget.h>
#include <systems/resourcesystem.h>
#include <layout.h>
#include <button.h>
#include <frame.h>
#include <splitter.h>
#include <viewport/cameracontroller.h>

#include <resources/mesh.h>
#include <resources/material.h>

#include <pipelinecontext.h>

#include <converters/shaderbuilder.h>
#include "../converter/shadergraph.h"

#include <algorithm>

namespace {
const char *gMeshRender("MeshRender");
const char *gDirectLight("DirectLight");
}

class PreviewRender : public PipelineTask {
public:
    explicit PreviewRender(ShaderGraph *graph) :
            m_graph(graph) {
    }

    void setGraph(ShaderGraph *graph) {
        m_graph = graph;
    }

private:
    void exec() override {
        if(m_graph) {
            m_context->buffer()->setViewport(0, 0, 150, 150);
            m_graph->updatePreviews(*m_context->buffer());
        }
    }

private:
    ShaderGraph *m_graph;
};

MaterialEdit::MaterialEdit() :
        m_mesh(nullptr),
        m_light(nullptr),
        m_material(nullptr),
        m_graph(new ShaderGraph),
        m_builder(new ShaderBuilder),
        m_controller(new CameraController),
        m_preview(nullptr),
        m_graphView(nullptr),
        m_splitter(nullptr),
        m_previewRender(nullptr),
        m_materialReady(false) {

    setName("Material Editor");
    setIcon(Engine::loadResource<Sprite>(".editor/material.png/Icon"));

    m_controller->blockMovement(true);
    m_controller->setFree(false);

    World *world = Engine::objectCreate<World>("World");
    Scene *scene = Engine::objectCreate<Scene>("Scene", world);

    m_light = Engine::composeActor<DirectLight>(gDirectLight, scene);
    m_light->transform()->setRotation(Vector3(-45.0f, 45.0f, 0.0f));
    m_mesh = Engine::composeActor<MeshRender>(gMeshRender, scene);
    m_material = Engine::objectCreate<Material>();

    connect(m_graph, _SIGNAL(graphUpdated()), this, _SLOT(onGraphUpdated()));

    Layout *rootLayout = new Layout;
    rootLayout->setOrientation(Widget::Vertical);
    rootLayout->setSpacing(1);
    setLayout(rootLayout);

    Frame *toolbar = Widget::createWidget<Frame>("MaterialEditorToolbar", this);
    if(!toolbar) {
        aError() << "Unable to create the Material Editor toolbar.";
        return;
    }
    toolbar->setSize(Vector2(800.0f, 26.0f));
    toolbar->setVerticalPolicy(Widget::Fixed);
    toolbar->setHorizontalPolicy(Widget::Expanding);

    Layout *toolbarLayout = new Layout;
    toolbarLayout->setOrientation(Widget::Horizontal);
    toolbarLayout->setSpacing(2);
    toolbar->setLayout(toolbarLayout);
    rootLayout->addWidget(toolbar);

    const auto addButton = [this, toolbar, toolbarLayout](const TString &name, const TString &text,
                                                          const char *slot) {
        Button *button = Widget::createWidget<Button>(name, toolbar);
        if(!button) {
            aError() << "Unable to create the Material Editor button:" << name;
            return;
        }
        button->setText(text);
        button->setSize(Vector2(70.0f, 24.0f));
        toolbarLayout->addWidget(button);
        connect(button, _SIGNAL(clicked()), this, slot);
    };
    addButton("PlaneButton", "Plane", _SLOT(onPlaneClicked()));
    addButton("CubeButton", "Cube", _SLOT(onCubeClicked()));
    addButton("SphereButton", "Sphere", _SLOT(onSphereClicked()));
    addButton("CodeButton", "Code", _SLOT(onCodeClicked()));

    m_splitter = Widget::createWidget<Splitter>("MaterialSplitter", this);
    m_splitter->setOrientation(Widget::Horizontal);
    m_splitter->setHorizontalPolicy(Widget::Expanding);
    m_splitter->setVerticalPolicy(Widget::Expanding);
    rootLayout->addWidget(m_splitter);

    m_preview = Widget::createWidget<Viewport>("MaterialPreview", m_splitter);
    m_preview->setController(m_controller);
    m_preview->setWorld(world);
    m_preview->setGridEnabled(false);
    m_preview->showCube(true);
    m_preview->showGizmos(false);
    static_cast<Widget *>(m_preview)->setSize(Vector2(200.0f, 0.0f));
    m_preview->setHorizontalPolicy(Widget::Preferred);
    m_preview->setVerticalPolicy(Widget::Expanding);
    m_preview->init();
    changeMesh(Engine::loadResource<Mesh>(".editor/sphere.fbx/Sphere001"));
    m_previewRender = new PreviewRender(m_graph);
    m_preview->addRenderTask(m_previewRender);

    m_graphView = new GraphView;
    m_graphView->setParent(m_splitter);
    m_graphView->setEditor(this);
    m_graphView->setUndoStack(m_undoRedo);
    m_graphView->initialize();
    m_graphView->setHorizontalPolicy(Widget::Expanding);
    m_graphView->setVerticalPolicy(Widget::Expanding);
    m_splitter->addWidget(m_preview);
    m_splitter->addWidget(m_graphView);
    m_splitter->setInitialShare(0.4f);
    connect(m_graphView, _SIGNAL(selectionChanged()), this, _SIGNAL(selectionChanged()));
    connect(m_graphView, _SIGNAL(copied()), this, _SIGNAL(copyPasteChanged()));
    m_graphView->setGraph(m_graph);
}

MaterialEdit::~MaterialEdit() {
    m_previewRender->setGraph(nullptr);
    delete m_graph;
    m_graph = nullptr;

    delete m_builder;
    m_builder = nullptr;

    delete m_controller;
    m_controller = nullptr;

    delete m_light->world();
    m_light = nullptr;
    m_mesh = nullptr;

    delete m_material;
    m_material = nullptr;
}

StringList MaterialEdit::suffixes() const {
    return {"mtl"};
}

TString MaterialEdit::assetType() const {
    return "Material";
}

void MaterialEdit::onActivated() {
    AssetEditor::onActivated();
    if(m_graphView) {
        m_graphView->selectionChanged();
    }
}

void MaterialEdit::onCutAction() {
    m_graphView->onCutAction();
}

void MaterialEdit::onCopyAction() {
    m_graphView->onCopyAction();
}

void MaterialEdit::onPasteAction() {
    m_graphView->onPasteAction();
}

bool MaterialEdit::isCopyActionAvailable() const {
    return m_graphView->isCopyActionAvailable();
}

bool MaterialEdit::isPasteActionAvailable() const {
    return m_graphView->isPasteActionAvailable();
}

void MaterialEdit::onObjectsChanged(const TString &property, const Variant &value) {
    EditorGadget *gadget = dynamic_cast<EditorGadget *>(sender());
    if(gadget) {
        TString propertyName;
        Object::ObjectList objects = EditorGadget::objectsForProperty(gadget->selected(), property, propertyName);
        m_graphView->onObjectsChanged(objects, propertyName, value);
    }
}

void MaterialEdit::loadAsset(AssetConverterSettings *settings) {
    if(std::find(m_settings.begin(), m_settings.end(), settings) == m_settings.end()) {
        AssetEditor::loadAsset(settings);
        m_graph->load(settings->source());
        m_graphView->setGraph(m_graph);

    }
}

void MaterialEdit::saveAsset(const TString &path) {
    if(!path.isEmpty() || !m_settings.front()->source().isEmpty()) {
        m_graph->save(path.isEmpty() ? m_settings.front()->source() : path);
        m_undoRedo->setClean();
    }
}

void MaterialEdit::discardChanges() {
    if(m_settings.empty() || !m_settings.front()) {
        return;
    }

    m_graph->load(m_settings.front()->source());
    m_graphView->setGraph(m_graph);
    m_undoRedo->clear();
}

void MaterialEdit::onGraphUpdated() {
    if(m_graph->buildGraph()) {
        VariantMap data = m_graph->data(true);

        if(ShaderBuilder::compileData(ShaderBuilder::currentRhi(), data) &&
           ShaderBuilder::packShaderData(data, ShaderBuilder::currentRhi())) {
            ResourceSystem::loadResourceData(m_material, data);

            MeshRender *mesh = m_mesh->getComponent<MeshRender>();
            if(mesh) {
                if(!m_materialReady || mesh->material() != m_material) {
                    mesh->setMaterial(m_material);
                } else {
                    MaterialInstance *instance = mesh->materialInstance(0);
                    m_material->initInstance(instance);
                }
                m_materialReady = true;
            }
        }
    }
    updated();
}

void MaterialEdit::changeMesh(Mesh *mesh) {
    MeshRender *render = m_mesh->getComponent<MeshRender>();
    if(render) {
        render->setMesh(mesh);
        if(m_materialReady) {
            render->setMaterial(m_material);
        }
        float bottom;
        m_controller->setFocusOn(m_mesh, bottom);
    }
}

void MaterialEdit::onPlaneClicked() {
    changeMesh(PipelineContext::defaultPlane());
}

void MaterialEdit::onCubeClicked() {
    changeMesh(PipelineContext::defaultCube());
}

void MaterialEdit::onSphereClicked() {
    changeMesh(Engine::loadResource<Mesh>(".editor/sphere.fbx/Sphere001"));
}

Object::ObjectList MaterialEdit::selected() const {
    return m_graphView->selected();
}
