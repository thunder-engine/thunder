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

#include "math/amath.h"

/*!
    \module Math

    \title Next Math Module

    \brief Contains classes for math operations.
*/

/*!
    \class Mathf
    \brief The Mathf class provides math utility functions.
    \since Next 1.0
    \inmodule Math

    Mathf provides static utility functions for common math operations
    such as noise generation, hashing, and geometric calculations.
 */
/*!
    Generates a Gaussian kernel with the specified \a radius.
    The kernel is stored in the \a samples array with a maximum of \a maxSamples samples.
    Returns the number of samples generated.
 */
int Mathf::gausianKernel(areal radius, areal *samples, uint8_t maxSamples) {
    if(samples) {
        int32_t integerRadius = maxSamples - 1;

        uint32_t count = 0;
        areal sum = 0.0f;

        for(int32_t i = -integerRadius; i <= integerRadius; i += 2) {
            areal weight = exp(-((i - 0) * (i - 0)) / (2.0f * radius)); // Normal Distribution

            samples[count] = weight;
            sum += weight;
            count++;
        }

        areal invSum = 1.0f / sum;

        for(uint32_t i = 0; i < count; ++i) {
            samples[i] *= invSum;
        }

        return count;
    }

    return 0;
}

inline areal noise2d(int x, int y) {
    int n = x + y * 57;
    n = (n << 13) ^ n;
    int a = 15731; // primal
    int b = 789221; // primal
    int c = 1376312589; // primal
    int t = (n * (n * n * a + b) + c) & 0x7fffffff;

    return  1.0f - (areal)(t) / 1073741824.0f;
}

inline areal smoothed(int x, int y) {
    areal corners = (noise2d(x - 1, y - 1) + noise2d(x + 1, y - 1) +
                     noise2d(x - 1, y + 1) + noise2d(x + 1, y + 1)) / 16;
    areal sides   = (noise2d(x - 1, y) + noise2d(x + 1, y) +
                     noise2d(x, y - 1) + noise2d(x, y + 1)) /  8;
    areal center  =  noise2d(x, y) / 4;

    return corners + sides + center;
}

/*!
    Returns Perlin noise value at the specified \a x and \a y coordinates.
 */
areal Mathf::perlinNoise(areal x, areal y) {
    int intx = int(x);
    areal fractionalx = x - intx;

    int inty = int(y);
    areal fractionaly = y - inty;

    areal v1 = smoothed(intx,     inty);
    areal v2 = smoothed(intx + 1, inty);
    areal v3 = smoothed(intx,     inty + 1);
    areal v4 = smoothed(intx + 1, inty + 1);

    areal t = (1.0f - (areal)cos(fractionalx * PI)) * 0.5f;
    areal i1 = MIX(v1, v2, t);
    areal i2 = MIX(v3, v4, t);

    return MIX(i1, i2, (1.0f - (areal)cos(fractionaly * PI)) * 0.5f);
}

/*!
    Generates points along an arc.
    The arc is centered at \a center, rotated by \a rotation, with \a size radius,
    starting at \a start angle and spanning \a angle degrees.
    The \a sides parameter specifies the number of sides.
    If \a startCenter is true, the center point is included as the first point.
    Returns a vector of points along the arc.
 */
Vector3Vector Mathf::pointsArc(const Vector3 &center, const Quaternion &rotation, float size, float start, float angle, int steps, bool startCenter) {
    Vector3Vector result;
    int sides = abs(steps / 360.0f * angle);
    
    // Avoid division by zero when sides <= 1.
    if(sides <= 1) {
        if(startCenter) {
            result.push_back(center);
        }
        if(sides == 1) {
            float x = size * cosf(start * DEG2RAD);
            float y = size * sinf(start * DEG2RAD);
            result.push_back(rotation * Vector3(center.x + x, center.y, center.z + y));
        }
        return result;
    }
    
    float theta = angle / float(sides - 1) * DEG2RAD;
    float tfactor = tanf(theta);
    float rfactor = cosf(theta);

    float x = size * cosf(start * DEG2RAD);
    float y = size * sinf(start * DEG2RAD);

    result.reserve(startCenter ? steps + 1 : steps);

    if(startCenter) {
        result.push_back(center);
    }

    for(int i = 0; i < sides; i++) {
        result.push_back(rotation * Vector3(center.x + x, center.y, center.z + y));

        float tx = -y;
        float ty = x;

        x += tx * tfactor;
        y += ty * tfactor;

        x *= rfactor;
        y *= rfactor;
    }

    return result;
}

/*!
    Generates points along a cubic Bezier curve.
    The curve starts at \a startPosition with \a startTangent and ends at
    \a endPosition with \a endTangent. The \a steps parameter specifies
    the number of points to generate.
    Returns a vector of points along the curve.
 */
Vector3Vector Mathf::pointsCurve(const Vector3 &startPosition, const Vector3 &endPosition, const Vector3 &startTangent, const Vector3 &endTangent, int steps) {
    Vector3Vector points;
    
    // Avoid division by zero when steps <= 1.
    if(steps <= 0) {
        return points;
    }
    if(steps == 1) {
        points.push_back(startPosition);
        return points;
    }
    
    points.resize(steps);

    for(int i = 0; i < steps; i++) {
        points[i] = CMIX(startPosition, startTangent, endTangent, endPosition, (float)i / float(steps-1));
    }

    return points;
}
