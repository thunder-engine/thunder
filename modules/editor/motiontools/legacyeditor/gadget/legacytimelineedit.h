#ifndef LEGACYTIMELINEEDIT_H
#define LEGACYTIMELINEEDIT_H

#include "armature.h"
#include <QMenu>

#include <object.h>

#include <editor/legacyeditorgadget.h>
#include <editor/legacyasseteditor.h>

#include <animationcurve.h>

class Animator;
class NativeBehaviour;
class LegacyTimelineController;

class AnimationClip;
class UndoCommand;

namespace Ui {
    class LegacyTimelineEdit;
}

class LegacyTimelineEdit : public LegacyEditorGadget {
    Q_OBJECT

public:
    explicit LegacyTimelineEdit(QWidget *parent = nullptr);
    ~LegacyTimelineEdit();

    UndoStack *undoRedo() const { return m_currentEditor->undoRedo(); }
    Object::ObjectList selected() override;

private slots:
    void onUpdated() override;

    void onSelectionChanged() override;

    void onObjectsChanged(const TString &property, Variant value) override;

    void onPropertyUpdated(Object *object, const TString &property);

protected:
    void saveClip();

    Animator *findAnimator(Object *object);

    void setAnimator(Animator *animator);

    TString pathTo(Object *src, Object *dst);

    void updateClips();

    uint32_t position() const;

private slots:
    void onRebind();

    void onSelectKey(int, int);

    void onRowsSelected(QStringList list);

    void onClipChanged(const QString &clip);

    void onKeyChanged();

    void setPosition(uint32_t position);

    void on_play_clicked();

    void on_previous_clicked();

    void on_begin_clicked();

    void on_next_clicked();

    void on_end_clicked();

    void on_flatKey_clicked();

    void on_breakKey_clicked();

    void on_timeEdit_editingFinished();

private:
    void timerEvent(QTimerEvent *) override;

    void changeEvent(QEvent *event) override;

private:
    std::map<TString, AnimationClip *> m_clips;

    std::list<Armature *> m_armatures;

    Object::ObjectList m_selectedObjects;

    TString m_currentClip;

    Ui::LegacyTimelineEdit *ui = nullptr;

    Animator *m_animator = nullptr;

    LegacyTimelineController *m_model = nullptr;

    int32_t m_timerId = 0;

    int32_t m_row = -1;
    int32_t m_ind = -1;

    uint32_t m_position = 0;

};

#endif // LEGACYTIMELINEEDIT_H
