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
#include "uiedit.h"

#include <algorithm>
#include <cmath>
#include <sstream>

#include <components/canvas.h>
#include <components/menu.h>
#include <components/widget.h>
#include <engine.h>
#include <file.h>
#include <gizmos.h>
#include <input.h>
#include <log.h>
#include <resources/material.h>

#include <editor/editorgadget.h>

#include "tools/widgettool.h"

#include <vector>

#include <pugixml.hpp>

namespace {
const char *gUi("ui");
const char *gName("name");
const char *gStyle("style");
const char *gClass("class");
const char *gCss("css=");
const char *gEditorTag("editor=");

Widget *findWidget(Widget *parent, const TString &name) {
    for(Widget *child : parent->childWidgets()) {
        if(child->name() == name && !child->isSubWidget()) {
            return child;
        }
        if(Widget *result = findWidget(child, name)) {
            return result;
        }
    }
    return nullptr;
}

Widget *widgetAt(Widget *parent, const Vector2 &position) {
    std::vector<Widget *> children(parent->childWidgets().begin(), parent->childWidgets().end());
    for(auto it = children.rbegin(); it != children.rend(); ++it) {
        Widget *child = *it;
        if(!child || !child->isVisible() || !child->isEnabled() ||
           !child->isHovered(position)) {
            continue;
        }
        if(Widget *widget = widgetAt(child, position)) {
            return widget;
        }
        if(!child->isSubWidget()) {
            return child;
        }
    }
    return nullptr;
}
}

class UiEditPreview : public Canvas, public WidgetToolController {
public:
    explicit UiEditPreview(UiEdit *editor) :
            m_editor(editor),
            m_widgetTool(new WidgetTool(this)),
            m_gridMaterial(nullptr),
            m_panOffset(0.0f),
            m_panPosition(0.0f),
            m_zoom(1.0f),
            m_panButton(-1),
            m_dragging(false),
            m_panning(false) {
        m_widgetTool->setUIKitView(this);

        Material *material = Engine::loadResource<Material>(".editor/grid.shader");
        if(material) {
            m_gridMaterial = material->createInstance();

            const int32_t ortho = 1;
            const int32_t orientation = 1;
            const int32_t yOnly = 0;
            const int32_t gridMode = 1;

            Vector4 gridColor(0.4f, 0.4f, 0.4f, 0.8f);
            m_gridMaterial->setVector4("mainColor", &gridColor);
            gridColor.w = MIN(gridColor.w * 1.25f, 1.0f);
            m_gridMaterial->setVector4("gridColor", &gridColor);

            m_gridMaterial->setInteger("ortho", &ortho);
            m_gridMaterial->setInteger("yOnly", &yOnly);
            m_gridMaterial->setInteger("orientation", &orientation);
            m_gridMaterial->setInteger("gridMode", &gridMode);
        }
        if(!m_gridMaterial) {
            aWarning() << "Unable to load the UI editor grid material.";
        }
    }

    ~UiEditPreview() override {
        resetCursor();
        delete m_widgetTool;
        delete m_gridMaterial;
    }

    void resetView() {
        m_zoom = 1.0f;
        m_panOffset = Vector2(0.0f);
        setContentScale(m_zoom);
        if(m_editor && m_editor->m_documentRoot) {
            m_editor->m_documentRoot->setPosition(Vector3(m_panOffset, 0.0f));
        }
    }

    void selectionChanged() {
        repaint();
    }

    void update(const Vector2 &position) override {
        Canvas::update(position);
        if(!m_editor || !m_editor->m_documentRoot) {
            return;
        }
        if(isPopupInputCaptured()) {
            resetCursor();
            m_widgetTool->resetUIKitCursor();
            return;
        }

        const bool insideView = isHovered(position);
        if(!insideView && !m_dragging && !m_panning) {
            resetCursor();
            m_widgetTool->updateUIKit(position, mapToContent(position), m_zoom,
                                      Input::isKey(Input::KEY_LEFT_CONTROL));
            return;
        }

        const Vector2 pointer = pointerPosition(position);
        const int panButton = Input::isMouseButtonDown(Input::MOUSE_RIGHT) ? Input::MOUSE_RIGHT :
                              Input::isMouseButtonDown(Input::MOUSE_MIDDLE) ? Input::MOUSE_MIDDLE : -1;
        if(panButton != -1 && !m_panning && !m_dragging) {
            m_panning = true;
            m_panButton = panButton;
            m_panPosition = pointer;
        }
        if(m_panning) {
            resetCursor();
            m_widgetTool->resetUIKitCursor();
            if(Input::isMouseButton(m_panButton)) {
                m_panOffset += (pointer - m_panPosition) / m_zoom;
                m_panPosition = pointer;
                m_editor->m_documentRoot->setPosition(Vector3(m_panOffset, 0.0f));
            } else {
                m_panning = false;
                m_panButton = -1;
            }
            repaint();
            return;
        }

        const float scrollDelta = Input::mouseScrollDelta();
        if(scrollDelta != 0.0f) {
            const float previousZoom = m_zoom;
            m_zoom = std::max(0.1f, std::min(m_zoom *
                          (scrollDelta > 0.0f ? 1.1f : 1.0f / 1.1f), 10.0f));
            const Vector2 screenLocal(pointerPosition(position));
            m_panOffset += screenLocal * (1.0f / m_zoom - 1.0f / previousZoom);
            setContentScale(m_zoom);
            m_editor->m_documentRoot->setPosition(Vector3(m_panOffset, 0.0f));
        }

        if(insideView || m_dragging) {
            m_widgetTool->updateUIKit(position, mapToContent(position), m_zoom,
                                      Input::isKey(Input::KEY_LEFT_CONTROL));
        }
        refreshGizmo();
    }

    Widget *widgetToolSelected() const override {
        return selectedWidget();
    }

    bool widgetToolIsDragging() const override {
        return m_dragging;
    }

    void widgetToolSetDragging(bool dragging) override {
        if(dragging && !m_dragging) {
            m_dragBefore = m_editor->documentData();
        } else if(!dragging) {
            m_dragBefore.clear();
        }
        m_dragging = dragging;
    }

    void widgetToolSelectAt(const Vector2 &position) override {
        Widget *hit = widgetAt(m_editor->m_documentRoot, position);
        if(hit && hit->isSubWidget()) {
            hit = hit->parentWidget();
        }
        if(hit == m_editor->m_documentRoot) {
            hit = nullptr;
        }
        m_editor->setSelection(hit);
    }

    void widgetToolCommit(Widget *widget, const VariantMap &before,
                          const VariantMap &after) override {
        A_UNUSED(widget);
        A_UNUSED(before);
        A_UNUSED(after);
        m_editor->commitChanged(m_dragBefore);
        m_dragBefore.clear();
    }

    void widgetToolNotifyChanged() override {
        m_editor->updated();
    }

private:
    Vector2 pointerPosition(const Vector2 &position) const {
        const Vector3 local(worldTransform().inverse() * Vector3(position, 0.0f));
        return Vector2(local.x, local.y);
    }

    Widget *selectedWidget() const {
        Object::ObjectList objects = m_editor->selected();
        Widget *widget = objects.empty() ? nullptr : dynamic_cast<Widget *>(objects.front());
        return widget == this || widget == m_editor->m_documentRoot ? nullptr : widget;
    }

    void refreshGizmo() {
        repaint();
    }

    void resetCursor() {
        m_widgetTool->resetUIKitCursor();
    }

protected:
    void drawOverlay(CommandBuffer *buffer) override {
        Widget *widget = selectedWidget();
        if(!buffer) {
            return;
        }

        if(m_gridMaterial && size().x > 0.0f && size().y > 0.0f) {
            const float gridScale = 10.0f * m_zoom;
            const Vector3 gridOrigin = worldTransform() * Vector3(size() * 0.5f, 0.0f);
            const Vector2 gridOffset(-gridOrigin.x - m_panOffset.x * m_zoom,
                                     -gridOrigin.y - m_panOffset.y * m_zoom);
            const float lineWidth = 1.0f / MAX(contentScale(), EPSILON);

            m_gridMaterial->setFloat("scale", &gridScale);
            m_gridMaterial->setVector2("gridOffset", &gridOffset);
            m_gridMaterial->setFloat("width", &lineWidth);
            drawRect(m_gridMaterial, this);
        }

        Gizmos::init();
        Gizmos::clear();
        if(widget) {
            m_widgetTool->drawUIKitGizmos(widget, contentScale() * worldScale());
        }
        Gizmos::render(buffer);
    }

    void boundChanged(const Vector2 &) override {
        refreshGizmo();
    }

private:
    UiEdit *m_editor;
    WidgetTool *m_widgetTool;
    MaterialInstance *m_gridMaterial;
    TString m_dragBefore;
    Vector2 m_panOffset;
    Vector2 m_panPosition;
    float m_zoom;
    int m_panButton;
    bool m_dragging;
    bool m_panning;
};

class UiEditDocumentCommand : public UndoCommand {
public:
    UiEditDocumentCommand(UiEdit *editor, const TString &before, const TString &after, const TString &selectionName) :
            UndoCommand("Edit UI Document"),
            m_editor(editor),
            m_before(before),
            m_after(after),
            m_selectionName(selectionName) {
    }

    void undo() override {
        m_editor->restoreDocument(m_before, TString());
    }

    void redo() override {
        m_editor->restoreDocument(m_after, m_selectionName);
    }

private:
    UiEdit *m_editor;
    TString m_before;
    TString m_after;
    TString m_selectionName;
};

UiEdit::UiEdit() :
        m_canvas(nullptr),
        m_documentRoot(nullptr),
        m_widgetMenu(Widget::createWidget<Menu>("WidgetMenu", this)),
        m_addMenu(nullptr),
        m_selected(0) {
    setName("UI Editor");

    m_canvas = new UiEditPreview(this);
    m_canvas->setName("Canvas");
    m_canvas->setParent(this);
    m_canvas->setAnchors(Vector2(0.0f), Vector2(1.0f));
    m_canvas->setHorizontalPolicy(Widget::Expanding);
    m_canvas->setVerticalPolicy(Widget::Expanding);

    if(m_widgetMenu) {
        Action *duplicate = m_widgetMenu->addAction("Duplicate");
        Action *remove = m_widgetMenu->addAction("Delete");
        connect(duplicate, _SIGNAL(triggered()), this, _SLOT(onWidgetDuplicate()));
        connect(remove, _SIGNAL(triggered()), this, _SLOT(onWidgetDelete()));
    }

    for(const auto &factory : Engine::factories()) {
        if(factory.second.indexOf("thor://UI/") == -1 &&
           factory.second.indexOf("thor://Components/UI/") == -1) {
            continue;
        }

        Widget *widget = Widget::createWidget(factory.first, factory.first);
        if(widget) {
            m_widgets[factory.first] = widget;
        }
    }
}

UiEdit::~UiEdit() = default;

StringList UiEdit::suffixes() const {
    return {"ui"};
}

StringList UiEdit::componentGroups() const {
    return {"Actor", "Components/UI"};
}

TString UiEdit::assetType() const {
    return "UI Document";
}

Object::ObjectList UiEdit::selected() const {
    Object::ObjectList result;
    if(Object *object = Engine::findObject(m_selected)) {
        result.push_back(object);
    }
    return result;
}

Menu *UiEdit::hierarchyContextMenu(Object *object) {
    if(object == m_canvas || object == m_documentRoot) {
        return nullptr;
    }
    return m_widgetMenu;
}

Menu *UiEdit::hierarchyMenu() {
    if(m_addMenu) {
        return m_addMenu;
    }

    m_addMenu = Widget::createWidget<Menu>("AddWidgetMenu", nullptr);
    if(!m_addMenu) {
        return nullptr;
    }

    for(const auto &factory : Engine::factories()) {
        if(factory.second.indexOf("thor://UI/") == -1 &&
           factory.second.indexOf("thor://Components/UI/") == -1) {
            continue;
        }

        Action *action = m_addMenu->addAction(factory.first);
        if(action) {
            connect(action, _SIGNAL(triggered()), this, _SLOT(onCreateWidgetAction()));
            connect(action, _SIGNAL(triggered()), this, _SLOT(onCloseWidgetMenu()));
        }
    }
    m_addMenu->setAnchors(Vector2(0.0f), Vector2(0.0f));
    connect(m_addMenu, _SIGNAL(destroyed()), this, _SLOT(onWidgetMenuDestroyed()));
    return m_addMenu;
}

bool UiEdit::isCopyActionAvailable() const {
    return m_selected != 0 && m_canvas && m_selected != m_canvas->uuid() &&
           (!m_documentRoot || m_selected != m_documentRoot->uuid());
}

bool UiEdit::isPasteActionAvailable() const {
    return m_copyData.isValid() && m_canvas;
}

bool UiEdit::isModified() const {
    return AssetEditor::isModified();
}

void UiEdit::onActivated() {
    if(m_documentRoot) {
        objectsHierarchyChanged(m_documentRoot);
    }
    selectionChanged();
}

void UiEdit::onCreateWidgetAction() {
    Action *action = dynamic_cast<Action *>(sender());
    if(action) {
        onObjectCreate(action->text());
    }
}

void UiEdit::onCloseWidgetMenu() {
    Object *action = sender();
    Menu *menu = action ? dynamic_cast<Menu *>(action->parent()) : nullptr;
    if(menu) {
        menu->hide();
    }
}

void UiEdit::onWidgetMenuDestroyed() {
    m_addMenu = nullptr;
}

void UiEdit::onObjectCreate(const TString &type) {
    if(!m_canvas) {
        return;
    }
    const TString before = documentData();

    Object *parent = m_documentRoot ? static_cast<Object *>(m_documentRoot) : static_cast<Object *>(m_canvas);
    Object::ObjectList objects = selected();
    if(!objects.empty()) {
        parent = objects.front();
    }

    Widget *widget = Widget::createWidget(type, type, parent);
    if(!widget) {
        aWarning() << "Unable to create UI widget:" << type;
        return;
    }

    setSelection(widget);
    commitChanged(before);
}

void UiEdit::onObjectsSelected(bool force) {
    A_UNUSED(force);

    EditorGadget *gadget = dynamic_cast<EditorGadget *>(sender());
    if(!gadget) {
        return;
    }

    Object::ObjectList objects = gadget->selected();
    setSelection(objects.empty() ? nullptr : objects.front());
}

void UiEdit::onSelectionDeleted() {
    Object::ObjectList objects = selected();
    if(objects.empty() || !m_canvas || objects.front() == m_canvas ||
       objects.front() == m_documentRoot) {
        return;
    }

    const TString before = documentData();
    setSelection(nullptr);
    delete objects.front();
    commitChanged(before);
}

void UiEdit::onObjectsChanged(const TString &property, const Variant &value) {
    EditorGadget *gadget = dynamic_cast<EditorGadget *>(sender());
    if(!gadget) {
        return;
    }

    TString propertyName;
    Object::ObjectList objects = EditorGadget::objectsForProperty(gadget->selected(), property, propertyName);
    if(objects.empty()) {
        return;
    }

    const TString before = documentData();
    for(Object *object : objects) {
        if(object) {
            object->setProperty(propertyName.data(), value);
        }
    }
    commitChanged(before);
}

void UiEdit::onCutAction() {
    if(!isCopyActionAvailable()) {
        return;
    }
    onCopyAction();
    onSelectionDeleted();
}

void UiEdit::onCopyAction() {
    Object::ObjectList objects = selected();
    if(!objects.empty() && objects.front() != m_canvas && objects.front() != m_documentRoot) {
        Widget *selectedWidget = dynamic_cast<Widget *>(objects.front());
        m_copyData = Engine::toVariant(objects.front());
        setSelection(selectedWidget);
        copyPasteChanged();
    }
}

void UiEdit::onPasteAction() {
    if(!isPasteActionAvailable()) {
        return;
    }
    const TString before = documentData();

    Engine::blockObjectCache(true);
    Object *object = Engine::toObject(m_copyData);
    Engine::blockObjectCache(false);
    if(!object) {
        aWarning() << "Unable to paste the copied UI widget.";
        return;
    }

    Object::ObjectList objects;
    Object::enumObjects(object, objects);
    for(Object *item : objects) {
        Engine::replaceUUID(item, Engine::generateUUID());
    }

    Object *parent = m_documentRoot ? static_cast<Object *>(m_documentRoot) : static_cast<Object *>(m_canvas);
    Object::ObjectList current = selected();
    if(!current.empty()) {
        parent = current.front();
    }
    object->setParent(parent);

    setSelection(object);
    commitChanged(before);
}

void UiEdit::onWidgetDuplicate() {
    onCopyAction();
    onPasteAction();
}

void UiEdit::onWidgetDelete() {
    onSelectionDeleted();
}

void UiEdit::loadAsset(AssetConverterSettings *settings) {
    if(!settings || !m_canvas) {
        return;
    }

    File file(settings->source());
    if(!file.open(File::Read)) {
        aWarning() << "Unable to open UI document:" << settings->source();
        return;
    }

    ByteArray source = file.readAll();
    file.close();

    m_settings = {settings};
    m_undoRedo->clear();
    m_source = settings->source();
    setSelection(nullptr);
    m_canvas->fromBuffer(source);
    wrapDocument();
    static_cast<UiEditPreview *>(m_canvas)->resetView();
    m_undoRedo->setClean();
    objectsHierarchyChanged(m_documentRoot);
    updated();
}

void UiEdit::saveAsset(const TString &path) {
    const TString target = path.isEmpty() ? m_source : path;
    if(target.isEmpty() || !m_canvas) {
        return;
    }

    const TString serialized = documentData();

    File file(target);
    if(!file.open(File::Write)) {
        aWarning() << "Unable to save UI document:" << target;
        return;
    }
    const size_t written = file.write(serialized.data(), serialized.size());
    file.close();
    if(written != serialized.size()) {
        aWarning() << "Unable to write the complete UI document:" << target;
        return;
    }

    m_source = target;
    m_undoRedo->setClean();
}

void UiEdit::changeParent(const Object::ObjectList &objects, Object *parent, int position) {
    Widget *parentWidget = dynamic_cast<Widget *>(parent);
    if(!parentWidget) {
        return;
    }

    bool changed = false;
    const TString before = documentData();
    for(Object *object : objects) {
        Widget *widget = dynamic_cast<Widget *>(object);
        if(!widget || widget == m_canvas || widget == m_documentRoot) {
            continue;
        }

        bool createsCycle = false;
        for(Widget *ancestor = parentWidget; ancestor; ancestor = ancestor->parentWidget()) {
            if(ancestor == widget) {
                createsCycle = true;
                break;
            }
        }
        if(!createsCycle && (widget->parentWidget() != parentWidget || position >= 0)) {
            widget->setParent(parentWidget, position);
            changed = true;
        }
    }

    if(changed) {
        commitChanged(before);
    }
}

void UiEdit::setSelection(Object *object) {
    Widget *widget = dynamic_cast<Widget *>(object);
    m_selected = widget ? widget->uuid() : 0;
    if(m_canvas) {
        static_cast<UiEditPreview *>(m_canvas)->selectionChanged();
    }
    selectionChanged();
}

void UiEdit::wrapDocument() {
    if(!m_canvas) {
        return;
    }

    std::vector<Widget *> documentWidgets;
    for(Widget *child : m_canvas->childWidgets()) {
        documentWidgets.push_back(child);
    }

    m_documentRoot = new Widget;
    m_documentRoot->setName("__UiDocumentRoot");
    m_documentRoot->setAnchors(Vector2(0.0f), Vector2(1.0f));
    m_documentRoot->setParent(m_canvas);
    for(Widget *widget : documentWidgets) {
        widget->setParent(m_documentRoot);
    }
}

void UiEdit::commitChanged(const TString &before) {
    const TString after = documentData();
    if(before == after) {
        return;
    }

    TString selectionName;
    Object::ObjectList objects = selected();
    if(!objects.empty()) {
        selectionName = objects.front()->name();
    }
    m_undoRedo->push(new UiEditDocumentCommand(this, before, after, selectionName));
}

void UiEdit::restoreDocument(const TString &data, const TString &selectionName) {
    if(!m_canvas) {
        return;
    }

    setSelection(nullptr);
    m_canvas->fromBuffer(data);
    wrapDocument();
    setSelection(selectionName.isEmpty() ? nullptr : findWidget(m_canvas, selectionName));
    objectsHierarchyChanged(m_documentRoot ? m_documentRoot : m_canvas);
    updated();
}

TString UiEdit::documentData() const {
    if(!m_canvas) {
        return TString();
    }

    pugi::xml_document doc;
    pugi::xml_node root = doc.append_child(gUi);
    TString style = m_canvas->documentStyle();
    if(!style.isEmpty()) {
        root.append_child(gStyle).text().set(style.data());
    }
    saveElementHelper(root, m_documentRoot ? m_documentRoot : m_canvas);

    std::stringstream stream;
    doc.save(stream);
    return TString(stream.str());
}

void UiEdit::saveElementHelper(pugi::xml_node &parent, Widget *widget) const {
    for(Widget *child : widget->childWidgets()) {
        auto origin = m_widgets.find(child->typeName());
        if(origin == m_widgets.end()) {
            continue;
        }
        if(child->isSubWidget()) {
            saveElementHelper(parent, child);
            continue;
        }

        pugi::xml_node element = parent.append_child(child->typeName().data());
        element.append_attribute(gName) = child->name().data();

        TString style = child->style();
        if(!style.isEmpty()) {
            element.append_attribute(gStyle) = style.data();
        }

        TString classes;
        for(const TString &className : child->classes()) {
            classes += className + ' ';
        }
        if(!classes.isEmpty()) {
            classes.removeLast();
            element.append_attribute(gClass) = classes.data();
        }

        const MetaObject *meta = child->metaObject();
        for(uint32_t i = 0; i < meta->propertyCount(); ++i) {
            MetaProperty property = meta->property(i);
            if(!propertyTag(property, gCss).isEmpty()) {
                continue;
            }

            Variant original = origin->second->property(property.name());
            Variant current = child->property(property.name());
            if(original == current) {
                continue;
            }

            switch(current.type()) {
                case MetaType::BOOLEAN:
                case MetaType::INTEGER:
                case MetaType::FLOAT:
                case MetaType::STRING:
                    element.append_attribute(property.name()) = current.toString().data();
                    break;
                default: {
                    if(propertyTag(property, gEditorTag) == "Asset") {
                        Object *object = current.data() ? *reinterpret_cast<Object **>(current.data()) : nullptr;
                        TString reference = Engine::reference(object);
                        if(!reference.isEmpty()) {
                            element.append_attribute(property.name()) = reference.data();
                        }
                    }
                } break;
            }
        }

        saveElementHelper(element, child);
    }
}

TString UiEdit::propertyTag(const MetaProperty &property, const TString &tag) {
    if(!property.table() || !property.table()->annotation) {
        return TString();
    }

    TString annotation(property.table()->annotation);
    for(TString item : annotation.split(',')) {
        item.remove(' ');
        if(item.contains(tag)) {
            item.remove(tag);
            return item;
        }
    }
    return TString();
}
