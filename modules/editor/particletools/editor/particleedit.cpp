#include "particleedit.h"

#include <global.h>

#include <viewport/cameracontroller.h>
#include <editor/editorgadget.h>

#include <world.h>
#include <scene.h>
#include <actor.h>
#include <transform.h>
#include <effectrender.h>
#include <camera.h>
#include <directlight.h>

#include <menu.h>
#include <layout.h>
#include <splitter.h>
#include <button.h>

#include "effectbuilder.h"
#include "modules/effectmodule.h"

#include "actions/createmodule.h"
#include "actions/deletemodule.h"

namespace {
const char *gFunction("function");
const char *gDirectLight("DirectLight");
const char *gEffectRender("EffectRender");
}

ParticleEdit::ParticleEdit() :
    m_builder(new EffectBuilder),
    m_previewController(new CameraController),
    m_graphView(nullptr),
    m_preview(nullptr),
    m_previewWorld(nullptr),
    m_light(nullptr),
    m_render(nullptr),
    m_moduleButton(nullptr),
    m_moduleButtonMenu(nullptr),
    m_splitter(nullptr) {

    m_previewController->blockMovement(true);
    m_previewController->setFree(false);

    m_previewWorld = Engine::objectCreate<World>("World");
    Scene *scene = Engine::objectCreate<Scene>("Scene", m_previewWorld);

    m_light = Engine::composeActor<DirectLight>(gDirectLight, scene);
    m_light->transform()->setRotation(Vector3(-45.0f, 45.0f, 0.0f));

    Actor *effect = Engine::composeActor<EffectRender>(gEffectRender, scene);
    m_render = effect->getComponent<EffectRender>();

    EffectGraph *graph = &m_builder->graph();

    connect(graph, _SIGNAL(effectUpdated()), this, _SLOT(onUpdateTemplate()));
    connect(graph, _SIGNAL(moduleChanged()), this, _SLOT(onModuleChanged()));
    connect(graph, _SIGNAL(graphUpdated()), this, _SIGNAL(updated()));

    Layout *rootLayout = new Layout;
    rootLayout->setOrientation(Widget::Vertical);
    rootLayout->setSpacing(1);
    setLayout(rootLayout);

    m_splitter = Widget::createWidget<Splitter>("AnimationControllerSplitter", this);
    m_splitter->setOrientation(Widget::Horizontal);
    m_splitter->setHorizontalPolicy(Widget::Expanding);
    m_splitter->setVerticalPolicy(Widget::Expanding);
    rootLayout->addWidget(m_splitter);

    m_preview = Widget::createWidget<Viewport>("AnimationPreview", m_splitter);
    m_preview->setController(m_previewController);
    m_preview->setWorld(m_previewWorld);
    m_preview->setLiveUpdate(true);
    static_cast<Widget *>(m_preview)->setSize(Vector2(200.0f, 0.0f));
    m_preview->setHorizontalPolicy(Widget::Preferred);
    m_preview->setVerticalPolicy(Widget::Expanding);
    m_preview->init();
    m_preview->showGizmos(false);

    m_graphView = new GraphView;
    m_graphView->setParent(m_splitter);
    m_graphView->setUndoStack(m_undoRedo);
    m_graphView->initialize();
    m_graphView->setHorizontalPolicy(Widget::Expanding);
    m_graphView->setVerticalPolicy(Widget::Expanding);

    m_splitter->addWidget(m_preview);
    m_splitter->addWidget(m_graphView);
    m_splitter->setInitialShare(0.5f);
    connect(m_graphView, _SIGNAL(selectionChanged()), this, _SLOT(onSelectionChanged()));
    connect(m_graphView, _SIGNAL(copied()), this, _SIGNAL(copyPasteChanged()));
    m_graphView->setGraph(graph);

    //readSettings();
}

ParticleEdit::~ParticleEdit() {
    delete m_render->world();

    m_light = nullptr;
    m_render = nullptr;
}

StringList ParticleEdit::suffixes() const {
    StringList result;
    for(auto &it : static_cast<AssetConverter *>(m_builder)->suffixes()) {
        result.push_back(it.data());
    }
    return result;
}

TString ParticleEdit::assetType() const {
    return "Visual Effect";
}

void ParticleEdit::onActivated() {
    if(m_graphView) {
        m_graphView->selectionChanged();
    }
}

void ParticleEdit::onCutAction() {
    m_graphView->onCutAction();
}

void ParticleEdit::onCopyAction() {
    m_graphView->onCopyAction();
}

void ParticleEdit::onPasteAction() {
    m_graphView->onPasteAction();
}

bool ParticleEdit::isCopyActionAvailable() const {
    return m_graphView->isCopyActionAvailable();
}

bool ParticleEdit::isPasteActionAvailable() const {
    return m_graphView->isPasteActionAvailable();
}

void ParticleEdit::onAddModule(Action *action) {
    EffectGraph *graph = &m_builder->graph();
    m_undoRedo->push(new CreateModule(action->text().toStdString(), graph, TString("Create %1").arg(action->text())));
}

void ParticleEdit::onObjectsChanged(const TString &property, const Variant &value) {
    EditorGadget *gadget = dynamic_cast<EditorGadget *>(sender());
    if(gadget) {
        TString propertyName;
        Object::ObjectList objects = EditorGadget::objectsForProperty(gadget->selected(), property, propertyName);
        m_graphView->onObjectsChanged(objects, propertyName, value);
    }
}

std::list<Widget *> ParticleEdit::propertiesActionWidgets(Object *object) {
    std::list<Widget *> result;

    if(dynamic_cast<EffectModule *>(object)) {
        Button *button = new Button();
        button->setProperty(gFunction, Variant::fromValue(object));
        button->setIcon(Engine::loadResource<Sprite>(".editor/generic.png/Close"));
        connect(button, _SIGNAL(clicked()), this, _SLOT(onDeleteModule()));

        result.push_back(button);
    }

    return result;
}

Widget *ParticleEdit::propertiesWidget() {
    if(m_moduleButton == nullptr) {
        m_moduleButton = new Button;

        m_moduleButton->setText("Add Modificator");
        //m_moduleButton->setToolTip(tr("Adds a new Modificator to this Emitter."));

        //m_moduleButtonMenu = new Menu;
        //for(auto &it : m_builder->graph().modules()) {
        //    Menu *menu = m_moduleButtonMenu;
        //    TString str(it);
        //    StringList list = str.split('/');
        //    for(int i = 0; i < list.size(); i++) {
        //        if(i == list.size() - 1) {
        //            menu->addAction(list.at(i));
        //        } else {
        //            bool found = false;
        //            for(auto &it : menu->actions()) {
        //                if(it->text() == list.at(i)) {
        //                    if(it->menu()) {
        //                        found = true;
        //                        menu = it->menu();
        //                        break;
        //                    }
        //                }
        //            }
        //            if(!found) {
        //                menu = menu->addMenu(list.at(i));
        //            }
        //        }
        //    }
        //}

        //connect(m_moduleButtonMenu, &Menu::triggered, this, &ParticleEdit::onAddModule);

        //m_moduleButton->setMenu(m_moduleButtonMenu);
    }
    return m_moduleButton;
}

void ParticleEdit::loadAsset(AssetConverterSettings *settings) {
    if(std::find(m_settings.begin(), m_settings.end(), settings) == m_settings.end()) {
        AssetEditor::loadAsset(settings);

        VisualEffect *effect = Engine::loadResource<VisualEffect>(settings->destination());
        m_render->setEffect(effect);

        EffectGraph &graph = m_builder->graph();
        graph.load(settings->source());

        onUpdateTemplate();
    }
}

void ParticleEdit::saveAsset(const TString &path) {
    if(!path.isEmpty() || !m_settings.front()->source().isEmpty()) {
        m_builder->graph().save(path.isEmpty() ? m_settings.front()->source() : path);

        m_undoRedo->setClean();
    }
}

void ParticleEdit::onUpdateTemplate() {
    VisualEffect *effect = m_render->effect();
    if(effect) {
        ResourceSystem::loadResourceData(effect, m_builder->graph().data());
        m_render->setEffect(effect);

        emit updated();
    }
}

void ParticleEdit::onModuleChanged() {
    if(m_graphView) {
        m_graphView->selectionChanged();
    }
}

void ParticleEdit::onDeleteModule() {
    EffectModule *module = static_cast<EffectModule *>(sender()->property(gFunction).value<Object *>());

    EffectGraph *graph = &m_builder->graph();
    m_undoRedo->push(new DeleteModule(module, graph, TString("Delete %1").arg(module->name())));
}

Object::ObjectList ParticleEdit::selected() const {
    return m_graphView->selected();
}
