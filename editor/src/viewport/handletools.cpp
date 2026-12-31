/*
    This file is part of Thunder Engine.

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
#include "viewport/handletools.h"

#include <components/camera.h>
#include <resources/mesh.h>

#include <float.h>

/*!
    \class HandleTools
    \brief The HandleTools class provides utility functions for handle interaction.
    \since Thunder 1.0
    \inmodule Editor

    HandleTools provides static methods for calculating distances between
    screen coordinates and 3D objects, and for testing whether a point is
    inside a rectangle. These functions are used by the Handles class for
    gizmo interaction.

    \sa Handles
 */
float HandleTools::distanceToPoint(const Matrix4 &matrix, const Vector3 &point, const Vector2 &screen, bool world) {
    Vector3 p(matrix * point);
    if(world) {
        p = Camera::current()->project(p);
    }
    return (screen - p).length();
}

/*!
    Returns the distance from the screen \a screen position to the path defined
    by \a points with the given \a matrix. If \a world is true, the points are
    treated as world coordinates; otherwise they are treated as screen coordinates.
 */
float HandleTools::distanceToPath(const Matrix4 &matrix, const Vector3Vector &points, const Vector2 &screen, bool world) {
    float result = FLT_MAX;
    bool first = true;
    Vector2 back;
    for(auto &it : points) {
        Vector3 p(matrix * it);
        if(world) {
            p = Camera::current()->project(p);
        }
        if(!first) {
            result = std::min(Mathf::distanceToSegment(back, Vector2(p), screen), result);
        } else {
            first = false;
        }
        back = p;
    }
    return sqrtf(result);
}

/*!
    Returns the distance from the screen \a screen position to the mesh defined
    by \a indices and \a vertices with the given \a matrix. If \a world is true,
    the vertices are treated as world coordinates; otherwise they are treated as
    screen coordinates.
 */
float HandleTools::distanceToMesh(const Matrix4 &matrix, const IndexVector &indices, const Vector3Vector &vertices, const Vector2 &screen, bool world) {
    if(indices.empty()) {
        return distanceToPath(matrix, vertices, screen);
    }
    float result = FLT_MAX;
    if((vertices.size() % 2) == 0) {
        for(uint32_t i = 0; i < indices.size() - 1; i += 2) {
            Vector3 a(matrix * vertices[indices[i]]);
            Vector3 b(matrix * vertices[indices[i+1]]);
            if(world) {
                a = Camera::current()->project(a);
                b = Camera::current()->project(b);
            }

            result = std::min(Mathf::distanceToSegment(Vector2(a), Vector2(b), screen), result);
        }
    }
    return sqrtf(result);
}

/*!
    Returns true if the screen \a screen position is inside the rectangle defined
    by \a tl (top-left) and \a br (bottom-right) with the given \a matrix.
    If \a world is true, the rectangle coordinates are treated as world coordinates;
    otherwise they are treated as screen coordinates.
 */
bool HandleTools::pointInRect(const Matrix4 &matrix, const Vector3 &tl, const Vector3 &br, const Vector2 &screen, bool world) {
    if(world) {
        Vector3 sstl = Camera::current()->project(matrix * tl);
        Vector3 ssbr = Camera::current()->project(matrix * br);

        return screen.x > sstl.x && screen.x < ssbr.x && screen.y < sstl.y && screen.y > ssbr.y;
    }
    return screen.x > tl.x && screen.x < br.x && screen.y < tl.y && screen.y > br.y;
}
