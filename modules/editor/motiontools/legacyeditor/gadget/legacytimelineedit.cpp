#include "legacytimelineedit.h"
#include "ui_legacytimelineedit.h"

#include <json.h>
#include <file.h>
#include <url.h>

#include <resources/animationstatemachine.h>
#include <resources/animationclip.h>
#include <components/animator.h>
#include <components/actor.h>

#include <editor/assetmanager.h>

#include "timelinecontroller.h"
#include "keyframeeditor.h"

LegacyTimelineEdit::LegacyTimelineEdit(QWidget *parent) :
        LegacyEditorGadget(parent),
        ui(new Ui::LegacyTimelineEdit),
        m_model(new LegacyTimelineController(this)) {

    ui->setupUi(this);
    ui->pause->setVisible(false);

    ui->value->setVisible(false);
    ui->valueEdit->setVisible(false);

    setAnimator(nullptr);

    ui->record->setProperty("checkred", true);
    ui->play->setProperty("checkgreen", true);
    ui->splineMode->setProperty("checkgreen", true);

    ui->widget->setController(m_model);

    ui->timeEdit->setValidator(new QIntValidator(0, INT32_MAX, this));

    connect(m_model, &LegacyTimelineController::rebind, this, &LegacyTimelineEdit::onRebind);

    connect(ui->valueEdit, &QLineEdit::editingFinished, this, &LegacyTimelineEdit::onKeyChanged);
    connect(ui->timeEdit, &QLineEdit::editingFinished, this, &LegacyTimelineEdit::onKeyChanged);

    connect(ui->clipBox, &QComboBox::textActivated, this, &LegacyTimelineEdit::onClipChanged);

    connect(ui->widget, &KeyFrameEditor::keySelectionChanged, this, &LegacyTimelineEdit::onSelectKey);
    connect(ui->widget, &KeyFrameEditor::rowsSelected, this, &LegacyTimelineEdit::onRowsSelected);
    connect(ui->widget, &KeyFrameEditor::headPositionChanged, this, &LegacyTimelineEdit::setPosition);

    connect(ui->deleteKey, &QToolButton::clicked, ui->widget, &KeyFrameEditor::onDeleteSelectedKey);

    ui->toolBar->hide();
}

LegacyTimelineEdit::~LegacyTimelineEdit() {
    saveClip();

    delete ui;
}

Object::ObjectList LegacyTimelineEdit::selected() {
    return m_selectedObjects;
}

void LegacyTimelineEdit::saveClip() {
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

Animator *LegacyTimelineEdit::findAnimator(Object *object) {
    Animator *result = object->findChild<Animator *>(false);
    if(!result) {
        Object *parent = object->parent();
        if(parent) {
            result = findAnimator(parent);
        }
    }
    return result;
}

void LegacyTimelineEdit::onUpdated() {
    onSelectionChanged();
}

void LegacyTimelineEdit::onSelectionChanged() {
    if(m_timerId) {
        killTimer(m_timerId);
        m_timerId   = 0;
    }

    Animator *result = nullptr;
    for(auto object : m_currentEditor->selected()) {
        result = findAnimator(object);
        if(result) {
            break;
        }
    }
    setAnimator(result);
}

void LegacyTimelineEdit::updateClips() {
    m_clips.clear();

    if(m_animator) {
        AnimationStateMachine *stateMachine = m_animator->stateMachine();
        if(stateMachine) {
            for(auto it : stateMachine->states()) {
                Url info(Editor::assets()->uuidToPath(Engine::reference(it->m_clip)));
                m_clips[info.baseName()] = it->m_clip;
            }
            if(!m_clips.empty()) {
                onClipChanged(m_clips.begin()->first.data());
            }
        } else {
            m_currentClip.clear();
            m_model->setClip(nullptr);
            m_model->setRoot(nullptr);
            m_animator->setClip(nullptr);
        }
    } else {
        m_currentClip.clear();
        m_model->setClip(nullptr);
        m_model->setRoot(nullptr);
    }

    ui->clipBox->clear();

    QStringList list;
    for(auto &it : m_clips) {
        list.push_back(it.first.data());
    }
    ui->clipBox->addItems(list);

    onSelectKey(-1, -1);

    on_begin_clicked();
}

uint32_t LegacyTimelineEdit::position() const {
    return m_position;
}

void LegacyTimelineEdit::setPosition(uint32_t position) {
    m_position = position;

    if(m_animator) {
        AnimationClip *clip = m_model->clip();
        if(clip) {
            int duration = clip->duration();
            if(duration == 0) {
                duration = 1;
            }
            m_animator->setClip(clip, static_cast<float>(m_position) / static_cast<float>(duration));
        }
    }

    for(auto it : m_armatures) {
        it->update();
    }

    ui->widget->setPosition(position);
    ui->timeEdit->setText(QString::number(position));

    emit updated();
}

void LegacyTimelineEdit::setAnimator(Animator *animator) {
    bool enable = (animator != nullptr);

    ui->begin->setEnabled(enable);
    ui->end->setEnabled(enable);

    ui->record->setEnabled(enable);
    ui->record->setChecked(false);

    ui->play->setEnabled(enable);
    ui->play->setChecked(false);

    ui->next->setEnabled(enable);
    ui->previous->setEnabled(enable);

    ui->deleteKey->setEnabled(false);
    ui->flatKey->setEnabled(false);

    if(m_animator != animator) {
        saveClip();

        m_animator = animator;
        m_armatures.clear();

        if(m_animator) {
            for(auto it : m_animator->actor()->componentsInChild("Armature")) {
                m_armatures.push_back(static_cast<Armature *>(it));
            }
        }

        ui->toolBar->setVisible(m_animator != nullptr);

        updateClips();
    }
}

void LegacyTimelineEdit::onObjectsChanged(const TString &property, Variant value) {
    if(m_currentEditor) {
        for(auto it : m_currentEditor->selected()) {
            onPropertyUpdated(it, property);
        }
    }
}

void LegacyTimelineEdit::onPropertyUpdated(Object *object, const TString &property) {
    if(object) {
        if(object == m_animator) {
            updateClips();
            return;
        }
        if(!m_model->isReadOnly() && !property.isEmpty() && ui->record->isChecked()) {
            if(m_animator) {
                AnimationClip *clip = m_model->clip();
                if(clip) {
                    TString path = pathTo(m_animator->actor(), object);
                    m_model->propertyUpdated(object, path.data(), property.data(), position());
                }
            }
        }
    }
}

void LegacyTimelineEdit::onRebind() {
    setPosition(m_position);
}

void LegacyTimelineEdit::onSelectKey(int row, int index) {
    m_row = row;
    m_ind = index;

    ui->valueEdit->clear();
    ui->timeEdit->clear();

    AnimationCurve::KeyFrame *key = m_model->key(row, index);
    if(key) {
        AnimationTrack &t = m_model->clip()->tracks().at(row);
        ui->timeEdit->setText(QString::number(key->m_position * t.duration()));
    }
    ui->deleteKey->setEnabled(key != nullptr);
    ui->flatKey->setEnabled(key != nullptr);
}

void LegacyTimelineEdit::onRowsSelected(QStringList list) {
    m_selectedObjects.clear();
    if(m_animator) {
        for(auto &it : list) {
            Object *object = m_animator->actor()->find(it.toStdString());
            if(object) {
                Component *component = dynamic_cast<Component *>(object);
                if(component) {
                    m_selectedObjects.push_back(component->actor());
                }
            }
        }
    }
    emit objectsSelected(false);
}

void LegacyTimelineEdit::onClipChanged(const QString &clip) {
    m_currentClip = clip.toStdString();
    m_position = 0;
    if(m_animator) {
        auto it = m_clips.find(m_currentClip);
        if(it != m_clips.end()) {
            m_model->setClip(it->second);
            m_model->setRoot(m_animator->actor());
            on_begin_clicked();
        }
    }
}

void LegacyTimelineEdit::onKeyChanged() {
    AnimationCurve::KeyFrame *key = m_model->key(m_row, m_ind);
    if(key) {
        float delta = ui->valueEdit->text().toFloat() - key->m_value.front();
        m_model->commitKey(m_row, m_ind, key->m_value.front() + delta,
                                         key->m_leftTangent.front() + delta,
                                         key->m_rightTangent.front() + delta, ui->timeEdit->text().toUInt());
    }
}

void LegacyTimelineEdit::timerEvent(QTimerEvent *) {
    AnimationClip *clip = m_model->clip();
    if(clip) {
        int32_t ms = position() + 60;
        setPosition(ms);
        if(ms >= clip->duration()) {
            on_begin_clicked();
        }
    }
}

void LegacyTimelineEdit::on_play_clicked() {
    if(m_timerId) {
        killTimer(m_timerId);
        m_timerId = 0;
    } else {
        m_timerId = startTimer(16);
    }
}

void LegacyTimelineEdit::on_begin_clicked() {
    if(m_animator) {
        auto it = m_clips.find(m_currentClip);
        if(it != m_clips.end()) {
            m_position = 0;
            m_animator->setClip(it->second, 0.0f);
        }
    }
}

void LegacyTimelineEdit::on_end_clicked() {
    AnimationClip *clip = m_model->clip();
    if(clip) {
        setPosition(clip->duration());
    }
}

void LegacyTimelineEdit::on_previous_clicked() {
    setPosition(m_model->findNear(position(), true));
}

void LegacyTimelineEdit::on_next_clicked() {
    setPosition(m_model->findNear(position()));
}

TString LegacyTimelineEdit::pathTo(Object *src, Object *dst) {
    TString result;
    if(src != dst) {
        TString parent = pathTo(src, dst->parent());
        if(!parent.isEmpty()) {
            result += parent + "/";
        }
        result += dst->name();
    }

    return result;
}

void LegacyTimelineEdit::on_flatKey_clicked() {
    AnimationCurve::KeyFrame *key = m_model->key(m_row, m_ind);
    if(key) {
        for(int i = 0; i < key->m_value.size(); i++) {
            m_model->commitKey(m_row, m_ind, key->m_value[i], key->m_value[i], key->m_value[i], key->m_position);
        }
    }
}

void LegacyTimelineEdit::on_breakKey_clicked() {

}

void LegacyTimelineEdit::changeEvent(QEvent *event) {
    if(event->type() == QEvent::LanguageChange) {
        ui->retranslateUi(this);
    }
}

void LegacyTimelineEdit::on_timeEdit_editingFinished() {
    setPosition(ui->timeEdit->text().toUInt());
}
