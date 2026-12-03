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

#ifndef DESKTOPADAPTOR_H
#define DESKTOPADAPTOR_H

#include "platformadaptor.h"
#include "window.h"

struct GLFWcursor;

class DesktopAdaptor : public PlatformAdaptor {
public:
    DesktopAdaptor();

    virtual ~DesktopAdaptor() {}

    bool init() override;

    bool start() override;

    void update() override;

    void loop() override;

    void destroy() override;

    bool isActive() const override;

    bool key(Input::KeyCode code) const override;
    bool keyPressed(Input::KeyCode code) const override;
    bool keyReleased(Input::KeyCode code) const override;

    TString inputString() const override;

    Vector4 mousePosition() const override;
    Vector4 mouseDelta() const override;
    float mouseScrollDelta() const override;
    bool mouseButton(int button) const override;
    bool mousePressed(int button) const override;
    bool mouseReleased(int button) const override;
    bool mouseButtonDoubleClick(int button) const override;

    void mouseLockCursor(bool lock) override;
    void mouseSetCursor(Input::CursorShape shape) override;
    void mouseSetDragCursorEnabled(bool enabled, NativeDragOperation operation) override;
    NativeDragResult startNativeDragDrop(NativeDragCallback callback, void *context,
                                         NativeDragOperation operation) override;
    static void updateNativeDragInput(const Window *window, int32_t x, int32_t y, NativeDragEvent event);
    static void clearNativeDragInput();

    uint32_t screenWidth() const override;
    uint32_t screenHeight() const override;

    uint32_t joystickCount() const override;
    uint32_t joystickButtons(int index) const override;
    Vector4 joystickThumbs(int index) const override;
    Vector2 joystickTriggers(int index) const override;

    Window *window() override;
    void setWindow(Window *window) override;

    TString locationLocalDir() const override;
    void syncConfiguration(VariantMap &map) const override;

protected:
    friend class Window;

    static void windowFocusCallback(GLFWwindow *, int focused);

    static void keyCallback(GLFWwindow *, int, int, int, int);

    static void charCallback(GLFWwindow *, unsigned int);

    static void buttonCallback(GLFWwindow*window, int, int, int);

    static void scrollCallback(GLFWwindow *, double, double yoffset);

    static void cursorPositionCallback(GLFWwindow *, double xpos, double ypos);

    static void errorCallback(int error, const char *description);

protected:
    Window *m_window = nullptr;

    static TString s_inputString;

    static std::unordered_map<int32_t, int32_t> s_keys;
    static std::unordered_map<int32_t, int32_t> s_mouseButtons;
    static std::unordered_map<int32_t, GLFWcursor *> s_mouseCursors;

    static Vector4 s_mousePosition;
    static Vector4 s_oldMousePosition;

    static double s_lastClickTime;
    static int   s_lastClickButton;
    static double s_lastClickX;
    static double s_lastClickY;

    static float s_mouseScrollDelta;

    static bool s_appActive;
};

#endif // DESKTOPADAPTOR_H
