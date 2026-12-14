#ifndef ANIMATIONCONTROLLEREDIT_H
#define ANIMATIONCONTROLLEREDIT_H

#include <editor/asseteditor.h>
#include <viewport/viewport.h>
#include <graph/graphview.h>

class AnimationControllerBuilder;
class AnimationControllerGraph;
class AnimationStateMachine;
class Action;
class Animator;
class Armature;
class Button;
class Dialog;
class LineEdit;
class Menu;
class Splitter;

class AnimationControllerEdit : public AssetEditor {
    A_OBJECT(AnimationControllerEdit, AssetEditor, Editor)
    A_METHODS(
        A_SLOT(AnimationControllerEdit::onGraphUpdated),
        A_SLOT(AnimationControllerEdit::onVariableChanged),
        A_SLOT(AnimationControllerEdit::onSelectionChanged),
        A_SLOT(AnimationControllerEdit::onAddVariable),
        A_SLOT(AnimationControllerEdit::onVariableAction),
        A_SLOT(AnimationControllerEdit::onRenameClicked),
        A_SLOT(AnimationControllerEdit::onRenameCanceled),
        A_SLOT(AnimationControllerEdit::onRenameAccepted),
        A_SLOT(AnimationControllerEdit::onPopupMenuClicked)
    )
    A_NOENUMS()
    A_NOPROPERTIES()

public:
    AnimationControllerEdit();
    ~AnimationControllerEdit() override;

    void update(const Vector2 &position) override;

    Widget *propertiesWidget() override;
    Menu *propertyContextMenu(Object *object, const TString &property) override;
    Object::ObjectList selected() const override;
    StringList suffixes() const override;
    TString assetType() const override;

    void onActivated() override;
    void onSave() override;
    void onSaveAs() override;
    void onObjectsChanged(const TString &property, const Variant &value) override;
    void onGraphUpdated();
    void onVariableChanged();
    void onSelectionChanged();
    void onAddVariable(Action *action);
    void onVariableAction(Action *action);
    void onRenameClicked();
    void onRenameCanceled();
    void onRenameAccepted(const TString &name);
    void onPopupMenuClicked();

    void onCutAction() override;
    void onCopyAction() override;
    void onPasteAction() override;
    void onSelectionDeleted() override;
    bool isCopyActionAvailable() const;
    bool isPasteActionAvailable() const;

protected:
    void loadAsset(AssetConverterSettings *settings) override;
    void saveAsset(const TString &path = TString()) override;

private:
    void renameVariable(const TString &name);
    void deleteVariable(const TString &name);

private:
    AnimationControllerBuilder *m_builder;
    AnimationControllerGraph *m_graph;
    AnimationStateMachine *m_stateMachine;
    GraphView *m_graphView;
    Viewport *m_preview;
    CameraController *m_previewController;
    World *m_previewWorld;
    Actor *m_light;
    Animator *m_animator;
    Armature *m_armature;
    Button *m_addVariableButton;
    Menu *m_addVariableMenu;
    Menu *m_variableMenu;
    Action *m_renameVariableAction;
    Action *m_deleteVariableAction;
    Dialog *m_renameDialog;
    LineEdit *m_renameEdit;
    TString m_renamingVariable;
    TString m_contextVariable;
    bool m_renamePending;
    Splitter *m_splitter;
};

#endif // ANIMATIONCONTROLLEREDIT_H
