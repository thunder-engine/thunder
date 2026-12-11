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
#include "legacywidgetcontroller.h"

#include <widget.h>
#include <canvas.h>

#include <camera.h>
#include <transform.h>

#include <viewport/handles.h>
#include <editor/editorplatform.h>
#include <gizmos.h>
#include <input.h>

#include "actions/selectwidgets.h"
#include "actions/deletewiget.h"
#include "actions/changeproperty.h"

LegacyWidgetController::LegacyWidgetController(LegacyUiEdit *editor) :
        LegacyCameraController(),
        m_rootObject(nullptr),
        m_widgetTool(new WidgetTool(this)),
        m_editor(editor),
        m_selected(0),
        m_zoom(1),
        m_canceled(false),
        m_drag(false) {

    m_activeCamera->setOrthographic(true);
}

void LegacyWidgetController::setRoot(Widget *rootObject) {
    m_rootObject = rootObject;
}

void LegacyWidgetController::clear(bool signal) {
    m_selected = 0;
    if(signal) {
        emit selectionChanged();
    }
}

Object::ObjectList LegacyWidgetController::selected() {
    Object::ObjectList result;

    Widget *widget = dynamic_cast<Widget *>(Engine::findObject(m_selected));
    if(widget) {
        result.push_back(widget);
    }

    return result;
}

Widget *LegacyWidgetController::widgetToolSelected() const {
    return dynamic_cast<Widget *>(Engine::findObject(m_selected));
}

void LegacyWidgetController::widgetToolSelectAt(const Vector2 &position) {
    A_UNUSED(position);
}

void LegacyWidgetController::widgetToolCommit(Widget *widget, const VariantMap &before,
                                              const VariantMap &after) {
    if(!widget) {
        return;
    }

    UndoCommand *group = new UndoCommand("Widget Transform");
    const MetaObject *meta = widget->metaObject();
    for(int i = 0; i < meta->propertyCount(); ++i) {
        MetaProperty property = meta->property(i);
        auto oldValue = before.find(property.name());
        auto newValue = after.find(property.name());
        if(oldValue == before.end() || newValue == after.end() ||
           oldValue->second == newValue->second) {
            continue;
        }

        property.write(widget, oldValue->second);
        new ChangeProperty({widget}, property.name(), newValue->second, this, "", group);
    }
    if(group->childCount() > 0) {
        undoRedo()->push(group);
    } else {
        delete group;
    }
}

void LegacyWidgetController::select(Object &object) {
    m_objectsList = {object.uuid()};
}

void LegacyWidgetController::resize(int32_t width, int32_t height) {
    if(m_screenSize != Vector2(width, height)) {
        LegacyCameraController::resize(width, height);

        cameraZoom(0.0f);
    }
}

void LegacyWidgetController::selectActors(const std::list<uint32_t> &list) {
    for(auto it : list) {
        Widget *widget = dynamic_cast<Widget *>(Engine::findObject(it));
        if(widget) {
            m_selected = it;
            break;
        }
    }
    emit selectionChanged();
}

void LegacyWidgetController::onSelectActor(uint32_t object) {
    if(object == m_selected) {
        return;
    }

    std::list<uint32_t> list;
    if(object != 0) {
        list.push_back(object);
    }
    undoRedo()->push(new SelectWidgets(list, this));
}

void LegacyWidgetController::onSelectActor(const std::list<Object *> &list) {
    onSelectActor(list.size() > 0 ? list.front()->uuid() : 0);
}

void LegacyWidgetController::drawHandles() {
    Vector4 pos(Input::mousePosition());
    Handles::s_Mouse = Vector2(pos.z, pos.w);
    Handles::s_Screen = m_screenSize;

    if(m_selected != 0) {
        m_widgetTool->update(false, true, Input::isKey(Input::KEY_LEFT_CONTROL));
    }

    Vector2 size(m_rootObject->size());
    Vector3 position(size * m_rootObject->pivot(), 0.0f);

    Gizmos::drawWireRectangle(position, size, Handles::s_yColor);
}

Widget *widgetHoverHelper(Widget *widget, const Vector2 &pos) {
    for(auto it : widget->childWidgets()) {
        if(!widget->isSubWidget()) {
            Widget *result = widgetHoverHelper(it, pos);
            if(result) {
                return result;
            }
        }
    }

    if(widget->isHovered(pos)) {
        return widget;
    }

    return nullptr;
}

void LegacyWidgetController::update() {
    Vector4 mouse = Input::mousePosition();

    LegacyCameraController::update();

    Vector2 mousePosition(mouse.x, mouse.y);
    if(Canvas *canvas = dynamic_cast<Canvas *>(m_rootObject)) {
        mousePosition = canvas->mapToContent(mousePosition);
    }
    Widget *focusWidget = widgetHoverHelper(m_rootObject, mousePosition);

    if(Input::isMouseButtonUp(Input::MOUSE_LEFT)) {
        if(!m_drag) {
            if(!m_canceled) {
                uint32_t id = 0;
                if(focusWidget) {
                    id = focusWidget->uuid();
                    if(focusWidget->isSubWidget()) {
                        id = focusWidget->parentWidget()->uuid();
                    }
                }
                onSelectActor(id);
            } else {
                m_canceled = false;
            }
        } else {
            m_widgetTool->endControl();
        }

        setDrag(false);
    }

    if(m_drag && Input::isMouseButtonDown(Input::MOUSE_RIGHT)) {
        m_widgetTool->cancelControl();

        setDrag(false);
        m_canceled = true;
        emit sceneUpdated();
    }

    if(m_selected != 0) {
        if(Input::isMouseButtonDown(Input::MOUSE_LEFT) && Handles::s_Axes) {
            setDrag(true);
        }

        if(Input::isKeyDown(Input::KEY_DELETE)) {
            bool isRoot = false;
            for(auto it : selected()) {
                if(it == root()) {
                    isRoot = true;
                }
            }
            if(!isRoot) {
                undoRedo()->push(new DeleteObject(selected(), this));
            }
        }
    }
}

void LegacyWidgetController::cameraMove(const Vector3 &delta) {
    m_rootObject->setPosition(m_rootObject->position() + Vector3(m_mouseDelta, 0.0f));

    m_widgetTool->setTranslation(m_rootObject->position());

    Transform *cameraTransform = m_activeCamera->transform();
    cameraTransform->setPosition(cameraTransform->position() - delta * m_activeCamera->orthoSize());
}

void LegacyWidgetController::cameraZoom(float delta) {
    int zoom = m_zoom;
    if(delta != 0.0f) {
        zoom += (delta > 0) ? -1 : 1;
        zoom = CLAMP(zoom, 1, 10);
    }

    m_zoom = zoom;

    Vector3 world(m_activeCamera->unproject(m_rootObject->position()));

    Transform *cameraTransform = m_activeCamera->transform();

    float scale = 1.1f - ((float)m_zoom / 10.0f);
    m_activeCamera->setOrthoSize(m_screenSize.y / scale);

    float width = m_screenSize.x / scale;
    float height = m_screenSize.y / scale;

    Vector3 center((width - m_screenSize.x) * 0.5f, (height - m_screenSize.y) * 0.5f, 0.0f);
    cameraTransform->setPosition(cameraTransform->position() - (center - m_lastZoom));

    m_lastZoom = center;

    m_rootObject->setPosition(Vector3(m_activeCamera->project(world), 0.0f));
    if(Canvas *canvas = dynamic_cast<Canvas *>(m_rootObject)) {
        canvas->setContentScale(scale);
    }

    m_widgetTool->setTranslation(m_rootObject->position());
}

void LegacyWidgetController::setDrag(bool drag) {
    if(drag) {
        m_widgetTool->beginControl();
    }
    m_drag = drag;
}

void LegacyWidgetController::copySelected() {
    Widget *widget = dynamic_cast<Widget *>(Engine::findObject(m_selected));
    if(widget) {
        m_copyData = Engine::toVariant(widget);
        emit copied();
    }
}
