#include "animationcontroller.h"

#include <resources/animationclip.h>
#include <components/actor.h>

#include <editor/assetmanager.h>
#include <editor/assetconverter.h>

#include <algorithm>

bool compareTracks(const AnimationTrack &first, const AnimationTrack &second) {
    if(first.path() == second.path()) {
        return first.property() < second.property();
    }
    return first.path() < second.path();
}

AnimationController::AnimationController() :
        m_clip(nullptr),
        m_rootActor(nullptr),
        m_clipSettings(nullptr),
        m_undoStack(nullptr) {

}

uint32_t AnimationController::findNear(uint32_t current, bool backward) {
    uint32_t result = 0;
    if(m_clip) {
        if(backward) {
            result = 0;
            for(auto it : m_clip->tracks()) {
                AnimationCurve &curve = it.curve();

                auto key = curve.m_keys.rbegin();
                while(key != curve.m_keys.rend()) {
                    uint32_t pos = static_cast<uint32_t>(key->m_position * m_clip->duration());
                    if(pos < current) {
                        result = MAX(result, pos);
                        break;
                    }
                    key++;
                }
            }
        } else {
            result = m_clip->duration();
            for(auto it : m_clip->tracks()) {
                AnimationCurve &curve = it.curve();

                auto key = curve.m_keys.begin();
                while(key != curve.m_keys.end()) {
                    uint32_t pos = static_cast<uint32_t>(key->m_position * m_clip->duration());
                    if(pos > current) {
                        result = MIN(result, pos);
                        break;
                    }
                    key++;
                }
            }
        }
    }
    return result;
}

void AnimationController::setClip(AnimationClip *clip) {
    m_clip = clip;
    m_clipSettings = nullptr;

    if(m_clip) {
        TString uuid = Engine::reference(m_clip);
        TString path = Editor::assets()->uuidToPath(uuid);
        m_clipSettings = Editor::assets()->fetchSettings(path);
    }
    updated();
}

void AnimationController::setRoot(Actor *root) {
    m_rootActor = root;
}

void AnimationController::removeItems(const std::list<int> &rows) {
    if(!isReadOnly()) {
        m_undoStack->push(new UndoRemoveItems(rows, this, Engine::translate("Remove Properties")));
    }
}

AnimationCurve::KeyFrame *AnimationController::key(int32_t track, int32_t index) {
    if(track >= 0) {
        if(m_clip->tracks().size() > size_t(track)) {
            AnimationTrack &t = m_clip->tracks().at(track);
            if(t.curve().m_keys.size() > index) {
                return &t.curve().m_keys[index];
            }
        }
    }
    return nullptr;
}

void AnimationController::commitKey(int row, int index, float value, float left, float right, uint32_t position) {
    AnimationCurve::KeyFrame *k = key(row, index);
    if(!isReadOnly() && k) {
        m_undoStack->push(new UndoUpdateKey(row, index, {value}, {left}, {right}, position, this, Engine::translate("Update Keyframe")));
    }
}

bool AnimationController::isReadOnly() const {
    return (m_clipSettings) ? m_clipSettings->isReadOnly() : false;
}

void AnimationController::propertyUpdated(Object *object, const TString &path, const TString &property, uint32_t position) {
    const MetaObject *meta = object->metaObject();
    int32_t index = meta->indexOfProperty(property.data());
    if(index >= 0) {
        MetaProperty p = meta->property(index);
        Variant value = p.read(object);

        std::vector<float> data;
        switch(value.type()) {
            case MetaType::VECTOR2: {
                Vector2 v = value.toVector2();
                data = {v.x, v.y};
            } break;
            case MetaType::VECTOR3: {
                Vector3 v = value.toVector3();
                data = {v.x, v.y, v.z};
            } break;
            case MetaType::VECTOR4: {
                Vector4 v = value.toVector4();
                data = {v.x, v.y, v.z, v.w};
            } break;
            default: {
                data = {value.toFloat()};
            } break;
        }

        AnimationTracks tracks = m_clip->tracks(); // we are working with copy

        bool createTrack = true;

        for(auto &it : tracks) {
            if(it.path() == path.toStdString() && it.property() == property.toStdString()) {
                bool updateKeyframe = false;

                AnimationCurve &curve = it.curve();
                for(auto &k : curve.m_keys) {
                    if(uint32_t(k.m_position * it.duration()) == position) {
                        k.m_value = data;
                        k.m_leftTangent = data;
                        k.m_rightTangent = data;
                        updateKeyframe = true;
                    }
                }
                if(!updateKeyframe) { // Create new keyframe
                    AnimationCurve::KeyFrame key;
                    int duration = it.duration();
                    if(duration <= position) {
                        duration = position;
                        it.setDuration(duration);
                    }
                    key.m_position = (float)position / float(duration == 0 ? 1.0f : duration);
                    key.m_value = data;
                    key.m_leftTangent = key.m_value;
                    key.m_rightTangent = key.m_value;

                    curve.m_keys.push_back(key);

                    it.fixCurves();
                }
                createTrack = false;

                break;
            }
        }

        if(createTrack) {
            AnimationTrack track;
            track.setPath(path.toStdString());
            track.setProperty(property.toStdString());
            track.setDuration(position);

            AnimationCurve &curve = track.curve();

            AnimationCurve::KeyFrame key;
            key.m_position = (position == 0 ? 0.0f : 1.0f);
            key.m_value = data;

            key.m_leftTangent = key.m_value;
            key.m_rightTangent = key.m_value;

            curve.m_keys.push_back(key);

            tracks.push_back(track);
            std::sort(tracks.begin(), tracks.end(), compareTracks);
        }

        m_undoStack->push(new UndoUpdateItems(tracks, this, Engine::translate("Update Properties")));
    }
}

void AnimationController::rebind() {
    emitSignal(_SIGNAL(rebind()));
}

void AnimationController::updated() {
    emitSignal(_SIGNAL(updated()));
}

AnimationCurve::KeyFrame *UndoAnimationClip::key(int row, int index) const {
    if(!m_clip || row < 0 || index < 0 ||
       static_cast<size_t>(row) >= m_clip->tracks().size()) {
        return nullptr;
    }
    AnimationCurve &curve = m_clip->tracks()[row].curve();
    return static_cast<size_t>(index) < curve.m_keys.size() ? &curve.m_keys[index] : nullptr;
}

bool UndoAnimationClip::isReadOnly() const {
    return m_settings && m_settings->isReadOnly();
}

void UndoAnimationClip::notifyUpdated() {
    if(m_controller && m_controller->clip() == m_clip) {
        m_controller->updated();
    }
}

void UndoAnimationClip::notifyRebind() {
    if(m_controller && m_controller->clip() == m_clip) {
        m_controller->rebind();
    }
}

void UndoUpdateKey::undo() {
    AnimationCurve::KeyFrame *k = key(m_row, m_index);
    if(isReadOnly()) {
        return;
    }
    if(k) {
        *k = m_key;
        notifyUpdated();
    }
}

void UndoUpdateKey::redo() {
    if(isReadOnly() || !m_clip || m_row < 0 ||
       static_cast<size_t>(m_row) >= m_clip->tracks().size()) {
        return;
    }
    AnimationTrack &track = m_clip->tracks().at(m_row);
    if(static_cast<size_t>(m_index) >= track.curve().m_keys.size() || track.duration() == 0) {
        return;
    }

    AnimationCurve::KeyFrame *k = &track.curve().m_keys[m_index];

    m_key = *k;

    k->m_value = m_value;
    k->m_leftTangent = m_left;
    k->m_rightTangent = m_right;
    k->m_position = (float)m_position / (float)track.duration();

    notifyUpdated();
}

void UndoRemoveItems::undo() {
    if(isReadOnly() || !m_clip) {
        return;
    }
    int i = 0;

    AnimationTracks &tracks = m_clip->tracks();
    for(auto &track : m_tracks) {
        auto it = std::next(tracks.begin(), *std::next(m_rows.begin(), i));
        tracks.insert(it, track);
        i++;
    }
    notifyUpdated();
}

void UndoRemoveItems::redo() {
    if(isReadOnly() || !m_clip) {
        return;
    }
    m_tracks.clear();

    AnimationTracks &tracks = m_clip->tracks();
    for(int row : m_rows) {
        auto it = tracks.begin();
        advance(it, row);

        m_tracks.push_back(*it);

        tracks.erase(it);
    }
    notifyUpdated();
}

void UndoUpdateItems::undo() {
    redo();
}

void UndoUpdateItems::redo() {
    if(!isReadOnly() && m_clip) {
        AnimationTracks save = m_clip->tracks();
        m_clip->tracks() = m_tracks;
        m_tracks = save;

        notifyUpdated();
        notifyRebind();
    }
}

void UndoInsertKey::undo() {
    if(isReadOnly() || !m_clip || m_row < 0 ||
       static_cast<size_t>(m_row) >= m_clip->tracks().size()) {
        return;
    }
    AnimationCurve &curve = m_clip->tracks()[m_row].curve();

    for(auto index : m_indices) {
        if(index < 0 || static_cast<size_t>(index) >= curve.m_keys.size()) {
            continue;
        }
        auto it = std::next(curve.m_keys.begin(), index);

        curve.m_keys.erase(it);
    }

    notifyUpdated();
}

void UndoInsertKey::redo() {
    if(isReadOnly() || !m_clip || m_row < 0 ||
       static_cast<size_t>(m_row) >= m_clip->tracks().size()) {
        return;
    }
    m_indices.clear();

    AnimationTrack &track = m_clip->tracks()[m_row];

    insertKey(track.curve());

    notifyUpdated();
}

void UndoInsertKey::insertKey(AnimationCurve &curve) {
    AnimationCurve::KeyFrame key;
    key.m_position = m_position;
    key.m_value = { curve.valueFloat(key.m_position) };
    key.m_leftTangent = key.m_value;
    key.m_rightTangent = key.m_value;

    int index = 0;
    for(auto &it : curve.m_keys) {
        if(it.m_position > key.m_position) {
            break;
        }
        index++;
    }
    m_indices.push_back(index);
    curve.m_keys.insert(curve.m_keys.begin() + index, key);
}
