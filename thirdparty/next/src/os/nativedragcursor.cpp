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

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#if defined(_WIN32)
#include <windows.h>
#include <commctrl.h>

namespace {
    constexpr UINT_PTR kDragCursorSubclassId = 0x544E;

    LRESULT CALLBACK dragCursorSubclassProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam,
                                            UINT_PTR subclassId, DWORD_PTR referenceData) {
        static_cast<void>(wParam);
        static_cast<void>(subclassId);
        static_cast<void>(referenceData);
        if(message == WM_SETCURSOR && LOWORD(lParam) == HTCLIENT) {
            return TRUE;
        }
        return DefSubclassProc(window, message, wParam, lParam);
    }
}
bool applyDragCursor(std::uintptr_t nativeWindow, void *nativeDisplay,
                     std::uintptr_t &nativeCursor, bool active, NativeDragOperation operation) {
    static_cast<void>(nativeDisplay);
    static_cast<void>(nativeCursor);
    static_cast<void>(operation);
    HWND window = reinterpret_cast<HWND>(nativeWindow);
    if(!window) {
        return false;
    }
    if(active) {
        return SetWindowSubclass(window, dragCursorSubclassProc, kDragCursorSubclassId, 0) != FALSE;
    }
    return RemoveWindowSubclass(window, dragCursorSubclassProc, kDragCursorSubclassId) != FALSE;
}
#elif defined(__APPLE__) && TARGET_OS_OSX
bool applyDragCursor(std::uintptr_t nativeWindow, void *nativeDisplay,
                     std::uintptr_t &nativeCursor, bool active, NativeDragOperation operation);
#elif defined(__linux__)
#include <X11/Xlib.h>
#include <X11/Xcursor/Xcursor.h>

namespace {
    bool applyDragCursor(std::uintptr_t nativeWindow, void *nativeDisplay,
                         std::uintptr_t &nativeCursor, bool active, NativeDragOperation operation) {
        Display *display = static_cast<Display *>(nativeDisplay);
        const ::Window window = static_cast<::Window>(nativeWindow);
        if(!display || !window) {
            return false;
        }

        if(active) {
            if(nativeCursor == 0) {
                const char *cursorName = operation == NativeDragCopyOperation ? "dnd-copy" : "dnd-move";
                Cursor cursor = XcursorLibraryLoadCursor(display, cursorName);
                if(!cursor) {
                    cursor = XcursorLibraryLoadCursor(display,
                                                      operation == NativeDragCopyOperation ? "copy" : "grabbing");
                }
                if(!cursor && operation == NativeDragMoveOperation) {
                    cursor = XcursorLibraryLoadCursor(display, "move");
                }
                nativeCursor = static_cast<std::uintptr_t>(cursor);
            }
            if(nativeCursor == 0) {
                return false;
            }
            XDefineCursor(display, window, static_cast<Cursor>(nativeCursor));
        } else {
            XUndefineCursor(display, window);
            if(nativeCursor != 0) {
                XFreeCursor(display, static_cast<Cursor>(nativeCursor));
                nativeCursor = 0;
            }
        }
        XFlush(display);
        return true;
    }
}
#else
namespace {
    bool applyDragCursor(std::uintptr_t nativeWindow, void *nativeDisplay,
                         std::uintptr_t &nativeCursor, bool active, NativeDragOperation operation) {
        static_cast<void>(nativeWindow);
        static_cast<void>(nativeDisplay);
        static_cast<void>(nativeCursor);
        static_cast<void>(active);
        static_cast<void>(operation);
        return false;
    }
}
#endif

/*!
    \class NativeDragCursor
    \brief The NativeDragCursor class provides a native drag cursor.
    \since Next 1.0
    \inmodule OS

    NativeDragCursor provides a platform-independent interface for
    setting the drag cursor during drag-and-drop operations.
 */
/*!
    Constructs a native drag cursor.
 */
NativeDragCursor::NativeDragCursor() :
        m_window(0),
        m_cursor(0),
        m_display(nullptr),
        m_active(false) {
}

/*!
    Destroys the native drag cursor and deactivates it.
 */
NativeDragCursor::~NativeDragCursor() {
    setActive(false);
}

/*!
    Sets the native \a window for the drag cursor.
    The \a display parameter is platform-specific and may be nullptr.
    Returns true if the window was set successfully; otherwise returns false.
 */
bool NativeDragCursor::setNativeWindow(std::uintptr_t window, void *display) {
    if(m_active && !setActive(false)) {
        return false;
    }
    m_window = window;
    m_display = display;
    m_cursor = 0;
    return m_window != 0;
}

/*!
    Sets the drag cursor \a active state with the specified \a operation.
    Returns true if the state was set successfully; otherwise returns false.
 */
bool NativeDragCursor::setActive(bool active, NativeDragOperation operation) {
    if(m_active == active) {
        return true;
    }
    const bool applied = applyDragCursor(m_window, m_display, m_cursor, active, operation);
    if(applied) {
        m_active = active;
    }
    return applied;
}

/*!
    Returns true if the drag cursor is active; otherwise returns false.
 */
bool NativeDragCursor::isActive() const {
    return m_active;
}
