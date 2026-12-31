/*
    This file is part of Thunder Next.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/

#include "anim/animationcurve.h"

#include <metatype.h>
#include <float.h>

/*!
    \class AnimationCurve
    \brief The AnimationCurve class provides an animation curve.
    \since Next 1.0
    \inmodule Animation

    AnimationCurve represents a curve defined by key frames.
    It supports interpolation between key frames using different
    interpolation types (constant, linear, cubic).

    \sa AnimationCurve::KeyFrame
 */
/*!
    \class AnimationCurve::KeyFrame
    \brief The AnimationCurve::KeyFrame class represents a key frame in an animation curve.
    \since Next 1.0
    \inmodule Animation

    KeyFrame represents a single key frame in an animation curve.
    It defines the position, value, and tangents for interpolation.

    \sa AnimationCurve
 */
/*!
    \enum AnimationCurve::KeyFrame::Type

    This enum defines the interpolation types for key frames.

    \value Constant Constant interpolation (no interpolation).
    \value Linear Linear interpolation.
    \value Cubic Cubic interpolation using tangents.
 */
/*!
    Returns true if this key frame is equal to the given \a left key frame; otherwise returns false.
 */
bool AnimationCurve::KeyFrame::operator ==(const KeyFrame &left) const {
    return abs(m_position - left.m_position) <= FLT_EPSILON  && (m_value == left.m_value);
}

/*!
    Returns the interpolated float value at the specified \a pos position.
 */
float AnimationCurve::valueFloat(float pos) const {
    int32_t a, b;
    frames(a, b, pos);

    if(a != -1 && b != -1) {
        float factor = (pos - m_keys[a].m_position) / (m_keys[b].m_position - m_keys[a].m_position);

        return value(a, b, 0, factor);
    }
    return (m_keys.empty()) ? 0.0f : m_keys.front().m_value[0];
}

/*!
    Returns the interpolated Vector2 value at the specified \a pos position.
 */
Vector2 AnimationCurve::valueVector2(float pos) const {
    int32_t a, b;
    frames(a, b, pos);

    Vector2 result;
    if(a != -1 && b != -1) {
        float factor = (pos - m_keys[a].m_position) / (m_keys[b].m_position - m_keys[a].m_position);
        for(int i = 0; i < 2; i++) {
            result[i] = value(a, b, i, factor);
        }
    }
    return result;
}

/*!
    Returns the interpolated Vector3 value at the specified \a pos position.
 */
Vector3 AnimationCurve::valueVector3(float pos) const {
    int32_t a, b;
    frames(a, b, pos);

    Vector3 result;
    if(a != -1 && b != -1) {
        float factor = (pos - m_keys[a].m_position) / (m_keys[b].m_position - m_keys[a].m_position);
        for(int i = 0; i < 3; i++) {
            result[i] = value(a, b, i, factor);
        }
    }
    return result;
}

/*!
    Returns the interpolated Vector4 value at the specified \a pos position.
 */
Vector4 AnimationCurve::valueVector4(float pos) const {
    int32_t a, b;
    frames(a, b, pos);

    Vector4 result;
    if(a != -1 && b != -1) {
        float factor = (pos - m_keys[a].m_position) / (m_keys[b].m_position - m_keys[a].m_position);
        for(int i = 0; i < 4; i++) {
            result[i] = value(a, b, i, factor);
        }
    }
    return result;
}

/*!
    Returns the interpolated Quaternion value at the specified \a pos position.
 */
Quaternion AnimationCurve::valueQuaternion(float pos) const {
    int32_t a, b;
    frames(a, b, pos);

    Quaternion result;
    if(a != -1 && b != -1) {
        const KeyFrame &keyA = m_keys[a];
        Quaternion qA(keyA.m_value[0], keyA.m_value[1], keyA.m_value[2], keyA.m_value[3]);

        if(a == b) {
            return qA;
        }

        const KeyFrame &keyB = m_keys[b];
        Quaternion qB(keyB.m_value[0], keyB.m_value[1], keyB.m_value[2], keyB.m_value[3]);

        float factor = (pos - keyA.m_position) / (keyB.m_position - keyA.m_position);
        result.mix(qA, qB, factor);
    }
    return result;
}

/*!
    Returns the interpolated value between key frames \a a and \a b at the specified \a f factor.
    The \a c parameter specifies the component index.
 */
float AnimationCurve::value(int32_t a, int32_t b, int c, float f) const {
    const KeyFrame &keyA = m_keys[a];
    const KeyFrame &keyB = m_keys[b];
    if(c >= keyA.m_value.size()) {
        return 0.0f;
    }

    if(a == b) {
        return keyA.m_value[c];
    }

    switch(m_keys[a].m_type) {
        case KeyFrame::Linear: return MIX(keyA.m_value[c], keyB.m_value[c], f); break;
        case KeyFrame::Cubic: return CMIX(keyA.m_value[c], keyA.m_rightTangent[c], keyB.m_leftTangent[c], keyB.m_value[c], f); break;
        default: break;
    }

    return (f >= 0.99f) ? keyB.m_value[c] : keyA.m_value[c];
}

/*!
    Finds the key frame indices surrounding the specified \a pos position.
    The \a b parameter receives the index of the key frame before \a pos.
    The \a e parameter receives the index of the key frame after \a pos.
 */
void AnimationCurve::frames(int32_t &b, int32_t &e, float pos) const {
    b = e = -1;
    if(m_keys.size() >= 2) {
        for(uint32_t i = 0; i < m_keys.size(); i++) {
            if(pos == m_keys[i].m_position) {
                b = e = i;
                return;
            }
            if(pos >= m_keys[i].m_position) {
                b = i;
            }
            if(pos <= m_keys[i].m_position) {
                e = i;
                break;
            }
        }
    }
}
