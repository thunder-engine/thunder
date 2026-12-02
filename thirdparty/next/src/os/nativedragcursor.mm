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

#include <os/nativedragcursor.h>

bool applyDragCursor(std::uintptr_t nativeWindow, void *nativeDisplay,
                     std::uintptr_t &nativeCursor, bool active, NativeDragOperation operation) {
    static_cast<void>(nativeDisplay);
    static_cast<void>(nativeCursor);
    static_cast<void>(active);
    static_cast<void>(operation);
    if(nativeWindow == 0) {
        return false;
    }
    return true;
}
