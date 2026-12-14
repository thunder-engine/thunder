#include "animationedit.h"

#include <engine.h>
#include <file.h>
#include <json.h>
#include <url.h>

#include <resources/animationstatemachine.h>
#include <resources/animationclip.h>
#include <components/actor.h>
#include <components/animator.h>
#include <components/armature.h>
#include <components/component.h>

#include <button.h>
#include <action.h>
#include <frame.h>
#include <layout.h>
#include <label.h>
#include <lineedit.h>
#include <menu.h>
#include <itemviewdelegate.h>
#include <scrollbar.h>
#include <splitter.h>
#include <treeview.h>
#include <timer.h>
#include <widget.h>

#include <algorithm>
#include <iterator>
#include <cerrno>
#include <cstdlib>
#include <limits>
#include <vector>

#include <editor/assetmanager.h>
#include <systems/resourcesystem.h>

#include "animationcontroller.h"
#include "animationsurface.h"
#include "animationtrackmodel.h"
#include "widgets/animationtrackview.h"

namespace {
    const float ToolbarHeight = 28.0f;
    const float PlaybackButtonWidth = 30.0f;
    const float PlaybackButtonHeight = 22.0f;
    const float PlaybackButtonSpacing = 2.0f;
    const float ScrollBarExtent = 16.0f;
}

class AnimationTrackItemDelegate : public ItemViewDelegate {
public:
    void initialize() {
        composeComponent();
    }

    void updateItem(Item &item) const override {
        const AbstractItemModel *model = item.index.model();
        if(!model) {
            return;
        }
        item.depth = model->data(item.index, AnimationTrackModel::DepthRole).toInt();
        item.textColor = model->data(item.index, AnimationTrackModel::UnresolvedRole).toBool() ?
                         Vector4(1.0f, 0.2f, 0.2f, 1.0f) : Vector4(1.0f);
    }
};

class AnimationTreeView : public TreeView {
    A_OBJECT(AnimationTreeView, TreeView, UI)
    A_METHODS(
        A_SIGNAL(AnimationTreeView::trackContextMenuRequested),
        A_SIGNAL(AnimationTreeView::verticalScrollChanged)
    )
    A_NOENUMS()

public:
    void initialize() {
        AnimationTrackItemDelegate *delegate = new AnimationTrackItemDelegate;
        delegate->initialize();
        setDelegate(delegate);
        composeComponent();
    }

    void setTrackModels(AnimationTrackModel *trackModel, AnimationTrackProxyModel *proxyModel) {
        m_trackModel = trackModel;
        m_proxyModel = proxyModel;
    }

    void trackContextMenuRequested(const ModelIndex &index, const Vector2 &position);
    void verticalScrollChanged(int value);

    void onVScrollChanged(int value) override {
        TreeView::onVScrollChanged(value);
        emitSignal(_SIGNAL(verticalScrollChanged(int)), value);
    }

    bool dispatchContextMenuEvent(const Vector2 &position) override {
        if(!isEnabled() || !isVisible() || !isHovered(position)) {
            return false;
        }
        const Vector2 localPosition = mapFromGlobal(position.x, position.y);
        const Vector2 eventPosition(localPosition.x, size().y - localPosition.y);
        const ModelIndex index = modelIndexAtPosition(eventPosition);
        if(index.isValid() && m_trackModel && m_proxyModel &&
           m_trackModel->trackForIndex(m_proxyModel->mapToSource(index)) >= 0) {
            emitSignal(_SIGNAL(trackContextMenuRequested(ModelIndex,Vector2)), index, position);
            return true;
        }
        return TreeView::dispatchContextMenuEvent(position);
    }

private:
    AnimationTrackModel *m_trackModel = nullptr;
    AnimationTrackProxyModel *m_proxyModel = nullptr;
};

AnimationEdit::AnimationEdit() :
        EditorGadget(),
        m_layout(new Layout),
        m_toolbarPanel(new Frame),
        m_toolbarLayout(new Layout),
        m_recordButton(new Button),
        m_beginButton(new Button),
        m_previousButton(new Button),
        m_playButton(new Button),
        m_nextButton(new Button),
        m_endButton(new Button),
        m_clipButton(new Button),
        m_keyModeButton(new Button),
        m_clipMenu(nullptr),
        m_splineButton(new Button),
        m_flatButton(new Button),
        m_breakButton(new Button),
        m_deleteButton(new Button),
        m_timeLabel(new Label),
        m_timeEdit(new LineEdit),
        m_splitter(nullptr),
        m_treePanel(new Widget),
        m_treeLayout(new Layout),
        m_clipControls(new Widget),
        m_clipControlsLayout(new Layout),
        m_treeFooter(new Widget),
        m_treeView(nullptr),
        m_trackModel(new AnimationTrackModel),
        m_proxyModel(new AnimationTrackProxyModel),
        m_propertyMenu(new Menu),
        m_removePropertyAction(nullptr),
        m_surface(new AnimationSurface(this)),
        m_model(new AnimationController()),
        m_animator(nullptr),
        m_row(-1),
        m_ind(-1),
        m_position(0) {

    setName("Animation");
    setIcon(Engine::loadResource<Sprite>(".editor/motion.png/Animation"));

    m_toolbarPanel->setParent(this);
    m_toolbarPanel->setSize(Vector2(0.0f, ToolbarHeight));
    m_toolbarPanel->setHorizontalPolicy(Widget::Expanding);
    m_toolbarPanel->setVerticalPolicy(Widget::Fixed);
    m_toolbarPanel->setBackgroundColor(Vector4(0.25f, 0.25f, 0.25f, 1.0f));

    m_toolbarLayout->setOrientation(Widget::Horizontal);
    m_toolbarLayout->setSpacing(4);
    m_toolbarLayout->setCrossAlignment(Layout::CrossCenter);
    m_toolbarPanel->setLayout(m_toolbarLayout);

    m_splitter = Widget::createWidget<Splitter>("AnimationSplitter", this);
    m_splitter->setOrientation(Widget::Horizontal);
    m_splitter->setHorizontalPolicy(Widget::Expanding);
    m_splitter->setVerticalPolicy(Widget::Expanding);

    m_treePanel->setName("AnimatedObjectsPanel");
    m_treePanel->setParent(m_splitter);
    m_treePanel->setSize(Vector2(240.0f, 0.0f));
    m_treePanel->setHorizontalPolicy(Widget::Preferred);
    m_treePanel->setVerticalPolicy(Widget::Expanding);
    m_treeLayout->setOrientation(Widget::Vertical);
    m_treeLayout->setSpacing(0);
    m_treePanel->setLayout(m_treeLayout);

    m_clipControls->setName("AnimationClipControls");
    m_clipControls->setParent(m_treePanel);
    m_clipControls->setSize(Vector2(0.0f, AnimationTrackView::TrackHeight));
    m_clipControls->setHorizontalPolicy(Widget::Expanding);
    m_clipControls->setVerticalPolicy(Widget::Fixed);
    m_clipControlsLayout->setOrientation(Widget::Horizontal);
    m_clipControlsLayout->setSpacing(4);
    m_clipControls->setLayout(m_clipControlsLayout);
    m_treeLayout->insertWidget(0, m_clipControls);

    m_clipButton->setParent(m_clipControls);
    m_clipButton->setSize(Vector2(0.0f, AnimationTrackView::TrackHeight));
    m_clipButton->setHorizontalPolicy(Widget::Expanding);
    m_clipButton->setVerticalPolicy(Widget::Fixed);
    m_clipControlsLayout->insertWidget(0, m_clipButton);
    Object::connect(m_clipButton, _SIGNAL(clicked()), this, _SLOT(showClipMenu()));

    m_keyModeButton->setParent(m_clipControls);
    m_keyModeButton->setSize(Vector2(38.0f, AnimationTrackView::TrackHeight));
    m_keyModeButton->setHorizontalPolicy(Widget::Fixed);
    m_keyModeButton->setVerticalPolicy(Widget::Fixed);
    m_keyModeButton->setText("Key");
    m_keyModeButton->setCheckable(true);
    m_clipControlsLayout->insertWidget(1, m_keyModeButton);
    Object::connect(m_keyModeButton, _SIGNAL(clicked()), this,
                    _SLOT(toggleKeyCreationMode()));

    AnimationTreeView *treeView = new AnimationTreeView;
    treeView->setName("AnimatedObjects");
    treeView->setParent(m_treePanel);
    treeView->initialize();
    m_treeView = treeView;
    if(ScrollBar *horizontalScrollBar = treeView->horizontalScrollBar()) {
        treeView->setHorizontalScrollBar(nullptr);
        horizontalScrollBar->setEnabled(false);
        horizontalScrollBar->setVisible(false);
    }
    m_proxyModel->setSourceModel(m_trackModel);
    m_proxyModel->setSortRole(AnimationTrackModel::SortRole);
    m_proxyModel->sort(0);
    m_treeView->setTrackModels(m_trackModel, m_proxyModel);
    m_treeView->setHorizontalPolicy(Widget::Expanding);
    m_treeView->setVerticalPolicy(Widget::Expanding);
    m_treeView->setRowHeight(AnimationTrackView::TrackHeight);
    m_treeView->setIndentation(16);
    m_treeView->setModel(m_proxyModel);
    m_treeView->setSelectionMode(AbstractItemView::SingleSelection);
    Object::connect(m_treeView, _SIGNAL(selectionChanged()), this,
                    _SLOT(onTrackListSelectionChanged()));
    Object::connect(m_treeView, _SIGNAL(trackContextMenuRequested(ModelIndex,Vector2)), this,
                    _SLOT(onTreeContextMenuRequested(ModelIndex,Vector2)));
    Object::connect(m_treeView, _SIGNAL(verticalScrollChanged(int)), this,
                    _SLOT(onTimelineVerticalScrollChanged(int)));

    m_treeFooter->setName("AnimatedObjectsFooter");
    m_treeFooter->setParent(m_treePanel);
    m_treeFooter->setSize(Vector2(0.0f, ScrollBarExtent));
    m_treeFooter->setVerticalPolicy(Widget::Fixed);
    m_treeFooter->setVisible(false);

    m_surface->setParent(m_splitter);
    m_surface->setHorizontalPolicy(Widget::Expanding);
    m_surface->setVerticalPolicy(Widget::Expanding);
    m_splitter->addWidget(m_treePanel);
    m_splitter->addWidget(m_surface);
    m_splitter->setInitialShare(0.35f);

    m_layout->setOrientation(Widget::Vertical);
    setLayout(m_layout);

    m_recordButton->setParent(m_toolbarPanel);
    m_beginButton->setParent(m_toolbarPanel);
    m_previousButton->setParent(m_toolbarPanel);
    m_playButton->setParent(m_toolbarPanel);
    m_nextButton->setParent(m_toolbarPanel);
    m_endButton->setParent(m_toolbarPanel);

    Button *playbackButtons[] = {
        m_recordButton, m_beginButton, m_previousButton, m_playButton, m_nextButton, m_endButton
    };
    for(Button *button : playbackButtons) {
        button->setSize(Vector2(PlaybackButtonWidth, PlaybackButtonHeight));
        button->setHorizontalPolicy(Widget::Fixed);
        button->setVerticalPolicy(Widget::Fixed);
    }

    m_splineButton->setParent(m_toolbarPanel);
    m_splineButton->setText("Curve");
    m_splineButton->setSize(Vector2(PlaybackButtonWidth, PlaybackButtonHeight));

    m_flatButton->setParent(m_toolbarPanel);
    m_flatButton->setText("Flat");
    m_flatButton->setSize(Vector2(PlaybackButtonWidth, PlaybackButtonHeight));

    m_breakButton->setParent(m_toolbarPanel);
    m_breakButton->setText("Break");
    m_breakButton->setEnabled(false);
    m_breakButton->setSize(Vector2(PlaybackButtonWidth, PlaybackButtonHeight));

    m_deleteButton->setParent(m_toolbarPanel);
    m_deleteButton->setText("Delete");
    m_deleteButton->setSize(Vector2(PlaybackButtonWidth, PlaybackButtonHeight));

    m_timeLabel->setParent(m_toolbarPanel);
    m_timeLabel->setText("Time");
    m_timeLabel->setSize(Vector2(50.0f, PlaybackButtonHeight));

    m_timeEdit->setParent(m_toolbarPanel);
    m_timeEdit->setPlaceholderText("ms");
    m_timeEdit->setSize(Vector2(100.0f, PlaybackButtonHeight));

    m_recordButton->setIcon(Engine::loadResource<Sprite>(".editor/motion.png/Record"));
    m_recordButton->setCheckable(true);

    m_playButton->setIcon(Engine::loadResource<Sprite>(".editor/motion.png/Play"));
    m_nextButton->setIcon(Engine::loadResource<Sprite>(".editor/motion.png/Next"));
    m_endButton->setIcon(Engine::loadResource<Sprite>(".editor/motion.png/End"));
    m_beginButton->setIcon(Engine::loadResource<Sprite>(".editor/motion.png/End"));
    m_beginButton->setIconRotation(180.0f);
    m_previousButton->setIcon(Engine::loadResource<Sprite>(".editor/motion.png/Next"));
    m_previousButton->setIconRotation(180.0f);

    m_playButton->setCheckable(true);
    m_splineButton->setEnabled(false);

    Object::connect(m_recordButton, _SIGNAL(clicked()), this, _SLOT(toggleRecord()));
    Object::connect(m_beginButton, _SIGNAL(clicked()), this, _SLOT(goToBegin()));
    Object::connect(m_previousButton, _SIGNAL(clicked()), this, _SLOT(goToPrevious()));
    Object::connect(m_playButton, _SIGNAL(clicked()), this, _SLOT(togglePlayback()));
    Object::connect(m_nextButton, _SIGNAL(clicked()), this, _SLOT(goToNext()));
    Object::connect(m_endButton, _SIGNAL(clicked()), this, _SLOT(goToEnd()));
    Object::connect(m_flatButton, _SIGNAL(clicked()), this, _SLOT(flattenSelectedKey()));
    Object::connect(m_deleteButton, _SIGNAL(clicked()), this, _SLOT(deleteSelectedKey()));
    Object::connect(m_timeEdit, _SIGNAL(editingFinished()), this, _SLOT(onTimeEdited()));

    m_model->setParent(this);
    Object::connect(m_model, _SIGNAL(updated()), this, _SLOT(onModelUpdated()));

    m_propertyMenu->setParent(this);
    m_removePropertyAction = m_propertyMenu->addAction("Remove Property");
    Object::connect(m_propertyMenu, _SIGNAL(triggered(int)), this,
                    _SLOT(onRemoveSelectedProperty(int)));

    setClipOptions();
    refreshTimeline();
}

AnimationEdit::~AnimationEdit() {
    saveClip();
    delete m_proxyModel;
    m_proxyModel = nullptr;
    delete m_trackModel;
    m_trackModel = nullptr;
}

Object::ObjectList AnimationEdit::selected() {
    return m_selectedObjects;
}

void AnimationEdit::setCurrentEditor(AssetEditor *editor) {
    EditorGadget::setCurrentEditor(editor);
    m_model->setUndoStack(editor ? editor->undoRedo() : nullptr);
}

void AnimationEdit::saveClip() {
    AnimationClip *clip = m_model->clip();
    if(clip) {
        File file(Editor::assets()->uuidToPath(Engine::reference(clip)));
        if(file.open(File::Write)) {
            VariantMap data = ResourceSystem::saveResourceData(clip);
            file.write(Json::save(data["Tracks"], 0));
            file.close();
        }
    }
}

Animator *AnimationEdit::findAnimator(Object *object) {
    Object::ObjectList visited;
    while(object && std::find(visited.begin(), visited.end(), object) == visited.end()) {
        visited.push_back(object);
        if(Animator *result = object->findChild<Animator *>(false)) {
            return result;
        }
        object = object->parent();
    }
    return nullptr;
}

void AnimationEdit::onUpdated() {
    onSelectionChanged();
}

void AnimationEdit::onSelectionChanged() {
    if(m_syncingTreeSelection) {
        return;
    }
    m_playing = false;
    Animator *result = nullptr;
    if(m_currentEditor) {
        const Object::ObjectList selected = m_currentEditor->selected();
        Actor *animatorActor = m_animator ? m_animator->actor() : nullptr;
        if(animatorActor) {
            for(Object *object : selected) {
                Actor *actor = dynamic_cast<Actor *>(object);
                if(Component *component = dynamic_cast<Component *>(object)) {
                    actor = component->actor();
                }
                Object::ObjectList visited;
                for(Object *parent = actor;
                    parent && std::find(visited.begin(), visited.end(), parent) == visited.end();
                    parent = parent->parent()) {
                    visited.push_back(parent);
                    if(parent == animatorActor) {
                        result = m_animator;
                        break;
                    }
                }
                if(result) {
                    break;
                }
            }
        }
        for(Object *object : selected) {
            if(result) {
                break;
            }
            result = findAnimator(object);
            if(result) {
                break;
            }
        }
    }
    setAnimator(result);
    refreshTimeline();
}

void AnimationEdit::updateClips() {
    m_clips.clear();
    if(m_animator) {
        AnimationStateMachine *stateMachine = m_animator->stateMachine();
        if(stateMachine) {
            for(AnimationState *state : stateMachine->states()) {
                AnimationClip *clip = state ? state->m_clip : nullptr;
                if(!clip) {
                    continue;
                }
                const bool alreadyListed = std::any_of(
                            m_clips.begin(), m_clips.end(),
                            [clip](const std::map<TString, AnimationClip *>::value_type &entry) {
                    return entry.second == clip;
                });
                if(alreadyListed) {
                    continue;
                }

                TString clipName;
                if(Editor::assets()) {
                    const TString path = Editor::assets()->uuidToPath(Engine::reference(clip));
                    if(!path.isEmpty()) {
                        clipName = Url(path).baseName();
                    }
                }
                if(clipName.isEmpty()) {
                    clipName = clip->name();
                }
                m_clips[clipName] = clip;
            }
            if(!m_clips.empty()) {
                setClipOptions();
                onClipChanged(m_clips.begin()->first);
                return;
            }
        }
        m_currentClip.clear();
        m_model->setClip(nullptr);
        m_model->setRoot(nullptr);
        m_animator->setClip(nullptr);
    } else {
        m_currentClip.clear();
        m_model->setClip(nullptr);
        m_model->setRoot(nullptr);
    }
    setClipOptions();
    m_row = -1;
    m_ind = -1;
    refreshTimeline();
}

void AnimationEdit::setPosition(uint32_t position) {
    m_position = position;
    m_timeEdit->setText(TString::number(static_cast<int>(m_position)));
    if(m_animator) {
        AnimationClip *clip = m_model->clip();
        if(clip) {
            const int duration = MAX(clip->duration(), 1);
            m_animator->setClip(clip, static_cast<float>(position) / static_cast<float>(duration));
        }
    }
    for(Armature *armature : m_armatures) {
        armature->update();
    }
    m_surface->setPosition(m_position);
}

void AnimationEdit::update(const Vector2 &position) {
    EditorGadget::update(position);
    if(m_playing) {
        m_playbackElapsed += Timer::deltaTime();
        const float playbackStep = 0.016f;
        while(m_playing && m_playbackElapsed >= playbackStep) {
            m_playbackElapsed -= playbackStep;
            advancePlayback();
        }
    } else {
        m_playbackElapsed = 0.0f;
    }
}

void AnimationEdit::setAnimator(Animator *animator) {
    if(m_animator == animator) {
        return;
    }
    saveClip();
    m_animator = animator;
    m_armatures.clear();
    if(m_animator && m_animator->actor()) {
        for(Object *component : m_animator->actor()->componentsInChild("Armature")) {
            m_armatures.push_back(static_cast<Armature *>(component));
        }
    }
    updateClips();
}

void AnimationEdit::onObjectsChanged(const TString &property, Variant value) {
    A_UNUSED(value);
    if(!m_currentEditor) {
        return;
    }

    TString propertyName;
    const Object::ObjectList selectedObjects = m_currentEditor->selected();
    const Object::ObjectList objects =
            EditorGadget::objectsForProperty(selectedObjects, property, propertyName);
    if(propertyName == "stateMachine") {
        Animator *changedAnimator = nullptr;
        for(Object *object : selectedObjects) {
            changedAnimator = dynamic_cast<Animator *>(object);
            if(!changedAnimator) {
                changedAnimator = findAnimator(object);
            }
            if(changedAnimator) {
                break;
            }
        }
        if(changedAnimator && changedAnimator != m_animator) {
            setAnimator(changedAnimator);
        } else {
            updateClips();
        }
        return;
    }

    for(Object *object : objects) {
        if(object == m_animator) {
            updateClips();
        } else if(m_recording && m_animator && !m_model->isReadOnly() && !property.isEmpty()) {
            AnimationClip *clip = m_model->clip();
            if(clip) {
                m_model->propertyUpdated(object, pathTo(m_animator->actor(), object).data(),
                                         propertyName.data(), position());
            }
        }
    }
}

void AnimationEdit::onModelUpdated() {
    refreshTimeline();
    if(m_animator && m_model->clip()) {
        setPosition(m_position);
    }
}

void AnimationEdit::advancePlayback() {
    AnimationClip *clip = m_model->clip();
    if(clip) {
        const uint32_t next = m_position + 60;
        setPosition(next);
        if(next >= static_cast<uint32_t>(clip->duration())) {
            goToBegin();
        }
    }
}

void AnimationEdit::togglePlayback() {
    m_playing = !m_playing && (m_model->clip() != nullptr);
    if(!m_playing) {
        m_playbackElapsed = 0.0f;
    }
    refreshTimeline();
}

void AnimationEdit::goToBegin() {
    setPosition(0);
}

void AnimationEdit::goToEnd() {
    if(m_model->clip()) {
        setPosition(m_model->clip()->duration());
    }
}

void AnimationEdit::goToPrevious() {
    setPosition(m_model->findNear(position(), true));
}

void AnimationEdit::goToNext() {
    setPosition(m_model->findNear(position()));
}

void AnimationEdit::cycleClip() {
    if(m_clips.empty()) {
        return;
    }
    auto it = m_clips.find(m_currentClip);
    if(it == m_clips.end() || ++it == m_clips.end()) {
        it = m_clips.begin();
    }
    onClipChanged(it->first);
}

void AnimationEdit::setClipOptions() {
    if(m_clipMenu) {
        delete m_clipMenu;
        m_clipMenu = nullptr;
    }

    if(!m_clips.empty()) {
        m_clipMenu = Widget::createWidget<Menu>("TimelineClipMenu", m_clipButton);
        m_clipButton->setSubWidget(m_clipMenu);
        for(const auto &clip : m_clips) {
            m_clipMenu->addAction(clip.first);
        }
        Object::connect(m_clipMenu, _SIGNAL(triggered(int)), this, _SLOT(onClipMenuTriggered(int)));
    }
    m_clipButton->setEnabled(!m_clips.empty());
    m_clipButton->setText(m_currentClip);
    refreshToolbar();
}

void AnimationEdit::refreshToolbar() {
    const bool animatorAvailable = hasAnimator();
    const bool hasClip = m_model && m_model->clip();
    m_recordButton->setChecked(m_recording);
    m_playButton->setChecked(m_playing);
    m_keyModeButton->setChecked(m_keyCreationMode);
    m_recordButton->setEnabled(animatorAvailable);
    m_beginButton->setEnabled(animatorAvailable);
    m_previousButton->setEnabled(animatorAvailable);
    m_playButton->setEnabled(animatorAvailable);
    m_nextButton->setEnabled(animatorAvailable);
    m_endButton->setEnabled(animatorAvailable);
    m_keyModeButton->setEnabled(hasClip && !m_model->isReadOnly());
    const bool hasKey = hasClip && m_model->key(m_row, m_ind);
    const bool editableKey = hasKey && !m_model->isReadOnly();
    m_flatButton->setEnabled(editableKey);
    m_deleteButton->setEnabled(editableKey);
    m_timeEdit->setEnabled(editableKey);
    updateSelectedKeyTime();
}

void AnimationEdit::updateSelectedKeyTime() {
    if(m_model && m_model->clip() && m_row >= 0 && m_ind >= 0) {
        AnimationCurve::KeyFrame *key = m_model->key(m_row, m_ind);
        if(key) {
            const AnimationTrack &track = m_model->clip()->tracks().at(m_row);
            m_timeEdit->setText(TString::number(static_cast<int>(
                                    key->m_position * track.duration())));
            return;
        }
    }
    m_timeEdit->setText("");
}

void AnimationEdit::toggleRecord() {
    m_recording = !m_recording;
    refreshTimeline();
}

void AnimationEdit::toggleKeyCreationMode() {
    m_keyCreationMode = !m_keyCreationMode;
    m_keyModeButton->setChecked(m_keyCreationMode);
}

void AnimationEdit::flattenSelectedKey() {
    if(!m_model->clip()) {
        return;
    }
    AnimationCurve::KeyFrame *key = m_model->key(m_row, m_ind);
    if(!m_currentEditor || !key || m_model->isReadOnly()) {
        return;
    }
    for(size_t component = 0; component < key->m_value.size(); ++component) {
        m_model->commitKey(m_row, m_ind, key->m_value[component], key->m_value[component],
                           key->m_value[component], static_cast<uint32_t>(key->m_position *
                           m_model->clip()->tracks().at(m_row).duration()));
    }
}

void AnimationEdit::deleteSelectedKey() {
    if(!m_currentEditor || m_row < 0 || m_ind < 0 || m_model->isReadOnly() || !m_model->clip()) {
        return;
    }
    AnimationTracks tracks = m_model->clip()->tracks();
    AnimationCurve &curve = tracks.at(m_row).curve();
    if(static_cast<size_t>(m_ind) < curve.m_keys.size()) {
        curve.m_keys.erase(curve.m_keys.begin() + m_ind);
        m_ind = -1;
        undoRedo()->push(new UndoUpdateItems(tracks, m_model, "Delete Keyframe"));
        refreshTimeline();
    }
}

void AnimationEdit::showClipMenu() {
    if(m_clipMenu) {
        m_clipMenu->show(Vector2());
    }
}

void AnimationEdit::onClipMenuTriggered(int index) {
    if(index < 0 || static_cast<size_t>(index) >= m_clips.size()) {
        return;
    }
    auto clip = m_clips.begin();
    std::advance(clip, index);
    onClipChanged(clip->first);
}

void AnimationEdit::onTimeEdited() {
    if(!m_currentEditor || !m_model->clip() || m_model->isReadOnly() ||
       m_row < 0 || m_ind < 0) {
        return;
    }
    AnimationCurve::KeyFrame *key = m_model->key(m_row, m_ind);
    if(!key || key->m_value.empty() || key->m_leftTangent.empty() ||
       key->m_rightTangent.empty()) {
        return;
    }

    const TString input = m_timeEdit->text();
    const std::string value = input.toStdString();
    if(value.empty()) {
        updateSelectedKeyTime();
        return;
    }
    for(char character : value) {
        if(character < '0' || character > '9') {
            updateSelectedKeyTime();
            return;
        }
    }
    char *end = nullptr;
    errno = 0;
    const unsigned long parsed = std::strtoul(value.c_str(), &end, 10);
    if(errno == ERANGE || end == value.c_str() || *end != '\0' ||
       parsed > std::numeric_limits<uint32_t>::max()) {
        updateSelectedKeyTime();
        return;
    }

    const uint32_t time = static_cast<uint32_t>(parsed);
    m_model->commitKey(m_row, m_ind, key->m_value.front(), key->m_leftTangent.front(),
                       key->m_rightTangent.front(), time);
    setPosition(time);
}

void AnimationEdit::onRemoveSelectedProperty(int index) {
    A_UNUSED(index);
    if(!m_currentEditor || !m_model->clip() || m_model->isReadOnly() || m_row < 0 ||
       static_cast<size_t>(m_row) >= m_model->clip()->tracks().size()) {
        return;
    }
    m_model->removeItems(std::list<int>(1, m_row));
    m_selectedObjects.clear();
    m_row = -1;
    m_ind = -1;
    refreshTimeline();
}

void AnimationEdit::onTrackListSelectionChanged() {
    if(!m_settingTreeSelection) {
        std::list<int> rows;
        const std::list<ModelIndex> selected = m_treeView->selectedIndexes();
        for(const ModelIndex &index : selected) {
            const int track = m_trackModel->trackForIndex(m_proxyModel->mapToSource(index));
            if(track >= 0) {
                rows.push_back(track);
            }
        }
        if(!rows.empty()) {
            selectRows(rows);
        } else if(!selected.empty()) {
            Actor *actor = m_trackModel->actorForIndex(
                        m_proxyModel->mapToSource(selected.front()));
            if(actor) {
                m_selectedObjects.assign(1, actor);
                m_syncingTreeSelection = true;
                EditorGadget::objectsSelected(false);
                m_syncingTreeSelection = false;
            }
        }
    }
}

void AnimationEdit::onTreeContextMenuRequested(const ModelIndex &index,
                                               const Vector2 &position) {
    const int row = m_trackModel->trackForIndex(m_proxyModel->mapToSource(index));
    if(row < 0 || !m_model || !m_model->clip()) {
        return;
    }
    selectRows(std::list<int>(1, row));
    const Vector2 localPosition = mapFromGlobal(position.x, position.y);
    m_propertyMenu->show(Vector2(localPosition.x, size().y - localPosition.y));
}

void AnimationEdit::onTimelineSizeChanged() {
    m_surface->refresh();
    m_treeFooter->setVisible(m_surface->isHorizontalScrollBarVisible());
}

void AnimationEdit::onTimelineVerticalScrollChanged(int value) {
    if(m_syncingTimelineScroll) {
        return;
    }
    m_syncingTimelineScroll = true;
    if(m_treeView->verticalScrollBar()) {
        m_treeView->verticalScrollBar()->setValue(value);
    }
    m_surface->syncVerticalScroll(value);
    m_syncingTimelineScroll = false;
}

void AnimationEdit::onTimelineHorizontalScrollChanged(int value) {
    m_surface->syncHorizontalScroll(value);
}

void AnimationEdit::insertKey(int row, float position) {
    if(m_currentEditor && !m_model->isReadOnly() && m_model->clip() && row >= 0 &&
       static_cast<size_t>(row) < m_model->clip()->tracks().size()) {
        undoRedo()->push(new UndoInsertKey(row, position, m_model, "Insert Keyframe"));
    }
}

void AnimationEdit::moveKey(int row, int index, float position, const AnimationTracks &originalTracks) {
    if(!m_currentEditor || !m_model->clip() || m_model->isReadOnly() || row < 0 || index < 0 ||
       static_cast<size_t>(row) >= originalTracks.size()) {
        return;
    }
    AnimationTracks tracks = m_model->clip()->tracks();
    AnimationTrack &track = tracks[row];
    if(static_cast<size_t>(index) >= track.curve().m_keys.size()) {
        return;
    }
    track.curve().m_keys[index].m_position = position;
    track.fixCurves();
    m_model->clip()->tracks() = originalTracks;
    undoRedo()->push(new UndoUpdateItems(tracks, m_model, "Set Keyframe Time"));
}

void AnimationEdit::selectKey(int row, int index) {
    m_row = row;
    m_ind = index;
    refreshTimeline();
}

void AnimationEdit::selectRows(const std::list<int> &rows) {
    m_selectedObjects.clear();
    m_row = rows.empty() ? -1 : rows.front();
    m_ind = -1;
    if(m_animator && m_model->clip()) {
        const AnimationTracks &tracks = m_model->clip()->tracks();
        for(int row : rows) {
            if(row < 0 || static_cast<size_t>(row) >= tracks.size()) {
                continue;
            }
            Object *object = m_animator->actor()->find(tracks[row].path());
            Actor *actor = dynamic_cast<Actor *>(object);
            if(Component *component = dynamic_cast<Component *>(object)) {
                actor = component->actor();
            }
            if(actor && std::find(m_selectedObjects.begin(), m_selectedObjects.end(), actor) ==
               m_selectedObjects.end()) {
                m_selectedObjects.push_back(actor);
            }
        }
    }
    if(rows.empty() || !m_selectedObjects.empty()) {
        m_syncingTreeSelection = true;
        EditorGadget::objectsSelected(false);
        m_syncingTreeSelection = false;
    }
    refreshTimeline();
}

void AnimationEdit::refreshTimeline() {
    m_surface->setModel(m_model);
    AnimationClip *clip = m_model ? m_model->clip() : nullptr;
    if(m_treeClip != clip) {
        m_treeClip = clip;
        if(m_treeView->verticalScrollBar()) {
            m_treeView->verticalScrollBar()->setValue(0);
        }
    }
    const AnimationTracks *tracks = clip ? &clip->tracks() : nullptr;
    m_trackModel->setTracks(tracks, m_model ? m_model->root() : nullptr);
    m_treeView->refresh();

    std::vector<int> trackOrder;
    if(tracks) {
        std::vector<bool> visited(tracks->size(), false);
        const int rowCount = m_proxyModel->rowCount();
        for(int row = 0; row < rowCount; ++row) {
            const ModelIndex proxyIndex = m_proxyModel->index(row, 0);
            const int track = m_trackModel->trackForIndex(m_proxyModel->mapToSource(proxyIndex));
            if(track >= 0 && static_cast<size_t>(track) < visited.size() && !visited[track]) {
                trackOrder.push_back(track);
                visited[track] = true;
            }
        }
        for(size_t track = 0; track < visited.size(); ++track) {
            if(!visited[track]) {
                trackOrder.push_back(static_cast<int>(track));
            }
        }
    }
    m_surface->setTrackOrder(trackOrder);
    m_surface->setPosition(m_position);
    m_surface->setSelection(m_row, m_ind);
    std::list<ModelIndex> selected;
    const ModelIndex index = m_trackModel->indexForTrack(m_row);
    if(index.isValid()) {
        const ModelIndex proxyIndex = m_proxyModel->mapFromSource(index);
        if(proxyIndex.isValid()) {
            m_treeView->expandToIndex(proxyIndex);
            m_treeView->scrollToIndex(proxyIndex);
            selected.push_back(proxyIndex);
        }
    }
    m_settingTreeSelection = true;
    m_treeView->setSelectedIndexes(selected);
    m_settingTreeSelection = false;
    m_removePropertyAction->setEnabled(clip && !m_model->isReadOnly());
    refreshToolbar();
    m_surface->refresh();
    m_treeFooter->setVisible(m_surface->isHorizontalScrollBarVisible());
}

uint32_t AnimationEdit::position() const {
    return m_position;
}

TString AnimationEdit::pathTo(Object *src, Object *dst) {
    TString result;
    if(src != dst && dst) {
        TString parent = pathTo(src, dst->parent());
        if(!parent.isEmpty()) {
            result += parent + "/";
        }
        result += dst->name();
    }
    return result;
}

void AnimationEdit::onClipChanged(const TString &clip) {
    m_currentClip = clip;
    m_position = 0;
    m_row = -1;
    m_ind = -1;
    m_surface->resetTrackScroll();
    auto it = m_clips.find(m_currentClip);
    if(m_animator && it != m_clips.end()) {
        m_model->setClip(it->second);
        m_model->setRoot(m_animator->actor());
        m_animator->setClip(it->second, 0.0f);
    }
    if(m_clipButton) {
        m_clipButton->setText(m_currentClip);
    }
    refreshTimeline();
}
