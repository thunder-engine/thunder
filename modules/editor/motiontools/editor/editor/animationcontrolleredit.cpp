#include "animationcontrolleredit.h"

#include <action.h>
#include <button.h>
#include <dialog.h>
#include <lineedit.h>
#include <layout.h>
#include <menu.h>
#include <combobox.h>
#include <splitter.h>
#include <widget.h>

#include <actor.h>
#include <animator.h>
#include <armature.h>
#include <camera.h>
#include <directlight.h>
#include <scene.h>
#include <transform.h>
#include <world.h>

#include <prefab.h>
#include <animationstatemachine.h>

#include <viewport/cameracontroller.h>

#include <editor/projectsettings.h>
#include <editor/editorgadget.h>

#include <url.h>
#include <filedialog.h>
#include <log.h>

#include "../actions/addvariable.h"
#include "../actions/removevariable.h"
#include "../actions/renamevariable.h"
#include "../converter/animationbuilder.h"
#include "../converter/basestate.h"
#include "../converter/statelink.h"

#include <algorithm>

namespace {
    const char *gDirectLight("DirectLight");
}

AnimationControllerEdit::AnimationControllerEdit() :
        m_builder(new AnimationControllerBuilder),
        m_graph(new AnimationControllerGraph),
        m_stateMachine(Engine::objectCreate<AnimationStateMachine>()),
        m_graphView(nullptr),
        m_preview(nullptr),
        m_previewController(new CameraController),
        m_previewWorld(Engine::objectCreate<World>("World")),
        m_light(nullptr),
        m_animator(nullptr),
        m_armature(nullptr),
        m_addVariableButton(nullptr),
        m_addVariableMenu(nullptr),
        m_variableMenu(nullptr),
        m_renameVariableAction(nullptr),
        m_deleteVariableAction(nullptr),
        m_renameDialog(nullptr),
        m_renameEdit(nullptr),
        m_renamePending(false),
        m_splitter(nullptr) {

    setName("Animation Edit");
    setIcon(Engine::loadResource<Sprite>(".editor/motion.png/State"));

    m_previewController->blockMovement(true);
    m_previewController->setFree(false);

    Scene *scene = Engine::objectCreate<Scene>("Scene", m_previewWorld);
    m_light = Engine::composeActor<DirectLight>(gDirectLight, scene);
    m_light->transform()->setPosition(Vector3(0.0f, 5.0f, 0.0f));
    m_light->transform()->setRotation(Vector3(-45.0f, 45.0f, 0.0f));

    Object::connect(m_graph, _SIGNAL(graphUpdated()), this, _SLOT(onGraphUpdated()));
    Object::connect(m_graph, _SIGNAL(variableChanged()), this, _SLOT(onVariableChanged()));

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
    m_graphView->setGraph(m_graph);
    onSelectionChanged();

    m_renameDialog = Widget::createWidget<Dialog>("RenameVariableDialog", this);
    m_renameDialog->setSize(Vector2(320.0f, 44.0f));
    m_renameEdit = Widget::createWidget<LineEdit>("VariableName", m_renameDialog);
    m_renameEdit->setSize(Vector2(232.0f, 24.0f));
    m_renameEdit->setAnchors(Vector2(0.0f), Vector2(0.0f));
    m_renameEdit->setPivot(Vector2(0.0f));
    m_renameEdit->setPosition(Vector3(10.0f, 10.0f, 0.0f));
    m_renameEdit->setSelectAllOnFocus(true);
    Button *accept = Widget::createWidget<Button>("RenameAccept", m_renameDialog);
    accept->setText("OK");
    accept->setSize(Vector2(60.0f, 24.0f));
    accept->setAnchors(Vector2(0.0f), Vector2(0.0f));
    accept->setPivot(Vector2(0.0f));
    accept->setPosition(Vector3(250.0f, 10.0f, 0.0f));
    connect(accept, _SIGNAL(clicked()), this, _SLOT(onRenameClicked()));
    connect(m_renameEdit, _SIGNAL(editingFinished()), this, _SLOT(onRenameClicked()));
    connect(m_renameEdit, _SIGNAL(editingCanceled()), this, _SLOT(onRenameCanceled()));
    m_renameDialog->hide();

    m_variableMenu = Widget::createWidget<Menu>("VariableContextMenu", this);
    if(!m_variableMenu) {
        aError() << "Unable to create the animation variable context menu.";
    } else {
        m_renameVariableAction = m_variableMenu->addAction("Rename Variable");
        m_deleteVariableAction = m_variableMenu->addAction("Delete Variable");
        connect(m_variableMenu, _SIGNAL(actionTriggered(Action *)), this, _SLOT(onVariableAction(Action *)));
    }
}

AnimationControllerEdit::~AnimationControllerEdit() {
    delete m_builder;
    delete m_graph;
    delete m_previewController;
    delete m_previewWorld;
    delete m_stateMachine;
}

Widget *AnimationControllerEdit::propertiesWidget() {
    if(!m_addVariableButton) {
        m_addVariableButton = Widget::createWidget<Button>("AddVariable");
        m_addVariableButton->setText("Add Variable");

        m_addVariableMenu = Widget::createWidget<Menu>("AddVariableMenu");
        for(const TString &name : {TString("Boolean"), TString("Integer"), TString("Float")}) {
            m_addVariableMenu->addAction(name);
        }
        m_addVariableButton->setSubWidget(m_addVariableMenu);

        connect(m_addVariableMenu, _SIGNAL(actionTriggered(Action *)), this, _SLOT(onAddVariable(Action *)));
        connect(m_addVariableButton, _SIGNAL(clicked()), this, _SLOT(onPopupMenuClicked()));
    }
    return m_addVariableButton;
}

Menu *AnimationControllerEdit::propertyContextMenu(Object *object, const TString &property) {
    if(object != m_graph || !m_variableMenu) {
        return nullptr;
    }

    const StringList variables = m_graph->variables();
    if(std::find(variables.begin(), variables.end(), property) == variables.end()) {
        return nullptr;
    }

    m_contextVariable = property;
    return m_variableMenu;
}

Object::ObjectList AnimationControllerEdit::selected() const {
    return m_graphView ? m_graphView->selected() : Object::ObjectList();
}

StringList AnimationControllerEdit::suffixes() const {
    return m_builder ? m_builder->suffixes() : StringList();
}

TString AnimationControllerEdit::assetType() const {
    return "Animation";
}

void AnimationControllerEdit::onActivated() {
    if(m_graphView) {
        m_graphView->selectionChanged();
    }
}

void AnimationControllerEdit::onSave() {
    if(m_settings.empty()) {
        return;
    }
    if(m_settings.front() && !m_settings.front()->source().isEmpty()) {
        saveAsset(m_settings.front()->source());
    } else {
        onSaveAs();
    }
}

void AnimationControllerEdit::onSaveAs() {
    if(m_settings.empty()) {
        return;
    }
    if(!Editor::project()) {
        aError() << "Unable to save an animation asset before the project is initialized.";
        return;
    }
    const TString assetTypeName = m_settings.front()->typeName();
    StringList filters;
    for(const TString &suffix : suffixes()) {
        filters.push_back(TString("*.") + suffix);
    }
    FileDialog dialog;
    dialog.setMode(FileDialog::SaveFile);
    dialog.setWindowTitle(TString("Save ") + assetTypeName);
    dialog.addFilter(assetTypeName, filters);
    dialog.setDirectory(Editor::project()->contentPath());
    if(dialog.exec()) {
        TString path = dialog.getSelectedFile();
        if(!path.isEmpty()) {
            Url info(path);
            if(info.suffix().isEmpty()) {
                path += TString(".") + suffixes().front();
            }
            saveAsset(path);
        }
    }
}

void AnimationControllerEdit::onObjectsChanged(const TString &property, const Variant &value) {
    EditorGadget *gadget = dynamic_cast<EditorGadget *>(sender());
    if(gadget && m_graphView) {
        TString propertyName;
        Object::ObjectList objects = EditorGadget::objectsForProperty(
                    gadget->selected(), property, propertyName);
        m_graphView->onObjectsChanged(objects, propertyName, value);
    }
}

void AnimationControllerEdit::onGraphUpdated() {
    if(m_stateMachine) {
        m_stateMachine->loadUserData(m_graph->data());
    }
    emitSignal(_SIGNAL(updated()));
}

void AnimationControllerEdit::onVariableChanged() {
    if(m_graphView) {
        m_graphView->selectionChanged();
    }
}

void AnimationControllerEdit::onSelectionChanged() {
    Object::ObjectList objects = selected();
    if(m_addVariableButton) {
        m_addVariableButton->setVisible(!objects.empty() && objects.front() == m_graph);
    }

    if(!objects.empty()) {
        StateLink *link = dynamic_cast<StateLink *>(objects.front());
        if(link) {
            connect(link, _SIGNAL(variableChanged()), this, _SLOT(onVariableChanged()));
        }
        BaseState *state = dynamic_cast<BaseState *>(objects.front());
        if(state && m_animator) {
            m_animator->setState(state->name());
        }
    }
    selectionChanged();
    copyPasteChanged();
}

void AnimationControllerEdit::onAddVariable(Action *action) {
    if(!action) {
        return;
    }
    TString name;
    Variant value;
    if(action->text() == "Boolean") {
        name = "New Bool";
        value = false;
    } else if(action->text() == "Integer") {
        name = "New Int";
        value = 0;
    } else if(action->text() == "Float") {
        name = "New Float";
        value = 0.0f;
    } else {
        return;
    }
    m_undoRedo->push(new AddVariable(name, value, m_graph));
}

void AnimationControllerEdit::onPopupMenuClicked() {
    if(m_addVariableMenu) {
        m_addVariableMenu->show(Vector2());
    }
}

void AnimationControllerEdit::onVariableAction(Action *action) {
    if(!action || m_contextVariable.isEmpty()) {
        return;
    }
    if(action == m_renameVariableAction) {
        renameVariable(m_contextVariable);
    } else if(action == m_deleteVariableAction) {
        deleteVariable(m_contextVariable);
    }
}

void AnimationControllerEdit::onRenameAccepted(const TString &name) {
    if(m_renamePending) {
        m_undoRedo->push(new RenameVariable(m_renamingVariable, name, m_graph));
    }
    m_renamePending = false;
    if(m_renameDialog) {
        m_renameDialog->hide();
    }
}

void AnimationControllerEdit::onRenameClicked() {
    onRenameAccepted(m_renameEdit->text());
}

void AnimationControllerEdit::onRenameCanceled() {
    m_renamePending = false;
    if(m_renameDialog) {
        m_renameDialog->hide();
    }
}

void AnimationControllerEdit::renameVariable(const TString &name) {
    m_renamingVariable = name;
    m_renamePending = true;
    m_renameEdit->setText(name);
    if(m_renameDialog && m_variableMenu && m_renameDialog->show(m_variableMenu, Vector2())) {
        Widget::setFocusWidget(m_renameEdit);
        m_renameEdit->selectAll();
    }
}

void AnimationControllerEdit::deleteVariable(const TString &name) {
    m_undoRedo->push(new RemoveVariable(name, m_graph));
}

void AnimationControllerEdit::onCutAction() {
    if(m_graphView) {
        m_graphView->onCutAction();
    }
}

void AnimationControllerEdit::onCopyAction() {
    if(m_graphView) {
        m_graphView->onCopyAction();
    }
}

void AnimationControllerEdit::onPasteAction() {
    if(m_graphView) {
        m_graphView->onPasteAction();
    }
}

void AnimationControllerEdit::onSelectionDeleted() {
    if(m_graphView) {
        m_graphView->onDeleteAction();
    }
}

bool AnimationControllerEdit::isCopyActionAvailable() const {
    return m_graphView && m_graphView->isCopyActionAvailable();
}

bool AnimationControllerEdit::isPasteActionAvailable() const {
    return m_graphView && m_graphView->isPasteActionAvailable();
}

void AnimationControllerEdit::loadAsset(AssetConverterSettings *settings) {
    if(std::find(m_settings.begin(), m_settings.end(), settings) != m_settings.end()) {
        return;
    }
    m_settings = {settings};
    m_undoRedo->clear();
    if(m_animator) {
        delete m_animator->actor();
    }
    m_animator = nullptr;
    m_armature = nullptr;

    AnimationBuilderSettings *builderSettings =
            static_cast<AnimationBuilderSettings *>(settings);
    Prefab *prefab = Engine::loadResource<Prefab>(builderSettings->previewAsset());
    if(prefab && prefab->actor()) {
        Actor *actor = static_cast<Actor *>(prefab->actor()->clone(m_light->scene()));
        m_armature = actor->getComponent<Armature>();
        if(!m_armature) {
            m_armature = actor->getComponentInChild<Armature>();
        }
        m_animator = actor->getComponent<Animator>();
        if(!m_animator) {
            m_animator = static_cast<Animator *>(actor->addComponent("Animator"));
        }
        if(m_animator) {
            m_animator->setStateMachine(m_stateMachine);
        } else {
            delete actor;
            m_armature = nullptr;
        }
    }
    m_graph->load(settings->source());
}

void AnimationControllerEdit::saveAsset(const TString &path) {
    if(m_settings.empty()) {
        return;
    }
    if(!path.isEmpty() || !m_settings.front()->source().isEmpty()) {
        m_graph->save(path.isEmpty() ? m_settings.front()->source() : path);
        m_undoRedo->setClean();
    }
}

void AnimationControllerEdit::update(const Vector2 &position) {
    AssetEditor::update(position);
    if(m_preview && m_preview->isVisible()) {
        if(m_animator) {
            m_animator->update();
        }
        if(m_armature) {
            m_armature->update();
        }
    }
}
