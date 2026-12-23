#include "pipelineedit.h"

#include <engine.h>
#include <pipelinetask.h>
#include <pipelinecontext.h>

#include <world.h>
#include <scene.h>
#include <actor.h>
#include <transform.h>
#include <meshrender.h>
#include <directlight.h>

#include <mesh.h>

#include <layout.h>
#include <splitter.h>

#include <editor/undostack.h>
#include <editor/editorgadget.h>
#include <viewport/cameracontroller.h>

#include <global.h>
#include <json.h>

#include "../converter/pipelineconverter.h"
#include "../converter/pipelinetaskgraph.h"

#include <algorithm>

namespace {
    const char *gMeshRender("MeshRender");
    const char *gDirectLight("DirectLight");
}

PipelineEdit::PipelineEdit() :
        m_graph(new PipelineTaskGraph),
        m_builder(new PipelineConverter()),
        m_previewWorld(Engine::objectCreate<World>("World")),
        m_controller(new CameraController) {

    connect(m_graph, _SIGNAL(graphUpdated()), this, _SLOT(onGraphUpdated()));

    Layout *rootLayout = new Layout;
    rootLayout->setOrientation(Widget::Vertical);
    rootLayout->setSpacing(1);
    setLayout(rootLayout);

    m_splitter = Widget::createWidget<Splitter>("PipelineSplitter", this);
    m_splitter->setOrientation(Widget::Horizontal);
    m_splitter->setHorizontalPolicy(Widget::Expanding);
    m_splitter->setVerticalPolicy(Widget::Expanding);
    rootLayout->addWidget(m_splitter);

    m_preview = Widget::createWidget<Viewport>("PipelinePreview", m_splitter);
    m_preview->setController(m_controller);
    m_preview->setWorld(m_previewWorld);
    m_preview->setLiveUpdate(true);
    static_cast<Widget *>(m_preview)->setSize(Vector2(200.0f, 0.0f));
    m_preview->setHorizontalPolicy(Widget::Preferred);
    m_preview->setVerticalPolicy(Widget::Expanding);
    m_preview->init();
    m_preview->setVisible(false);

    m_graphView = new GraphView;
    m_graphView->setParent(m_splitter);
    m_graphView->setEditor(this);
    m_graphView->setUndoStack(m_undoRedo);
    m_graphView->initialize();
    m_graphView->setHorizontalPolicy(Widget::Expanding);
    m_graphView->setVerticalPolicy(Widget::Expanding);
    m_graphView->setGraph(m_graph);
    connect(m_graphView, _SIGNAL(selectionChanged()), this, _SIGNAL(selectionChanged()));

    m_splitter->addWidget(m_preview);
    m_splitter->addWidget(m_graphView);
    m_splitter->setInitialShare(0.5f);

    //readSettings();
}

PipelineEdit::~PipelineEdit() {
    //writeSettings();
}

StringList PipelineEdit::suffixes() const {
    return static_cast<AssetConverter *>(m_builder)->suffixes();
}

TString PipelineEdit::assetType() const {
    return "Pipeline";
}

void PipelineEdit::onActivated() {
    AssetEditor::onActivated();
    m_graphView->selectionChanged();
}

void PipelineEdit::onCutAction() {
    m_graphView->onCutAction();
}

void PipelineEdit::onCopyAction() {
    m_graphView->onCopyAction();
}

void PipelineEdit::onPasteAction() {
    m_graphView->onPasteAction();
}

void PipelineEdit::loadAsset(AssetConverterSettings *settings) {
    if(std::find(m_settings.begin(), m_settings.end(), settings) == m_settings.end()) {
        AssetEditor::loadAsset(settings);

        m_graph->load(m_settings.front()->source());
    }
}

void PipelineEdit::saveAsset(const TString &path) {
    if(!path.isEmpty() || !m_settings.front()->source().isEmpty()) {
        m_graph->save(path.isEmpty() ? m_settings.front()->source() : path);

        m_undoRedo->setClean();
    }
}

void PipelineEdit::onGraphUpdated() {
    if(m_builder && m_graph->buildGraph()) {
        // Need to attach it
        m_graph->data();
    }

    updated();
}

void PipelineEdit::onObjectsChanged(const TString &property, const Variant &value) {
    EditorGadget *gadget = dynamic_cast<EditorGadget *>(sender());
    if(gadget) {
        m_graphView->onObjectsChanged(m_graphView->selected(), property, value);
    }
}

Object::ObjectList PipelineEdit::selected() const {
    return m_graphView->selected();
}
