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

#include "math/frustum.h"

#include "math/aabb.h"
#include "math/obb.h"

/*!
    \class Frustum
    \brief The Frustum class represents a viewing frustum.
    \since Next 1.0
    \inmodule Math

    Frustum represents a viewing frustum defined by six planes.
    It provides methods to test whether bounding boxes are contained
    within the frustum.

    \sa Plane, AABBox, OBBox
 */
/*!
    Constructs an empty frustum.
 */
Frustum::Frustum() {

}
/*!
    Returns true if the specified axis-aligned bounding \a box is contained
    within the frustum; otherwise returns false.
 */
bool Frustum::contains(const AABBox &bb) const {
    return isOnOrForwardPlane(m_top, bb) &&
           isOnOrForwardPlane(m_bottom, bb) &&
           isOnOrForwardPlane(m_left, bb) &&
           isOnOrForwardPlane(m_right, bb) &&
           isOnOrForwardPlane(m_near, bb) &&
           isOnOrForwardPlane(m_far, bb);
}

/*!
    Returns true if the specified oriented bounding \a box is contained
    within the frustum; otherwise returns false.
 */
bool Frustum::contains(const OBBox &bb) const {
    return isOnOrForwardPlane(m_top, bb) &&
           isOnOrForwardPlane(m_bottom, bb) &&
           isOnOrForwardPlane(m_left, bb) &&
           isOnOrForwardPlane(m_right, bb) &&
           isOnOrForwardPlane(m_near, bb) &&
           isOnOrForwardPlane(m_far, bb);
}

/*!
    Returns true if the specified axis-aligned bounding \a box is on or forward
    of the given \a plane; otherwise returns false.
 */
bool Frustum::isOnOrForwardPlane(const Plane &plane, const AABBox &bb) const {
    float d = plane.normal.dot(bb.center) - plane.d;

    return (d >= -bb.radius);
}

/*!
    Returns true if the specified oriented bounding \a box is on or forward
    of the given \a plane; otherwise returns false.
 */
bool Frustum::isOnOrForwardPlane(const Plane &plane, const OBBox &bb) const {
    float d = plane.normal.dot(bb.center) - plane.d;

    return (d >= -bb.radius);
}

