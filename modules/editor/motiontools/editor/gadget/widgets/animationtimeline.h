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
#ifndef ANIMATIONTIMELINE_H
#define ANIMATIONTIMELINE_H

#include <cmath>

namespace AnimationTimeline {
    inline float majorTickStep(float pixelsPerSecond) {
        const float rawStep = 80.0f / pixelsPerSecond;
        const float magnitude = std::pow(10.0f, std::floor(std::log10(rawStep)));
        const float normalized = rawStep / magnitude;
        const float factor = normalized <= 1.0f ? 1.0f : normalized <= 2.0f ? 2.0f :
                             normalized <= 5.0f ? 5.0f : 10.0f;
        return factor * magnitude;
    }

    inline float minorTickStep(float pixelsPerSecond) {
        return majorTickStep(pixelsPerSecond) / 10.0f;
    }
}

#endif // ANIMATIONTIMELINE_H
