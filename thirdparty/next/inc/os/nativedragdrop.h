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

#ifndef NATIVEDRAGDROP_H
#define NATIVEDRAGDROP_H

#include <astring.h>

#include <cstdint>
#include <mutex>

enum NativeDragResult {
    NativeDragNotStarted,
    NativeDragPending,
    NativeDragCancelled,
    NativeDragDropped
};

enum NativeDragEvent {
    NativeDragMove,
    NativeDragLeave,
    NativeDragDropEvent,
    NativeDragCancel
};

enum NativeDragOperation {
    NativeDragMoveOperation,
    NativeDragCopyOperation
};

using NativeDragCallback = bool (*)(void *, int32_t, int32_t, NativeDragEvent);

class NativeDropTarget;

class NEXT_LIBRARY_EXPORT NativeDragDrop {
public:
    NativeDragDrop();
    ~NativeDragDrop();
    NativeDragDrop(const NativeDragDrop &) = delete;
    NativeDragDrop &operator=(const NativeDragDrop &) = delete;

    bool setNativeWindow(std::uintptr_t window, void *display = nullptr);
    NativeDragResult start(int32_t width, int32_t height, NativeDragCallback callback, void *context,
                           NativeDragOperation operation);
    bool dispatch(int32_t x, int32_t y, NativeDragEvent event);
    NativeDragOperation operation() const;
    bool active() const;
    bool sessionStarted() const;
    void finish();
    void beginNativeSession(void *event);

private:
    friend class NativeDropTarget;

    std::uintptr_t m_window;
    void *m_display;
    int32_t m_width;
    int32_t m_height;
    void *m_dropTarget;
    NativeDragCallback m_callback;
    void *m_context;
    NativeDragOperation m_operation;
    bool m_active;
    bool m_sessionStarted;
    bool m_sessionFailed;
    bool m_oleInitialized;
    bool m_dropAccepted;

    mutable std::mutex m_mutex;
};

#endif // NATIVEDRAGDROP_H
