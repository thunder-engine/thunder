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
#include <editor/editorplatform.h>

#include <QMouseEvent>
#include <QGuiApplication>
#include <QDateTime>

#include <engine.h>
#include <json.h>
#include <log.h>
#include <standardpaths.h>

#include <editor/projectsettings.h>
#include <adapters/handlers/embeddedfilehandler.h>
#include <adapters/handlers/defaultfilehandler.h>

bool EditorPlatform::s_appActive = true;

Input::KeyCode mapToInput(int32_t key) {
    static const QMap<int32_t, uint32_t> map = {
        { Qt::Key_Space, Input::KEY_SPACE },
        { Qt::Key_Apostrophe, Input::KEY_APOSTROPHE },
        { Qt::Key_Comma, Input::KEY_COMMA },
        { Qt::Key_Minus, Input::KEY_MINUS },
        { Qt::Key_Period, Input::KEY_PERIOD },
        { Qt::Key_Slash, Input::KEY_SLASH },
        { Qt::Key_0, Input::KEY_0 },
        { Qt::Key_1, Input::KEY_1 },
        { Qt::Key_2, Input::KEY_2 },
        { Qt::Key_3, Input::KEY_3 },
        { Qt::Key_4, Input::KEY_4 },
        { Qt::Key_5, Input::KEY_5 },
        { Qt::Key_6, Input::KEY_6 },
        { Qt::Key_7, Input::KEY_7 },
        { Qt::Key_8, Input::KEY_8 },
        { Qt::Key_9, Input::KEY_9 },
        { Qt::Key_Semicolon, Input::KEY_SEMICOLON },
        { Qt::Key_Equal, Input::KEY_EQUAL },
        { Qt::Key_A, Input::KEY_A },
        { Qt::Key_B, Input::KEY_B },
        { Qt::Key_C, Input::KEY_C },
        { Qt::Key_D, Input::KEY_D },
        { Qt::Key_E, Input::KEY_E },
        { Qt::Key_F, Input::KEY_F },
        { Qt::Key_G, Input::KEY_G },
        { Qt::Key_H, Input::KEY_H },
        { Qt::Key_I, Input::KEY_I },
        { Qt::Key_J, Input::KEY_J },
        { Qt::Key_K, Input::KEY_K },
        { Qt::Key_L, Input::KEY_L },
        { Qt::Key_M, Input::KEY_M },
        { Qt::Key_N, Input::KEY_N },
        { Qt::Key_O, Input::KEY_O },
        { Qt::Key_P, Input::KEY_P },
        { Qt::Key_Q, Input::KEY_Q },
        { Qt::Key_R, Input::KEY_R },
        { Qt::Key_S, Input::KEY_S },
        { Qt::Key_T, Input::KEY_T },
        { Qt::Key_U, Input::KEY_U },
        { Qt::Key_V, Input::KEY_V },
        { Qt::Key_W, Input::KEY_W },
        { Qt::Key_X, Input::KEY_X },
        { Qt::Key_Y, Input::KEY_Y },
        { Qt::Key_Z, Input::KEY_Z },
        { Qt::Key_BracketLeft, Input::KEY_LEFT_BRACKET },
        { Qt::Key_Backslash, Input::KEY_BACKSLASH },
        { Qt::Key_BracketRight, Input::KEY_RIGHT_BRACKET },
        { Qt::Key_Agrave, Input::KEY_GRAVE_ACCENT },
        //result = Input::KEY_WORLD_1
        //result = Input::KEY_WORLD_2
        { Qt::Key_Escape, Input::KEY_ESCAPE },
        { Qt::Key_Return, Input::KEY_ENTER },
        { Qt::Key_Tab, Input::KEY_TAB },
        { Qt::Key_Backspace, Input::KEY_BACKSPACE },
        { Qt::Key_Insert, Input::KEY_INSERT },
        { Qt::Key_Delete, Input::KEY_DELETE },
        { Qt::Key_Right, Input::KEY_RIGHT },
        { Qt::Key_Left, Input::KEY_LEFT },
        { Qt::Key_Down, Input::KEY_DOWN },
        { Qt::Key_Up, Input::KEY_UP },
        { Qt::Key_PageUp, Input::KEY_PAGE_UP },
        { Qt::Key_PageDown, Input::KEY_PAGE_DOWN },
        { Qt::Key_Home, Input::KEY_HOME },
        { Qt::Key_End, Input::KEY_END },
        { Qt::Key_CapsLock, Input::KEY_CAPS_LOCK },
        { Qt::Key_ScrollLock, Input::KEY_SCROLL_LOCK },
        { Qt::Key_NumLock, Input::KEY_NUM_LOCK },
        { Qt::Key_Print, Input::KEY_PRINT_SCREEN },
        { Qt::Key_Pause, Input::KEY_PAUSE },
        { Qt::Key_F1 , Input::KEY_F1 },
        { Qt::Key_F2 , Input::KEY_F2 },
        { Qt::Key_F3 , Input::KEY_F3 },
        { Qt::Key_F4 , Input::KEY_F4 },
        { Qt::Key_F5 , Input::KEY_F5 },
        { Qt::Key_F6 , Input::KEY_F6 },
        { Qt::Key_F7 , Input::KEY_F7 },
        { Qt::Key_F8 , Input::KEY_F8 },
        { Qt::Key_F9 , Input::KEY_F9 },
        { Qt::Key_F10, Input::KEY_F10 },
        { Qt::Key_F11, Input::KEY_F11 },
        { Qt::Key_F12, Input::KEY_F12 },
        { Qt::Key_F13, Input::KEY_F13 },
        { Qt::Key_F14, Input::KEY_F14 },
        { Qt::Key_F15, Input::KEY_F15 },
        { Qt::Key_F16, Input::KEY_F16 },
        { Qt::Key_F17, Input::KEY_F17 },
        { Qt::Key_F18, Input::KEY_F18 },
        { Qt::Key_F19, Input::KEY_F19 },
        { Qt::Key_F20, Input::KEY_F20 },
        { Qt::Key_F21, Input::KEY_F21 },
        { Qt::Key_F22, Input::KEY_F22 },
        { Qt::Key_F23, Input::KEY_F23 },
        { Qt::Key_F24, Input::KEY_F24 },
        { Qt::Key_F25, Input::KEY_F25 },
        //result = Input::KEY_KP_0
        //result = Input::KEY_KP_1
        //result = Input::KEY_KP_2
        //result = Input::KEY_KP_3
        //result = Input::KEY_KP_4
        //result = Input::KEY_KP_5
        //result = Input::KEY_KP_6
        //result = Input::KEY_KP_7
        //result = Input::KEY_KP_8
        //result = Input::KEY_KP_9
        //result = Input::KEY_KP_DECIMAL
        //result = Input::KEY_KP_DIVIDE
        //result = Input::KEY_KP_MULTIPLY
        //result = Input::KEY_KP_SUBTRACT
        //result = Input::KEY_KP_ADD
        {Qt::Key_Enter, Input::KEY_KP_ENTER },
        //result = Input::KEY_KP_EQUAL
        { Qt::Key_Shift, Input::KEY_LEFT_SHIFT },
        { Qt::Key_Control, Input::KEY_LEFT_CONTROL },
        { Qt::Key_Alt, Input::KEY_LEFT_ALT },
        { Qt::Key_Super_L, Input::KEY_LEFT_SUPER },
        //result = Input::KEY_RIGHT_SHIFT
        //result = Input::KEY_RIGHT_CONTROL
        //result = Input::KEY_RIGHT_ALT
        { Qt::Key_Super_R, Input::KEY_RIGHT_SUPER },
        { Qt::Key_Menu, Input::KEY_MENU },
    };

    return (Input::KeyCode)map.value(key, Input::KEY_UNKNOWN);
}

EditorPlatform::EditorPlatform() {
    if(!dynamic_cast<EmbeddedFileHandler *>(File::handler())) {
        File::setHandler(new EmbeddedFileHandler(new DefaultFileHandler));
    }

    QObject::connect(qApp, &QGuiApplication::applicationStateChanged, [](Qt::ApplicationState state) {
        s_appActive = (state == Qt::ApplicationActive);
    });
}

EditorPlatform &EditorPlatform::instance() {
    static EditorPlatform *instance = nullptr;
    if(instance == nullptr) {
        instance = new EditorPlatform;
    }

    return *instance;
}

void EditorPlatform::setImportPath(const TString &path) {
    EmbeddedFileHandler *embeddedHandler =
            dynamic_cast<EmbeddedFileHandler *>(File::handler());
    DefaultFileHandler *handler = embeddedHandler ?
                dynamic_cast<DefaultFileHandler *>(embeddedHandler->fallback()) : nullptr;
    if(!handler) {
        aError() << "Unable to set import path: the embedded file handler has no default fallback.";
        return;
    }
    handler->clearSearchPaths();
    handler->mount(path.data());
}

bool EditorPlatform::init() {
    File fp(locationLocalDir() + "/../" + EDITOR_NAME "/config.json");
    if(fp.open(File::Read | File::Text)) {
        ByteArray data = fp.readAll();
        fp.close();

        for(auto &it : Json::load(data).toMap()) {
            Engine::setValue(it.first, it.second);
        }
    }

    return true;
}

void EditorPlatform::update() {
    m_inputString.clear();

    for(auto &it : m_keys) {
        switch(it.second) {
            case RELEASE: it.second = NONE; break;
            case PRESS: it.second = REPEAT; break;
            default: break;
        }
    }

    for(auto &it : m_mouseButtons) {
        switch(it.second) {
            case RELEASE: it.second = NONE; break;
            case PRESS: it.second = REPEAT; break;
            default: break;
        }
    }

    for(auto &it : m_mouseDoubleClick) {
        switch(it.second) {
        case RELEASE: it.second = NONE; break;
        case PRESS: it.second = REPEAT; break;
        default: break;
        }
    }

    m_mouseScrollDelta = 0.0f;

    PlatformAdaptor::update();

    m_mouseDelta = Vector4();
}

void EditorPlatform::reset() {
    m_inputString.clear();

    m_mouseScrollDelta = 0.0f;
    m_mouseDelta = Vector4();

    for(auto &it : m_keys) {
        it.second = NONE;
    }

    for(auto &it : m_mouseButtons) {
        it.second = NONE;
    }
}

bool EditorPlatform::isActive() const {
    return s_appActive;
}

bool EditorPlatform::key(Input::KeyCode code) const {
    auto it = m_keys.find(code);
    return (it != m_keys.end() && it->second > RELEASE);
}

bool EditorPlatform::keyPressed(Input::KeyCode code) const {
    auto it = m_keys.find(code);
    return (it != m_keys.end() && it->second == PRESS);
}

bool EditorPlatform::keyReleased(Input::KeyCode code) const {
    auto it = m_keys.find(code);
    return (it != m_keys.end() && it->second == RELEASE);
}

TString EditorPlatform::inputString() const {
    return m_inputString;
}

bool EditorPlatform::mouseButton(int button) const {
    auto it = m_mouseButtons.find(button | 0x10000000);
    return (it != m_mouseButtons.end() && it->second > RELEASE);
}

bool EditorPlatform::mousePressed(int button) const {
    auto it = m_mouseButtons.find(button | 0x10000000);
    return (it != m_mouseButtons.end() && it->second == PRESS);
}

bool EditorPlatform::mouseReleased(int button) const {
    auto it = m_mouseButtons.find(button | 0x10000000);
    return (it != m_mouseButtons.end() && it->second == RELEASE);
}

bool EditorPlatform::mouseButtonDoubleClick(int button) const {
    auto it = m_mouseDoubleClick.find(button | 0x10000000);
    return (it != m_mouseDoubleClick.end() && it->second == PRESS);
}

uint32_t EditorPlatform::screenWidth() const { return m_screenSize.width(); }
uint32_t EditorPlatform::screenHeight() const { return m_screenSize.height(); }

void EditorPlatform::setScreenSize(const QSize &size) {
    m_screenSize = size;
}

void EditorPlatform::setMousePosition(const QPoint &position) {
    m_mousePosition = Vector4(position.x(),
                              m_screenSize.height() - position.y(),
                              (float)position.x() / (float)m_screenSize.width(),
                              1.0f - (float)position.y() / (float)m_screenSize.height());
}

void EditorPlatform::setMouseDelta(const QPoint &delta) {
    m_mouseDelta = Vector4(delta.x(), -delta.y(),
                           delta.x() / m_screenSize.width(),
                          -delta.y() / m_screenSize.height());
}

void EditorPlatform::setMouseScrollDelta(float delta) {
    m_mouseScrollDelta = delta;
}

void EditorPlatform::setMouseButtons(int button, int state) {
    Input::KeyCode btn = Input::MOUSE_LEFT;

    switch(button) {
        case Qt::LeftButton: btn = Input::MOUSE_LEFT; break;
        case Qt::RightButton: btn = Input::MOUSE_RIGHT; break;
        case Qt::MiddleButton: btn = Input::MOUSE_MIDDLE; break;
        case Qt::ExtraButton1: btn = Input::MOUSE_BUTTON0; break;
        case Qt::ExtraButton2: btn = Input::MOUSE_BUTTON1; break;
        case Qt::ExtraButton3: btn = Input::MOUSE_BUTTON2; break;
        case Qt::ExtraButton4: btn = Input::MOUSE_BUTTON3; break;
        case Qt::ExtraButton5: btn = Input::MOUSE_BUTTON4; break;
        default: break;
    }

    m_mouseButtons[btn] = state;

    if(state == PRESS) {
        static QPoint lastPos;
        static qint64 lastTime = 0;

        QPoint currentPos = QPoint(m_mousePosition.x, m_screenSize.height() - m_mousePosition.y);
        qint64 currentTime = QDateTime::currentMSecsSinceEpoch();

        if(lastTime > 0 && (currentTime - lastTime) < 300 &&
            (currentPos - lastPos).manhattanLength() < 20) {
            m_mouseDoubleClick[btn] = PRESS;
            lastTime = 0;
        } else {
            lastPos = currentPos;
            lastTime = currentTime;
        }
    }
}

void EditorPlatform::setKeys(QKeyEvent *ev, bool release) {
    Input::KeyCode code = mapToInput(ev->key());
    if(code == Input::KEY_UNKNOWN) {
        code = mapToInput(ev->nativeVirtualKey());
    }
    m_keys[code] = release ? RELEASE : (ev->isAutoRepeat() ? REPEAT : PRESS);
    if(!release) {
        m_inputString += ev->text().toStdString();
    }
}

Vector4 EditorPlatform::mousePosition() const {
    return m_mousePosition;
}

Vector4 EditorPlatform::mouseDelta() const {
    return m_mouseDelta;
}

float EditorPlatform::mouseScrollDelta() const {
    return m_mouseScrollDelta;
}

bool EditorPlatform::isMouseLocked() const {
    return m_mouseLock;
}

void EditorPlatform::mouseLockCursor(bool lock) {
    m_mouseLock = lock;
}

QCursor EditorPlatform::mouseCursor() const {
    return m_mouseCursor;
}

void EditorPlatform::mouseSetCursor(Input::CursorShape shape) {
    switch(shape) {
        case Input::CURSOR_ARROW: m_mouseCursor = Qt::ArrowCursor; break;
        case Input::CURSOR_CROSS: m_mouseCursor = Qt::CrossCursor; break;
        case Input::CURSOR_IBEAM: m_mouseCursor = Qt::IBeamCursor; break;
        case Input::CURSOR_HAND:  m_mouseCursor = Qt::PointingHandCursor; break;
        case Input::CURSOR_HORSIZE: m_mouseCursor = Qt::SizeHorCursor; break;
        case Input::CURSOR_VERSIZE: m_mouseCursor = Qt::SizeVerCursor; break;
        case Input::CURSOR_FDIAGSIZE: m_mouseCursor = Qt::SizeFDiagCursor; break;
        case Input::CURSOR_BDIAGSIZE: m_mouseCursor = Qt::SizeBDiagCursor; break;
        case Input::CURSOR_ALLSIZE: m_mouseCursor = Qt::SizeAllCursor; break;
        default: break;
    }
}

TString EditorPlatform::locationLocalDir() const {
    return StandardPaths::writableLocation(StandardPaths::ConfigLocation);
}

void EditorPlatform::syncConfiguration(VariantMap &map) const {
    TString dir(locationLocalDir());

    if(!File::exists(dir) && !File::mkPath(dir)) {
        aDebug() << "Unable to create config directory at:" << dir;
    }

    File fp(dir + "/config.json");
    if(fp.open(File::Write)) {
        fp.write(Json::save(map, 0));
        fp.close();
    }
}
