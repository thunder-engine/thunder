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

#include "../includes/window.h"

#include <adapters/desktopadaptor.h>

#include <GLFW/glfw3.h>

#include <pipelinecontext.h>
#include <systems/rendersystem.h>
#include <systems/resourcesystem.h>
#include <os/filedroptarget.h>
#include <os/menubar.h>
#include <log.h>

#include <string>

#if defined(_WIN32)
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>
#elif defined(__APPLE__)
#define GLFW_EXPOSE_NATIVE_COCOA
#include <GLFW/glfw3native.h>
#elif defined(__linux__)
#define GLFW_EXPOSE_NATIVE_X11
#define Window X11Window
#include <GLFW/glfw3native.h>
#undef Window
#endif

/*! 
    \class Window
    \brief Represents an engine-managed native desktop window.
    \inmodule Engine

    Window owns a GLFW window and exposes its lifecycle, display mode, input polling,
    and presentation operations. The renderer backend is selected from the Engine
    settings when the window is created.
*/

/*! 
    \enum Window::Flags
    \brief Options that configure a window at creation time.

    \value None Use the default fullscreen mode without vertical synchronization.
    \value Windowed Create the window in decorated windowed mode.
    \value VSync Synchronize buffer swaps with the display refresh rate.
    \value Resizable Allow resizing the window and enable the native maximize control.
    \value Maximized Create or set the window in maximized mode; implies Resizable.
*/

/*! 
    Constructs a window object without creating a native window.
*/
Window::Window() :
        m_context(nullptr),
        m_world(nullptr),
        m_handle(nullptr),
        m_monitor(nullptr),
        m_cursor(nullptr),
        m_pendingDragCallback(nullptr),
        m_pendingDragContext(nullptr),
        m_pendingDragOperation(NativeDragMoveOperation),
        m_nativeDragPositionX(0),
        m_nativeDragPositionY(0),
        m_nativeDragPending(false),
        m_dragCursorEnabled(false),
        m_width(0),
        m_height(0),
        m_windowed(false),
        m_vSync(false),
        m_noOpenGL(false),
        m_fileDropTarget(nullptr),
        m_menuBar(nullptr),
        m_menuKeyCallbackInstalled(false),
        m_previousKeyCallback(nullptr) {
}

Window::Window(const Window &origin) :
        Window() {
    m_width = origin.m_width;
    m_height = origin.m_height;
    m_windowed = origin.m_windowed;
    m_vSync = origin.m_vSync;
    m_noOpenGL = origin.m_noOpenGL;
}

/*! 
    Destroys the native window if it is still owned by this object.
*/
Window::~Window() {
    destroy();
}

/*! 
    Creates the native window with the requested dimensions, \a title, and display \a flags.
    Non-positive dimensions use the primary monitor's current resolution. The renderer
    backend is selected from the Engine \c .rhi setting.
*/
bool Window::create(int32_t width, int32_t height, const char *title, uint32_t flags) {
    m_monitor = glfwGetPrimaryMonitor();
    if(m_monitor) {
        const GLFWvidmode *mode = glfwGetVideoMode(m_monitor);
        if(width <= 0) {
            width = mode->width;
        }
        if(height <= 0) {
            height = mode->height;
        }
    }

    if(m_world == nullptr) {
        m_world = Engine::world();
    }

    m_width = width;
    m_height = height;
    m_windowed = (flags & Windowed) != 0;
    m_vSync = (flags & VSync) != 0;
    TString rhi = Engine::value(".rhi", "").toString();
    m_noOpenGL = rhi != "RenderGL";

    if(m_noOpenGL) {
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    } else {
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GLFW_TRUE);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    }

    const bool maximized = (flags & Window::Flags::Maximized) != 0;
    glfwWindowHint(GLFW_RESIZABLE, (flags & Window::Flags::Resizable) || maximized ? GLFW_TRUE : GLFW_FALSE);
    glfwWindowHint(GLFW_MAXIMIZED, maximized ? GLFW_TRUE : GLFW_FALSE);

#if defined(__APPLE__)
    // Disable retina framebuffer on macOS to avoid scaling issues with Metal
    glfwWindowHint(GLFW_COCOA_RETINA_FRAMEBUFFER, GLFW_FALSE);
#endif

    m_handle = glfwCreateWindow(m_width, m_height, title, m_windowed ? nullptr : m_monitor, nullptr);
    if(!m_handle) {
        return false;
    }
#if defined(_WIN32)
    const std::uintptr_t nativeWindow = reinterpret_cast<std::uintptr_t>(glfwGetWin32Window(m_handle));
    const bool dragCursorReady = m_dragCursor.setNativeWindow(nativeWindow);
    const bool nativeDragDropReady = m_nativeDragDrop.setNativeWindow(nativeWindow);
#elif defined(__APPLE__)
    const std::uintptr_t nativeWindow = reinterpret_cast<std::uintptr_t>(glfwGetCocoaWindow(m_handle));
    const bool dragCursorReady = m_dragCursor.setNativeWindow(nativeWindow);
    const bool nativeDragDropReady = m_nativeDragDrop.setNativeWindow(nativeWindow);
    
    // On macOS, if using Metal (no OpenGL), create and set the Metal view
    if(m_noOpenGL) {
        setupMetalView();
    }
#elif defined(__linux__)
    const std::uintptr_t nativeWindow = static_cast<std::uintptr_t>(glfwGetX11Window(m_handle));
    void *nativeDisplay = glfwGetX11Display();
    const bool dragCursorReady = m_dragCursor.setNativeWindow(nativeWindow, nativeDisplay);
    const bool nativeDragDropReady = m_nativeDragDrop.setNativeWindow(nativeWindow, nativeDisplay);
#else
    const bool dragCursorReady = false;
    const bool nativeDragDropReady = false;
#endif
    if(!dragCursorReady) {
        aWarning() << "Native drag cursor is unavailable on this platform.";
    }
    if(!nativeDragDropReady) {
        aWarning() << "Native drag-and-drop is unavailable.";
    }

    glfwSetWindowUserPointer(m_handle, this);
    glfwSetWindowCloseCallback(m_handle, closeCallback);
    glfwSetWindowSizeCallback(m_handle, sizeCallback);
    glfwSetDropCallback(m_handle, fileDropCallback);
    glfwSetWindowFocusCallback(m_handle, DesktopAdaptor::windowFocusCallback);
    glfwSetCharCallback(m_handle, DesktopAdaptor::charCallback);
    glfwSetKeyCallback(m_handle, DesktopAdaptor::keyCallback);
    glfwSetMouseButtonCallback(m_handle, DesktopAdaptor::buttonCallback);
    glfwSetScrollCallback(m_handle, DesktopAdaptor::scrollCallback);
    glfwSetCursorPosCallback(m_handle, DesktopAdaptor::cursorPositionCallback);

    double xpos = 0.0;
    double ypos = 0.0;
    glfwGetCursorPos(m_handle, &xpos, &ypos);
    DesktopAdaptor::cursorPositionCallback(m_handle, xpos, ypos);

    if(m_menuBar) {
        if(!setMenuBar(m_menuBar)) {
            aWarning() << "Failed to attach the native menu bar.";
        }
    }

    if(!m_noOpenGL) {
        glfwMakeContextCurrent(m_handle);
        glfwSwapInterval(m_vSync);
    }

    Engine::platformAdaptor()->setWindow(this);

    return true;
}

bool Window::closeRequested() {
    return true;
}

void Window::closeCallback(GLFWwindow *handle) {
    if(Window *window = fromHandle(handle)) {
        glfwSetWindowShouldClose(handle, window->closeRequested() ? GLFW_TRUE : GLFW_FALSE);
    }
}

void Window::sizeCallback(GLFWwindow *handle, int width, int height) {
    if(Window *window = fromHandle(handle)) {
        window->m_width = width;
        window->m_height = height;
    }
}

void Window::fileDropCallback(GLFWwindow *handle, int count, const char **paths) {
    Window *window = fromHandle(handle);
    if(!window || !window->m_fileDropTarget || count <= 0 || !paths) {
        return;
    }
    StringList files;
    for(int i = 0; i < count; ++i) {
        if(paths[i]) {
            files.push_back(TString(std::string(paths[i])));
        }
    }
    window->m_fileDropTarget->deliverFiles(files);
}

void Window::menuKeyCallback(GLFWwindow *handle, int key, int scancode, int action, int mods) {
    Window *window = fromHandle(handle);
    KeyCallback previousCallback = window ? window->m_previousKeyCallback : nullptr;
    bool menuIsAttached = false;
    if(window && window->m_menuBar) {
#if defined(_WIN32)
        menuIsAttached = window->m_menuBar->isAttachedTo(
                    reinterpret_cast<void *>(glfwGetWin32Window(handle)));
#elif defined(__APPLE__)
        menuIsAttached = window->m_menuBar->isAttachedTo(
                    reinterpret_cast<void *>(glfwGetCocoaWindow(handle)));
#endif
    }
    if(menuIsAttached && action == GLFW_PRESS) {
        window->m_menuBar->triggerShortcut(key, mods);
    }
    if(previousCallback && previousCallback != menuKeyCallback) {
        previousCallback(handle, key, scancode, action, mods);
    }
}

void Window::restoreMenuKeyCallback() {
    if(m_menuKeyCallbackInstalled && m_handle) {
        KeyCallback currentCallback = glfwSetKeyCallback(m_handle, m_previousKeyCallback);
        if(currentCallback != menuKeyCallback) {
            glfwSetKeyCallback(m_handle, currentCallback);
        }
    }
    m_menuKeyCallbackInstalled = false;
    m_previousKeyCallback = nullptr;
}

/*! 
    Destroys the native window while keeping this Window object alive.
*/
void Window::destroy() {
    if(m_handle) {
        if(m_menuBar && m_menuBar->isAttached()) {
            m_menuBar->detach();
        }
        if(!m_dragCursor.setActive(false)) {
            aWarning() << "Unable to reset the native drag cursor.";
        }
        if(!m_nativeDragDrop.setNativeWindow(0)) {
            aWarning() << "Unable to release native drag-and-drop.";
        }
        glfwDestroyWindow(m_handle);
        m_handle = nullptr;
        m_cursor = nullptr;
        m_dragCursorEnabled = false;
        m_menuKeyCallbackInstalled = false;
        m_previousKeyCallback = nullptr;
    }
}

/*! 
    Returns the underlying GLFW handle, or null if no native window exists.
*/
GLFWwindow *Window::handle() const {
    return m_handle;
}

/*! 
    Returns the Window associated with a GLFW handle, or null if it has no Window owner.
*/
Window *Window::fromHandle(GLFWwindow *handle) {
    return static_cast<Window *>(glfwGetWindowUserPointer(handle));
}

/*! 
    Returns whether the native window has been asked to close. An uncreated window is closed.
*/
bool Window::shouldClose() const {
    return !m_handle || glfwWindowShouldClose(m_handle);
}

void Window::beforeRender() {

}

void Window::renderMetalFrame() {
    beforeRender();
    if(RenderSystem *renderSystem = Engine::renderSystem()) {
        renderSystem->setPipelineContext(m_context);
        if(m_context) {
            int framebufferWidth = 0;
            int framebufferHeight = 0;
            glfwGetFramebufferSize(m_handle, &framebufferWidth, &framebufferHeight);
            m_context->resize(framebufferWidth, framebufferHeight);
        }
        renderSystem->setActiveWorld(m_world);
        renderSystem->processEvents();
    }
}
/*! 
    Runs the native window event loop until the window is closed.
*/
int Window::exec() {
    if(!m_handle) {
        return 1;
    }

    while(!shouldClose()) {
        glfwPollEvents();

        Engine::instance().processEvents();

        if(ResourceSystem *resourceSystem = Engine::resourceSystem()) {
            resourceSystem->processEvents();
        }

        // Draws all offscreen images
#if defined(__APPLE__)
        if(!m_noOpenGL) {
            beforeRender();
        }
#else
        beforeRender();
#endif

        if(RenderSystem *renderSystem = Engine::renderSystem()) {
#if defined(__APPLE__)
            if(m_noOpenGL) {
                renderMetalFrame();
            } else {
                renderSystem->setPipelineContext(m_context);
                if(m_context) {
                    int framebufferWidth = 0;
                    int framebufferHeight = 0;
                    glfwGetFramebufferSize(m_handle, &framebufferWidth, &framebufferHeight);
                    m_context->resize(framebufferWidth, framebufferHeight);
                }
                renderSystem->setActiveWorld(m_world);
                renderSystem->processEvents();
            }
#else
            renderSystem->setPipelineContext(m_context);
            if(m_context) {
                int framebufferWidth, framebufferHeight;
                glfwGetFramebufferSize(m_handle, &framebufferWidth, &framebufferHeight);
                m_context->resize(framebufferWidth, framebufferHeight);
            }
            renderSystem->setActiveWorld(m_world);
            renderSystem->processEvents();
#endif
        }

        Engine::platformAdaptor()->update();
    }

    return 0;
}

/*! 
    Returns whether the specified keyboard key \a code is currently pressed in this window.
*/
bool Window::key(int code) const {
    return m_handle && glfwGetKey(m_handle, code) == GLFW_PRESS;
}

/*! 
    Returns whether the specified mouse \a button is currently pressed in this window.
*/
bool Window::mouseButton(int button) const {
    return m_handle && glfwGetMouseButton(m_handle, button) == GLFW_PRESS;
}

/*! 
    Presents the rendered frame when this window uses an OpenGL context.
*/
void Window::swapBuffers() const {
    if(m_handle && !m_noOpenGL) {
        glfwSwapBuffers(m_handle);
    }
}

/*! 
    Enables or disables cursor capture for this window.
*/
void Window::setCursorLocked(bool lock) const {
    if(m_handle) {
        glfwSetInputMode(m_handle, GLFW_CURSOR, lock ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    }
}

/*! 
    Sets the native cursor displayed over this window.
*/
void Window::setCursor(GLFWcursor *cursor) const {
    if(m_handle) {
        m_cursor = cursor;
        if(!m_dragCursorEnabled) {
            glfwSetCursor(m_handle, m_cursor);
        }
    }
}

void Window::setDragCursorEnabled(bool enabled, NativeDragOperation operation) const {
    if(!m_handle) {
        return;
    }
    if(m_dragCursorEnabled == enabled) {
        return;
    }
    if(enabled) {
        if(m_dragCursor.setActive(true, operation)) {
            m_dragCursorEnabled = true;
        } else {
            aWarning() << "Unable to activate the native drag cursor.";
        }
    } else {
        m_dragCursorEnabled = false;
        if(!m_dragCursor.setActive(false, operation)) {
            aWarning() << "Unable to reset the native drag cursor.";
        }
        glfwSetCursor(m_handle, m_cursor);
    }
}

NativeDragResult Window::startNativeDragDrop(NativeDragCallback callback, void *context,
                                             NativeDragOperation operation) {
#if defined(_WIN32) || defined(__APPLE__) || defined(__linux__)
    if(!m_handle || !callback || m_nativeDragPending || m_pendingDragCallback) {
        return NativeDragNotStarted;
    }
    m_pendingDragCallback = callback;
    m_pendingDragContext = context;
    m_pendingDragOperation = operation;
    m_nativeDragPending = true;
    return NativeDragPending;
#else
    A_UNUSED(callback);
    A_UNUSED(context);
    A_UNUSED(operation);
    return NativeDragNotStarted;
#endif
}

void Window::processNativeDragDrop() {
    if(!m_nativeDragPending) {
        return;
    }
    m_nativeDragPending = false;
    const NativeDragResult result = m_nativeDragDrop.start(
                m_width, m_height, nativeDragCallback, this, m_pendingDragOperation);
    if(result != NativeDragDropped && m_pendingDragCallback) {
        m_pendingDragCallback(m_pendingDragContext, m_nativeDragPositionX, m_nativeDragPositionY,
                              NativeDragCancel);
    }
    m_pendingDragCallback = nullptr;
    m_pendingDragContext = nullptr;
    setDragCursorEnabled(false);
    if(result == NativeDragNotStarted) {
        aWarning() << "Unable to start the native drag-and-drop session.";
    }
}

bool Window::nativeDragCallback(void *context, int32_t x, int32_t y, NativeDragEvent event) {
    Window *window = static_cast<Window *>(context);
    if(!window || !window->m_pendingDragCallback) {
        return false;
    }
    window->m_nativeDragPositionX = x;
    window->m_nativeDragPositionY = y;
    DesktopAdaptor::updateNativeDragInput(window, x, y, event);
    const bool accepted = window->m_pendingDragCallback(window->m_pendingDragContext, x, y, event);
    if(event == NativeDragDropEvent || event == NativeDragCancel) {
        DesktopAdaptor::clearNativeDragInput();
    } else {
        window->renderNativeDragFrame();
    }
    return accepted;
}

void Window::renderNativeDragFrame() {
#if defined(__APPLE__)
    if(m_noOpenGL) {
        return;
    }
#endif
    beforeRender();
    if(RenderSystem *renderSystem = Engine::renderSystem()) {
        renderSystem->setPipelineContext(m_context);
        renderSystem->setActiveWorld(m_world);
        if(m_context) {
            int framebufferWidth = 0;
            int framebufferHeight = 0;
            glfwGetFramebufferSize(m_handle, &framebufferWidth, &framebufferHeight);
            m_context->resize(framebufferWidth, framebufferHeight);
        }
        renderSystem->processEvents();
    }
    swapBuffers();
}

void Window::setFileDropTarget(FileDropTarget *target) {
    m_fileDropTarget = target;
    if(m_handle) {
        glfwSetDropCallback(m_handle, fileDropCallback);
    }
}

bool Window::setMenuBar(NativeMenuBar *menuBar) {
    if(m_menuBar == menuBar && m_menuBar && m_menuBar->isAttached()) {
        return true;
    }
    if(m_menuBar && m_menuBar != menuBar && m_menuBar->isAttached()) {
        m_menuBar->detach();
    }
    if(m_menuKeyCallbackInstalled &&
        (m_menuBar != menuBar || (m_menuBar && !m_menuBar->isAttached()))) {
        restoreMenuKeyCallback();
    }
    m_menuBar = menuBar;
    if(!m_menuBar) {
        restoreMenuKeyCallback();
        return true;
    }
    if(!m_handle) {
        return true;
    }
#if defined(_WIN32)
    const bool attached = m_menuBar->attach(reinterpret_cast<void *>(glfwGetWin32Window(m_handle)));
#elif defined(__APPLE__)
    const bool attached = m_menuBar->attach(reinterpret_cast<void *>(glfwGetCocoaWindow(m_handle)));
#else
    return true;
#endif
#if defined(_WIN32) || defined(__APPLE__)
    if(attached) {
        m_previousKeyCallback = glfwSetKeyCallback(m_handle, menuKeyCallback);
        if(m_previousKeyCallback == menuKeyCallback) {
            m_previousKeyCallback = nullptr;
        }
        m_menuKeyCallbackInstalled = true;
    }
    return attached;
#endif
}

/*! 
    Toggles this window between windowed and primary-monitor fullscreen modes.
*/
void Window::toggleFullscreen() {
    if(!m_handle) {
        return;
    }

    if(m_windowed) {
        glfwSetWindowMonitor(m_handle, nullptr, 0, 30, m_width, m_height, GLFW_DONT_CARE);
        glfwSetWindowAttrib(m_handle, GLFW_DECORATED, GLFW_TRUE);
    } else if(m_monitor) {
        const GLFWvidmode *mode = glfwGetVideoMode(m_monitor);
        glfwSetWindowMonitor(m_handle, m_monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
    }

    m_windowed = !m_windowed;
}

/*! 
    Resizes the native window or changes the fullscreen resolution.
*/
void Window::setSize(int32_t width, int32_t height) const {
    m_width = width;
    m_height = height;

    if(m_handle) {
        if(m_windowed) {
            glfwSetWindowSize(m_handle, m_width, m_height);
        } else if(m_monitor) {
            glfwSetWindowMonitor(m_handle, m_monitor, 0, 0, m_width, m_height, GLFW_DONT_CARE);
        }
    }
}

/*! Sets the native window position in screen coordinates. */
void Window::setPosition(int32_t x, int32_t y) const {
    if(m_handle) {
        glfwSetWindowPos(m_handle, x, y);
    }
}

/*! Returns the native window position in screen coordinates. */
void Window::getPosition(int32_t &x, int32_t &y) const {
    x = 0;
    y = 0;
    if(m_handle) {
        glfwGetWindowPos(m_handle, &x, &y);
    }
}

/*! 
    Applies window mode and presentation \a flags independently of the window size.
*/
void Window::setFlags(uint32_t flags) const {
    const bool windowed = (flags & Windowed) != 0;
    const bool vSync = (flags & VSync) != 0;
    const bool maximized = (flags & Window::Flags::Maximized) != 0;
    const bool windowedChanged = m_windowed != windowed;
    const bool vSyncChanged = m_vSync != vSync;

    m_windowed = windowed;
    m_vSync = vSync;

    if(m_handle && windowedChanged) {
        int32_t x, y;
        glfwGetWindowPos(m_handle, &x, &y);
        glfwSetWindowMonitor(m_handle, m_windowed ? nullptr : m_monitor, x, y, m_width, m_height, GLFW_DONT_CARE);
    }

    if(m_handle) {
        glfwSetWindowAttrib(m_handle, GLFW_RESIZABLE, (flags & Window::Flags::Resizable) || maximized ? GLFW_TRUE : GLFW_FALSE);
        if(maximized) {
            glfwMaximizeWindow(m_handle);
        } else {
            glfwRestoreWindow(m_handle);
        }
    }

    if(m_handle && vSyncChanged && !m_noOpenGL) {
        GLFWwindow *currentContext = glfwGetCurrentContext();
        glfwMakeContextCurrent(m_handle);
        glfwSwapInterval(m_vSync);
        glfwMakeContextCurrent(currentContext);
    }
}

/*! Returns the configured window width in pixels. */
int32_t Window::width() const {
    return m_width;
}

/*! Returns the configured window height in pixels. */
int32_t Window::height() const {
    return m_height;
}

/*! Returns whether the native window is maximized. */
bool Window::isMaximized() const {
    return m_handle && glfwGetWindowAttrib(m_handle, GLFW_MAXIMIZED) == GLFW_TRUE;
}

/*! Returns whether the window is in windowed mode. */
bool Window::isWindowed() const {
    return m_windowed;
}

/*! Returns whether vertical synchronization is enabled. */
bool Window::isVSync() const {
    return m_vSync;
}

/*! whether the window was created without an OpenGL context. */
bool Window::usesNoOpenGL() const {
    return m_noOpenGL;
}
