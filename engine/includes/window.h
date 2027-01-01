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

#ifndef WINDOW_H
#define WINDOW_H

#include <cstdint>

#include "engine.h"
#include <os/nativedragcursor.h>
#include <os/nativedragdrop.h>

struct GLFWcursor;
struct GLFWmonitor;
struct GLFWwindow;

class PipelineContext;
class FileDropTarget;
class NativeMenuBar;

class ENGINE_EXPORT Window : public Object {
    A_OBJECT(Window, Object, General)

public:
    enum Flags : uint32_t {
        None = 0,
        Windowed = (1 << 0),
        VSync = (1 << 1),
        Resizable = (1 << 2),
        Maximized = (1 << 3)
    };

    Window();
    /*! Copies configuration without sharing native window resources. */
    Window(const Window &origin);
    ~Window() override;

    bool create(int32_t width, int32_t height, const char *title, uint32_t flags);
    void destroy();

    GLFWwindow *handle() const;
    static Window *fromHandle(GLFWwindow *handle);

    bool shouldClose() const;
    int exec();
    bool key(int code) const;
    bool mouseButton(int button) const;

    void swapBuffers() const;
    void setCursorLocked(bool lock) const;
    void setCursor(GLFWcursor *cursor) const;
    /*! Prevents the application cursor from overriding the operating system's drag cursor. */
    void setDragCursorEnabled(bool enabled, NativeDragOperation operation = NativeDragMoveOperation) const;
    NativeDragResult startNativeDragDrop(NativeDragCallback callback, void *context,
                                         NativeDragOperation operation);
    void processNativeDragDrop();
    void setFileDropTarget(FileDropTarget *target);
    // Window does not own the model; it must outlive Window. Returns false only when
    // native attachment is supported but fails. Unsupported platforms retain the model
    // for shortcut handling and use the UiKit MenuBar as fallback.
    bool setMenuBar(NativeMenuBar *menuBar);
    void toggleFullscreen();
    void setSize(int32_t width, int32_t height) const;
    void setPosition(int32_t x, int32_t y) const;
    void getPosition(int32_t &x, int32_t &y) const;
    void setFlags(uint32_t flags) const;

    int32_t width() const;
    int32_t height() const;
    bool isMaximized() const;
    bool isWindowed() const;
    bool isVSync() const;
    bool usesNoOpenGL() const;
    void renderMetalFrame();

protected:
    virtual void beforeRender();
    virtual bool closeRequested();
    void setupMetalView();

protected:
    PipelineContext *m_context;
    World *m_world;

private:
    using KeyCallback = void (*)(GLFWwindow *, int, int, int, int);

    static void closeCallback(GLFWwindow *handle);
    static void sizeCallback(GLFWwindow *handle, int width, int height);
    static void fileDropCallback(GLFWwindow *handle, int count, const char **paths);
    static void menuKeyCallback(GLFWwindow *handle, int key, int scancode, int action, int mods);
    static bool nativeDragCallback(void *context, int32_t x, int32_t y, NativeDragEvent event);
    void restoreMenuKeyCallback();
    void renderNativeDragFrame();

    GLFWwindow *m_handle;
    GLFWmonitor *m_monitor;
    mutable GLFWcursor *m_cursor;
    mutable NativeDragCursor m_dragCursor;
    NativeDragDrop m_nativeDragDrop;
    NativeDragCallback m_pendingDragCallback;
    void *m_pendingDragContext;
    NativeDragOperation m_pendingDragOperation;
    int32_t m_nativeDragPositionX;
    int32_t m_nativeDragPositionY;
    bool m_nativeDragPending;
    mutable bool m_dragCursorEnabled;

    mutable int32_t m_width;
    mutable int32_t m_height;

    mutable bool m_windowed;
    mutable bool m_vSync;

    bool m_noOpenGL;
    FileDropTarget *m_fileDropTarget;
    NativeMenuBar *m_menuBar;
    bool m_menuKeyCallbackInstalled;
    KeyCallback m_previousKeyCallback;
};

#endif // WINDOW_H
