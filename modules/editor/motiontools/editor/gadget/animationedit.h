#ifndef ANIMATIONEDIT_H
#define ANIMATIONEDIT_H

#include <editor/editorgadget.h>
#include <editor/asseteditor.h>
#include <editor/undostack.h>
#include <animationcurve.h>
#include <resources/animationclip.h>
#include <modelindex.h>

#include <map>
#include <list>

class Animator;
class Armature;
class Action;
class Button;
class Frame;
class Layout;
class Label;
class LineEdit;
class Menu;
class Splitter;
class AnimationController;
class AnimationSurface;
class AnimationTreeView;
class AnimationTrackModel;
class AnimationTrackProxyModel;
class AssetEditor;
class Widget;

class AnimationEdit : public EditorGadget {
    A_OBJECT(AnimationEdit, EditorGadget, Editor)
    A_METHODS(
        A_SLOT(AnimationEdit::onUpdated),
        A_SLOT(AnimationEdit::onSelectionChanged),
        A_SLOT(AnimationEdit::onObjectsChanged),
        A_SLOT(AnimationEdit::onModelUpdated),
        A_SLOT(AnimationEdit::toggleRecord),
        A_SLOT(AnimationEdit::toggleKeyCreationMode),
        A_SLOT(AnimationEdit::goToBegin),
        A_SLOT(AnimationEdit::goToPrevious),
        A_SLOT(AnimationEdit::togglePlayback),
        A_SLOT(AnimationEdit::goToNext),
        A_SLOT(AnimationEdit::goToEnd),
        A_SLOT(AnimationEdit::flattenSelectedKey),
        A_SLOT(AnimationEdit::deleteSelectedKey),
        A_SLOT(AnimationEdit::showClipMenu),
        A_SLOT(AnimationEdit::onClipMenuTriggered),
        A_SLOT(AnimationEdit::onTimeEdited),
        A_SLOT(AnimationEdit::onRemoveSelectedProperty),
        A_SLOT(AnimationEdit::onTrackListSelectionChanged),
        A_SLOT(AnimationEdit::onTreeContextMenuRequested),
        A_SLOT(AnimationEdit::onTimelineSizeChanged),
        A_SLOT(AnimationEdit::onTimelineVerticalScrollChanged),
        A_SLOT(AnimationEdit::onTimelineHorizontalScrollChanged)
    )
    A_NOENUMS()

public:
    AnimationEdit();
    ~AnimationEdit() override;

    UndoStack *undoRedo() const { return m_currentEditor->undoRedo(); }
    Object::ObjectList selected() override;
    void setCurrentEditor(AssetEditor *editor) override;
    bool hasAnimator() const { return m_animator != nullptr; }
    TString currentClipName() const { return m_currentClip; }
    bool isPlaying() const { return m_playing; }
    bool isKeyCreationMode() const { return m_keyCreationMode; }

    void setPosition(uint32_t position);
    void update(const Vector2 &position) override;
    void togglePlayback();
    void advancePlayback();
    void goToBegin();
    void goToEnd();
    void goToPrevious();
    void goToNext();
    void cycleClip();
    void toggleRecord();
    void toggleKeyCreationMode();
    void flattenSelectedKey();
    void deleteSelectedKey();
    void showClipMenu();
    void onClipMenuTriggered(int index);
    void onTimeEdited();
    void onRemoveSelectedProperty(int index);
    void onTreeContextMenuRequested(const ModelIndex &index, const Vector2 &position);
    void onTimelineSizeChanged();
    void onTimelineVerticalScrollChanged(int value);
    void onTimelineHorizontalScrollChanged(int value);
    void insertKey(int row, float position);
    void moveKey(int row, int index, float position, const AnimationTracks &originalTracks);
    void selectKey(int row, int index);
    void selectRows(const std::list<int> &rows);
    void refreshTimeline();

public:
    void onUpdated() override;
    void onSelectionChanged() override;
    void onObjectsChanged(const TString &property, Variant value) override;

private:
    void onModelUpdated();
    void onTrackListSelectionChanged();
    void setClipOptions();
    void refreshToolbar();
    void updateSelectedKeyTime();

    void saveClip();
    Animator *findAnimator(Object *object);
    void setAnimator(Animator *animator);
    TString pathTo(Object *src, Object *dst);
    void updateClips();
    void onClipChanged(const TString &clip);
    uint32_t position() const;

private:
    std::map<TString, AnimationClip *> m_clips;
    std::list<Armature *> m_armatures;
    Object::ObjectList m_selectedObjects;
    TString m_currentClip;

    Layout *m_layout;
    Frame *m_toolbarPanel;
    Layout *m_toolbarLayout;
    Button *m_recordButton;
    Button *m_beginButton;
    Button *m_previousButton;
    Button *m_playButton;
    Button *m_nextButton;
    Button *m_endButton;
    Button *m_clipButton;
    Button *m_keyModeButton;
    Menu *m_clipMenu;
    Button *m_splineButton;
    Button *m_flatButton;
    Button *m_breakButton;
    Button *m_deleteButton;
    Label *m_timeLabel;
    LineEdit *m_timeEdit;
    Splitter *m_splitter;
    Widget *m_treePanel;
    Layout *m_treeLayout;
    Widget *m_clipControls;
    Layout *m_clipControlsLayout;
    Widget *m_treeFooter;
    AnimationTreeView *m_treeView;
    AnimationTrackModel *m_trackModel;
    AnimationTrackProxyModel *m_proxyModel;
    Menu *m_propertyMenu;
    Action *m_removePropertyAction;
    AnimationSurface *m_surface;
    AnimationController *m_model;
    Animator *m_animator;
    AnimationClip *m_treeClip = nullptr;

    int32_t m_row;
    int32_t m_ind;
    uint32_t m_position;

    bool m_recording = false;
    bool m_keyCreationMode = false;
    bool m_playing = false;
    bool m_syncingTreeSelection = false;
    bool m_settingTreeSelection = false;
    bool m_syncingTimelineScroll = false;
    float m_playbackElapsed = 0.0f;

};

#endif // ANIMATIONEDIT_H
