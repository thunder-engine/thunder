#include "particleedit.h"

#include <global.h>
#include <log.h>

#include <algorithm>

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

    setName("Effect Editor");
    setIcon(Engine::loadResource<Sprite>(".editor/particle.png/Icon"));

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
    m_graphView->setEditor(this);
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
    AssetEditor::onActivated();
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
    auto it = m_moduleActions.find(action);
    if(it == m_moduleActions.end()) {
        return;
    }

    EffectGraph *graph = &m_builder->graph();
    m_undoRedo->push(new CreateModule(it->second, graph, TString("Create %1").arg(action->text())));
}

void ParticleEdit::onModuleMenuClicked() {
    if(m_moduleButtonMenu) {
        m_moduleButtonMenu->show(Vector2());
    }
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
        button->setIcon(Engine::loadResource<Sprite>(".engine/ui.png/Close"));
        connect(button, _SIGNAL(clicked()), this, _SLOT(onDeleteModule()));

        result.push_back(button);
    }

    return result;
}

void ParticleEdit::createModuleMenu() {
    m_moduleButtonMenu = Widget::createWidget<Menu>("AddModificatorMenu", m_moduleButton);
    if(!m_moduleButtonMenu) {
        aError() << "Unable to create the Add Modificator menu.";
        return;
    }

    m_moduleButtonMenu->setAnchors(Vector2(0.0f), Vector2(0.0f));
    std::map<TString, Menu *> submenus;
    submenus[""] = m_moduleButtonMenu;
    connect(m_moduleButtonMenu, _SIGNAL(actionTriggered(Action *)), this, _SLOT(onAddModule(Action *)));

    for(const TString &module : m_builder->graph().modules()) {
        StringList parts = module.split('/');
        if(parts.empty()) {
            continue;
        }

        Menu *menu = m_moduleButtonMenu;
        TString path;
        bool validPath = true;
        auto part = parts.begin();
        for(; part != parts.end(); ++part) {
            auto next = part;
            ++next;
            if(next == parts.end()) {
                break;
            }
            if(part->isEmpty()) {
                validPath = false;
                break;
            }
            if(!path.isEmpty()) {
                path += "/";
            }
            path += *part;

            auto submenuIt = submenus.find(path);
            if(submenuIt == submenus.end()) {
                Menu *submenu = Widget::createWidget<Menu>(path + "Menu", menu);
                if(!submenu) {
                    aError() << "Unable to create a submenu for module:" << module;
                    validPath = false;
                    break;
                }
                menu->addSubmenu(*part, submenu);
                connect(submenu, _SIGNAL(actionTriggered(Action *)), this, _SLOT(onAddModule(Action *)));
                submenuIt = submenus.insert(std::make_pair(path, submenu)).first;
            }
            menu = submenuIt->second;
        }

        if(!validPath || part == parts.end() || part->isEmpty()) {
            continue;
        }
        Action *action = menu->addAction(*part);
        if(action) {
            m_moduleActions[action] = module;
        } else {
            aError() << "Unable to add module to the menu:" << module;
        }
    }
}

Widget *ParticleEdit::propertiesWidget() {
    if(m_moduleButton == nullptr) {
        m_moduleButton = Widget::createWidget<Button>("AddModificator");
        if(!m_moduleButton) {
            aError() << "Unable to create the Add Modificator button.";
            return nullptr;
        }

        m_moduleButton->setText("Add Modificator");
        //m_moduleButton->setToolTip(tr("Adds a new Modificator to this Emitter."));
        connect(m_moduleButton, _SIGNAL(clicked()), this, _SLOT(onModuleMenuClicked()));
        createModuleMenu();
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

        updated();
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
