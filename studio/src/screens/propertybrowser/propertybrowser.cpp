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
#include "propertybrowser.h"

#include <abstractscrollarea.h>
#include <actor.h>
#include <component.h>
#include <checkbox.h>
#include <foldout.h>
#include <label.h>
#include <layout.h>
#include <lineedit.h>
#include <canvas.h>
#include <menu.h>
#include <widget.h>

#include <editor/propertyedit.h>
#include <editor/asseteditor.h>
#include <editor/editorsettings.h>
#include <screens/contentbrowser/contentbrowser.h>

#include <log.h>

#include "custom/array/arrayedit.h"
#include "custom/float/floatedit.h"
#include "custom/color/coloredit.h"
#include "custom/string/stringedit.h"
#include "custom/locale/localeedit.h"
#include "custom/axises/axisesedit.h"
#include "custom/vector/vector4edit.h"
#include "custom/enabled/enablededit.h"
#include "custom/boolean/booleanedit.h"
#include "custom/integer/integeredit.h"
#include "custom/nextenum/nextenumedit.h"
#include "custom/filepath/filepathedit.h"
#include "custom/alignment/alignmentedit.h"
#include "custom/objectselect/objectselect.h"

#include <algorithm>
#include <map>
#include <vector>

void PropertyBrowser::registerBuiltinPropertyEditors() {
    static bool registered = false;
    if(registered) {
        return;
    }

    PropertyEdit::registerEditorFactory(ArrayPropertyEditor::createEditor);
    PropertyEdit::registerEditorFactory(ReferencePropertyEditor::createEditor);
    PropertyEdit::registerEditorFactory(AlignmentPropertyEditor::createEditor);

    PropertyEdit::registerEditorFactory(EnumPropertyEditor::createEditor);
    PropertyEdit::registerEditorFactory(FilePathPropertyEditor::createEditor);
    PropertyEdit::registerEditorFactory(AxisesPropertyEditor::createEditor);
    PropertyEdit::registerEditorFactory(ColorPropertyEditor::createEditor);
    PropertyEdit::registerEditorFactory(LocalePropertyEditor::createEditor);
    PropertyEdit::registerEditorFactory(IntegerPropertyEditor::createEditor);
    PropertyEdit::registerEditorFactory(FloatPropertyEditor::createEditor);
    PropertyEdit::registerEditorFactory(BooleanPropertyEditor::createEditor);
    PropertyEdit::registerEditorFactory(StringPropertyEditor::createEditor);
    PropertyEdit::registerEditorFactory(Vector4Edit::createEditor);

    registered = true;
}

TString PropertyBrowser::propertyEditorName(const TString &hints, uint32_t type,
                                            const TString &typeName) {
    if(type == MetaType::VARIANTLIST) {
        return "Array";
    }
    TString editor = PropertyEdit::propertyHint(hints, "editor=");
    if(!editor.isEmpty()) {
        return editor;
    }
    if(!PropertyEdit::propertyHint(hints, "enum=").isEmpty()) {
        return "Enum";
    }
    TString normalizedType = typeName.trimmed();
    if(!normalizedType.isEmpty() && normalizedType.back() == '*') {
        normalizedType.removeLast();
        normalizedType = normalizedType.trimmed();
    }
    auto factory = System::metaFactory(normalizedType);
    if(factory) {
        return factory->first->canCastTo("Resource") ? TString("Asset") : TString("Component");
    }
    return TString();
}

TString PropertyBrowser::displayName(const TString &name) {
    TString formatted;
    for(int i = 0; i < name.length(); ++i) {
        const char current = name.at(i);
        const bool currentUpper = current >= 'A' && current <= 'Z';
        if(i > 0 && currentUpper) {
            const char previous = name.at(i - 1);
            if((previous >= 'a' && previous <= 'z') ||
               (previous >= '0' && previous <= '9')) {
                formatted += ' ';
            }
        }
        formatted += current;
    }
    formatted.replace('_', ' ');
    if(!formatted.isEmpty()) {
        const char first = formatted.at(0);
        if(first >= 'a' && first <= 'z') {
            formatted[0] = formatted.left(1).toUpper().at(0);
        }
    }
    return formatted;
}

PropertyBrowser::PropertyBrowser() :
        EditorGadget(),
        m_search(nullptr),
        m_scrollArea(nullptr),
        m_scrollContent(nullptr),
        m_contextMenu(nullptr),
        m_topWidget(nullptr),
        m_propertiesDirty(true),
        m_committingEditor(nullptr) {

    PropertyBrowser::registerBuiltinPropertyEditors();

    setIcon(Engine::loadResource<Sprite>(".editor/editor.png/Properties"));
}

PropertyBrowser::~PropertyBrowser() {
    if(m_contextMenu) {
        Menu *contextMenu = m_contextMenu;
        m_contextMenu = nullptr;
        disconnect(contextMenu, _SIGNAL(aboutToHide()), this, _SLOT(onContextMenuHidden()));
        disconnect(contextMenu, _SIGNAL(destroyed()), this, _SLOT(onContextMenuDestroyed()));
        contextMenu->hide();
        if(contextMenu->parentWidget() != m_currentEditor) {
            contextMenu->setParent(m_currentEditor);
        }
    }
    if(m_currentEditor) {
        disconnect(m_currentEditor, _SIGNAL(selectionChanged()), this, _SLOT(onEditorSelectionChanged()));
        disconnect(m_currentEditor, _SIGNAL(updated()), this, _SLOT(onUpdated()));
        disconnect(m_currentEditor, _SIGNAL(destroyed()), this, _SLOT(onEditorDestroyed()));
    }
    if(m_topWidget) {
        if(layout()) {
            layout()->removeWidget(m_topWidget);
        }
        m_topWidget->setParent(nullptr);
    }
}

Object::ObjectList PropertyBrowser::selected() {
    return m_committingEditor ? m_committingEditor->editedObjects() : m_selectedObjects;
}

void PropertyBrowser::setCurrentEditor(AssetEditor *editor) {
    if(m_currentEditor == editor) {
        refresh();
        return;
    }
    if(m_contextMenu) {
        m_contextMenu->hide();
    }
    m_propertiesDirty = true;
    if(m_currentEditor) {
        disconnect(m_currentEditor, nullptr, this, nullptr);
        disconnect(this, nullptr, m_currentEditor, nullptr);
    }

    EditorGadget::setCurrentEditor(editor);
    if(m_currentEditor) {
        connect(m_currentEditor, _SIGNAL(selectionChanged()), this, _SLOT(onEditorSelectionChanged()));
        connect(m_currentEditor, _SIGNAL(updated()), this, _SLOT(onUpdated()));
        connect(m_currentEditor, _SIGNAL(destroyed()), this, _SLOT(onEditorDestroyed()));

        connect(this, _SIGNAL(objectsChanged(TString,Variant)), m_currentEditor, _SLOT(onObjectsChanged(TString,Variant)));

        setTopWidget(m_currentEditor->propertiesWidget());
        onEditorSelectionChanged();
    } else {
        setTopWidget(nullptr);
        m_selectedObjects.clear();
        refresh();
    }
}

void PropertyBrowser::onSelectionChanged() {
    onEditorSelectionChanged();
}

void PropertyBrowser::onUpdated() {
    if(!m_committingEditor) {
        refresh();
    }
}

void PropertyBrowser::onObjectsChanged(const TString &property, Variant value) {
    A_UNUSED(property);
    A_UNUSED(value);
    if(!m_committingEditor) {
        refresh();
    }
}

void PropertyBrowser::onObjectSelected(Object *object) {
    ContentBrowser *browser = dynamic_cast<ContentBrowser *>(sender());
    if(browser) {
        setTopWidget(object ? browser->commitRevert() : nullptr);
    } else if(object && m_currentEditor) {
        setTopWidget(m_currentEditor->propertiesWidget());
    } else {
        setTopWidget(nullptr);
    }

    setObject(object);
}

void PropertyBrowser::setObject(Object *object) {
    m_selectedObjects.clear();
    if(object) {
        m_selectedObjects.push_back(object);
    }
    refresh();
}

void PropertyBrowser::setGroup(const TString &group) {
    if(m_group != group) {
        m_group = group;
        m_propertiesDirty = true;
        refresh();
    }
}

void PropertyBrowser::setTopWidget(Widget *widget) {
    if(m_topWidget != widget) {
        if(m_topWidget) {
            layout()->removeWidget(m_topWidget);
            m_topWidget->setVisible(false);
            m_topWidget->setParent(nullptr);
        }

        m_topWidget = widget;
        if(m_topWidget) {
            m_topWidget->setVisible(true);
            layout()->insertWidget(1, m_topWidget);
        }
    }
}

void PropertyBrowser::composeComponent() {
    Widget::composeComponent();

    Layout *rootLayout = new Layout;
    rootLayout->setOrientation(Widget::Vertical);
    rootLayout->setSpacing(2);
    setLayout(rootLayout);

    m_search = Widget::createWidget<LineEdit>("PropertySearch", this);
    if(!m_search) {
        aError() << "Unable to create the property search field.";
        return;
    }
    m_search->setPlaceholderText("Search");
    m_search->setSize(Vector2(120.0f, 24.0f));
    m_search->setHorizontalPolicy(Widget::Expanding);
    m_search->setVerticalPolicy(Widget::Fixed);
    m_search->setIcon(Engine::loadResource<Sprite>(".editor/editor.png/Search"));
    rootLayout->addWidget(m_search);

    m_scrollArea = Widget::createWidget<AbstractScrollArea>("propertyScrollArea", this);
    m_scrollContent = Widget::createWidget<Widget>("PropertyContent");
    if(!m_scrollArea || !m_scrollContent) {
        aError() << "Unable to create the property scroll area.";
        return;
    }
    m_scrollContent->setHorizontalPolicy(Widget::Expanding);
    m_scrollContent->setVerticalPolicy(Widget::Preferred);
    Layout *contentLayout = new Layout;
    contentLayout->setOrientation(Widget::Vertical);
    contentLayout->setSpacing(2);
    m_scrollContent->setLayout(contentLayout);
    m_scrollArea->setContent(m_scrollContent);
    if(m_scrollArea->verticalScrollBar()) {
        m_scrollArea->verticalScrollBar()->setSingleStep(24);
    }
    m_scrollArea->setHorizontalPolicy(Widget::Expanding);
    m_scrollArea->setVerticalPolicy(Widget::Expanding);
    rootLayout->addWidget(m_scrollArea);

    connect(m_search, _SIGNAL(editingFinished()), this, _SLOT(onSearchChanged()));
}

void PropertyBrowser::update(const Vector2 &pos) {
    Widget::update(pos);
    if(m_search) {
        TString filter = m_search->text().toLower().trimmed();
        if(filter != m_appliedFilter) {
            m_appliedFilter = filter;
            m_propertiesDirty = true;
            refresh();
        }
    }
    updateScrollRange();
}

void PropertyBrowser::refresh() {
    if(!m_scrollContent) {
        return;
    }

    const std::vector<Object::ObjectList> groups = propertyObjectGroups();
    const std::vector<DynamicPropertyState> dynamic = dynamicProperties(groups);
    if(!m_propertiesDirty &&
       m_renderedObjectGroups == groups &&
       m_renderedDynamicProperties == dynamic) {
        if(updatePropertyEditors()) {
            updateScrollRange();
        }
        return;
    }

    rebuildProperties(groups, dynamic);
}

void PropertyBrowser::rebuildProperties(const std::vector<Object::ObjectList> &groups,
                                        const std::vector<DynamicPropertyState> &dynamic) {
    clearProperties();

    if(!m_selectedObjects.empty()) {
        for(const Object::ObjectList &objects : groups) {
            addObjectProperties(objects);
        }
    }

    m_renderedObjectGroups = groups;
    m_renderedDynamicProperties = dynamic;
    m_propertiesDirty = false;
    updateScrollRange();
}

void PropertyBrowser::clearProperties() {
    m_propertyEditors.clear();
    if(!m_scrollContent || !m_scrollContent->layout()) {
        return;
    }
    std::vector<Widget *> children(m_scrollContent->childWidgets().begin(),
                                   m_scrollContent->childWidgets().end());
    for(Widget *child : children) {
        m_scrollContent->layout()->removeWidget(child);
        child->setParent(nullptr);
        child->deleteLater();
    }
    if(m_scrollArea && m_scrollArea->verticalScrollBar()) {
        m_scrollArea->verticalScrollBar()->setValue(0);
    }
}

bool PropertyBrowser::updatePropertyEditors() {
    bool changed = false;
    for(PropertyEditorState &state : m_propertyEditors) {
        PropertyEdit *editor = state.editor;
        const Object::ObjectList &objects = editor->editedObjects();
        if(objects.empty() || !objects.front()) {
            continue;
        }

        const Variant value = objects.front()->property(editor->propertyName().data());
        bool mixed = false;
        for(auto object = std::next(objects.begin()); object != objects.end(); ++object) {
            if(!*object || (*object)->property(editor->propertyName().data()) != value) {
                mixed = true;
                break;
            }
        }

        const bool valueChanged = state.value != value;
        const bool mixedChanged = state.mixed != mixed;
        changed = changed || valueChanged || mixedChanged;
        if(valueChanged && editor != m_committingEditor) {
            editor->setData(value);
        }
        if(mixedChanged || (valueChanged && mixed)) {
            editor->setMixedValue(mixed);
        }
        if(mixedChanged && !mixed && !valueChanged && editor != m_committingEditor) {
            editor->setData(value);
        }

        state.value = value;
        state.mixed = mixed;
    }
    return changed;
}

std::vector<Object::ObjectList> PropertyBrowser::propertyObjectGroups() const {
    std::vector<Object::ObjectList> groups;
    if(m_selectedObjects.empty() || !m_selectedObjects.front()) {
        return groups;
    }

    groups.push_back(m_selectedObjects);
    Actor *firstActor = dynamic_cast<Actor *>(m_selectedObjects.front());
    if(firstActor && m_selectedObjects.size() > 1) {
        for(Object *child : firstActor->getChildren()) {
            if(!child || dynamic_cast<Actor *>(child)) {
                continue;
            }
            const TString type = child->typeName();
            Object::ObjectList components{child};
            auto object = std::next(m_selectedObjects.begin());
            for(; object != m_selectedObjects.end(); ++object) {
                Actor *actor = dynamic_cast<Actor *>(*object);
                Component *component = actor ? actor->component(type) : nullptr;
                if(!component) {
                    break;
                }
                components.push_back(component);
            }
            if(object == m_selectedObjects.end()) {
                groups.push_back(components);
            }
        }
    } else {
        for(Object *child : m_selectedObjects.front()->getChildren()) {
            if(child && !dynamic_cast<Actor *>(child)) {
                groups.push_back({child});
            }
        }
    }

    return groups;
}

std::vector<PropertyBrowser::DynamicPropertyState> PropertyBrowser::dynamicProperties(
        const std::vector<Object::ObjectList> &groups) const {
    std::vector<DynamicPropertyState> result;
    for(const Object::ObjectList &objects : groups) {
        if(objects.empty() || !objects.front()) {
            continue;
        }

        Object *object = objects.front();
        for(const TString &name : object->dynamicPropertyNames()) {
            if(name.isEmpty() || name.front() == '_' || !matchesFilter(name)) {
                continue;
            }

            const Variant value = object->property(name.data());
            const uint32_t type = value.userType();
            const TString hints = object->dynamicPropertyInfo(name.data());
            const TString typeName = MetaType::name(type);
            bool common = true;
            for(auto other = std::next(objects.begin()); other != objects.end(); ++other) {
                if(!*other || !(*other)->property(name.data()).isValid() ||
                   (*other)->property(name.data()).userType() != type) {
                    common = false;
                    break;
                }
            }
            result.push_back({name, type, typeName, hints, common});
        }
    }
    return result;
}

bool PropertyBrowser::isPropertyEditorActive(PropertyEdit *editor) const {
    return std::find_if(m_propertyEditors.begin(), m_propertyEditors.end(),
                        [editor](const PropertyEditorState &state) {
                            return state.editor == editor;
                        }) != m_propertyEditors.end();
}

void PropertyBrowser::addObjectProperties(const Object::ObjectList &objects) {
    if(objects.empty() || !objects.front()) {
        return;
    }

    Object *object = objects.front();
    if(dynamic_cast<EditorSettings *>(object)) {
        addEditorSettingProperties(objects);
        return;
    }

    TString title = object->typeName();
    if(title.isEmpty()) {
        title = object->metaObject()->name();
    }
    if(!m_group.isEmpty() && title != m_group) {
        return;
    }

    const bool titleMatches = matchesFilter(title);

    Foldout *foldout = Widget::createWidget<Foldout>(title);
    if(!foldout) {
        aError() << "Unable to create a property group for" << title;
        return;
    }
    foldout->setText(displayName(title));
    if(CheckBox *header = foldout->header()) {
        header->setMinimumSize(Vector2(0.0f, 24.0f));
        header->setSize(Vector2(header->size().x, 24.0f));
        if(header->layout()) {
            header->layout()->setCrossAlignment(Layout::CrossCenter);
        }
    }
    foldout->setExpanded(true);
    foldout->setHorizontalPolicy(Widget::Expanding);
    foldout->setVerticalPolicy(Widget::Preferred);
    connect(foldout, _SIGNAL(expandedChanged(bool)), this, _SLOT(onFoldoutExpanded(bool)));

    const size_t editorCount = m_propertyEditors.size();
    const bool hasPropertyEditor = addPropertyRows(foldout, objects);
    if(!titleMatches && !hasPropertyEditor) {
        m_propertyEditors.resize(editorCount);
        foldout->deleteLater();
        return;
    }

    addEnabledControl(foldout, objects);
    if(dynamic_cast<Component *>(object)) {
        for(Widget *action : m_currentEditor->propertiesActionWidgets(object)) {
            foldout->insertHeaderWidget(-1, action);
        }
    }

    foldout->setParent(m_scrollContent);
}

void PropertyBrowser::addEditorSettingProperties(const Object::ObjectList &objects) {
    if(objects.empty() || !objects.front()) {
        return;
    }

    Object *object = objects.front();
    std::map<TString, std::vector<std::pair<TString, TString>>> groups;
    for(const TString &path : object->dynamicPropertyNames()) {
        if(path.isEmpty() || path.front() == '_') {
            continue;
        }

        const StringList segments = path.split('/');
        if(segments.empty() || segments.front() != m_group) {
            continue;
        }

        TString group;
        TString visibleName;
        if(segments.size() >= 3) {
            group = *std::next(segments.begin());
            visibleName = *std::next(segments.begin(), 2);
        } else if(segments.size() == 2) {
            group = segments.front();
            visibleName = *std::next(segments.begin());
        } else {
            group = segments.front();
            visibleName = segments.front();
        }

        if(!matchesFilter(path) && !matchesFilter(group) && !matchesFilter(visibleName)) {
            continue;
        }
        groups[group].emplace_back(path, visibleName);
    }

    for(const auto &group : groups) {
        Foldout *foldout = Widget::createWidget<Foldout>(group.first);
        if(!foldout) {
            aError() << "Unable to create an Editor Settings group for" << group.first;
            continue;
        }
        foldout->setText(displayName(group.first));
        if(CheckBox *header = foldout->header()) {
            header->setMinimumSize(Vector2(0.0f, 24.0f));
            header->setSize(Vector2(header->size().x, 24.0f));
            if(header->layout()) {
                header->layout()->setCrossAlignment(Layout::CrossCenter);
            }
        }
        foldout->setExpanded(true);
        foldout->setHorizontalPolicy(Widget::Expanding);
        foldout->setVerticalPolicy(Widget::Preferred);
        connect(foldout, _SIGNAL(expandedChanged(bool)), this, _SLOT(onFoldoutExpanded(bool)));

        for(const auto &property : group.second) {
            const Variant value = object->property(property.first.data());
            const uint32_t type = value.userType();
            const TString hints = object->dynamicPropertyInfo(property.first.data());
            addPropertyRow(foldout->container(), objects, property.first, type,
                           MetaType::name(type), hints, hints.contains("ReadOnly"),
                           property.second);
        }

        foldout->setParent(m_scrollContent);
    }
}

void PropertyBrowser::addEnabledControl(Foldout *foldout, const Object::ObjectList &objects) {
    if(objects.empty() || !objects.front()) {
        return;
    }
    const MetaObject *meta = objects.front()->metaObject();
    const int propertyIndex = meta->indexOfProperty("enabled");
    if(propertyIndex < 0) {
        return;
    }
    for(auto object = std::next(objects.begin()); object != objects.end(); ++object) {
        if(!*object || (*object)->metaObject()->indexOfProperty("enabled") < 0) {
            return;
        }
    }

    MetaProperty property = meta->property(propertyIndex);
    if(property.read(objects.front()).userType() != MetaType::BOOLEAN) {
        return;
    }

    EnabledPropertyEditor *enabled = new EnabledPropertyEditor;
    if(!enabled->checkBox()) {
        delete enabled;
        aError() << "Unable to create the component enabled control.";
        return;
    }

    Variant value = property.read(objects.front());
    bool mixed = false;
    auto it = objects.begin();
    ++it;
    for(; it != objects.end(); ++it) {
        if(!*it || (*it)->property("enabled") != value) {
            mixed = true;
            break;
        }
    }
    enabled->setObjects(objects, TString("enabled"));
    enabled->setData(value);
    enabled->setMixedValue(mixed);
    m_propertyEditors.push_back({enabled, value, mixed});
    enabled->setMargin(Vector4(0.0f, 0.0f, 0.0f, 20.0f));
    if(Label *label = foldout->label()) {
        label->setPadding(Vector4(0.0f, 0.0f, 0.0f, 5.0f));
    }
    enabled->setParent(foldout->header());
    connect(enabled->checkBox(), _SIGNAL(toggled(bool)), this, _SLOT(onPropertyToggled(bool)));
    foldout->insertHeaderWidget(0, enabled);
}

bool PropertyBrowser::addPropertyRows(Foldout *foldout, const Object::ObjectList &objects) {
    if(objects.empty() || !objects.front()) {
        return false;
    }
    bool hasPropertyEditor = false;
    const MetaObject *meta = objects.front()->metaObject();
    for(int i = 0; i < meta->propertyCount(); ++i) {
        MetaProperty property = meta->property(i);
        const TString name(property.name());
        if(name == "enabled") {
            continue;
        }
        const uint32_t type = property.read(objects.front()).userType();
        const char *annotation = property.table()->annotation;
        const TString hints = annotation ? annotation : "";
        const TString typeName = property.type().name();
        if(!matchesFilter(name)) {
            continue;
        }

        bool common = true;
        for(auto object = std::next(objects.begin()); object != objects.end(); ++object) {
            const int otherIndex = *object ? (*object)->metaObject()->indexOfProperty(property.name()) : -1;
            if(otherIndex < 0 ||
               (*object)->metaObject()->property(otherIndex).read(*object).userType() != type) {
                common = false;
                break;
            }
        }
        if(!common) {
            continue;
        }

        const bool readOnly = hints.contains("ReadOnly");
        hasPropertyEditor = addPropertyRow(foldout->container(), objects, name, type, typeName,
                                           hints, readOnly) || hasPropertyEditor;
    }

    for(const TString &name : objects.front()->dynamicPropertyNames()) {
        if(name.isEmpty() || name.front() == '_' || !matchesFilter(name)) {
            continue;
        }
        Variant value = objects.front()->property(name.data());
        bool common = true;
        for(auto object = std::next(objects.begin()); object != objects.end(); ++object) {
            if(!*object || !(*object)->property(name.data()).isValid() ||
               (*object)->property(name.data()).userType() != value.userType()) {
                common = false;
                break;
            }
        }
        const TString hints = objects.front()->dynamicPropertyInfo(name.data());
        const TString typeName = MetaType::name(value.userType());
        if(common) {
            hasPropertyEditor = addPropertyRow(foldout->container(), objects, name, value.userType(),
                                               typeName, hints, hints.contains("ReadOnly")) ||
                                hasPropertyEditor;
        }
    }
    return hasPropertyEditor;
}

bool PropertyBrowser::addPropertyRow(Widget *parent, const Object::ObjectList &objects,
                                     const TString &property, uint32_t type, const TString &typeName,
                                     const TString &hints, bool readOnly,
                                     const TString &visibleName) {
    if(!parent || !parent->layout() || objects.empty()) {
        return false;
    }
    Variant value = objects.front()->property(property.data());
    bool mixed = false;
    for(auto object = std::next(objects.begin()); object != objects.end(); ++object) {
        if(!*object || (*object)->property(property.data()) != value) {
            mixed = true;
            break;
        }
    }

    const TString customEditorName = propertyEditorName(hints, type, typeName);
    PropertyEdit *custom = PropertyEdit::constructEditor(type, customEditorName);
    if(!custom) {
        return false;
    }

    parent->layout()->addWidget(custom);

    custom->setObjects(objects, property);
    if(!visibleName.isEmpty()) {
        custom->setPropertyDisplayName(PropertyEdit::propertyDisplayName(visibleName));
    }
    custom->setEditorHint(hints);
    custom->setData(value);
    custom->setMixedValue(mixed);
    custom->setEnabled(!readOnly);
    m_propertyEditors.push_back({custom, value, mixed});
    connect(custom, _SIGNAL(contextMenuRequested(Vector2)), this, _SLOT(onAreaContextMenuRequested(Vector2)));
    connect(custom, _SIGNAL(dataChanged()), this, _SLOT(onCustomPropertyChanged()));
    connect(custom, _SIGNAL(editFinished()), this, _SLOT(onCustomPropertyChanged()));
    return true;
}

void PropertyBrowser::updateScrollRange() {
    if(!m_scrollArea || !m_scrollContent || !m_scrollArea->verticalScrollBar()) {
        return;
    }
    const float contentHeight = m_scrollContent->sizeHint().y;
    const Vector2 areaSize = m_scrollArea->size();
    const Vector4 padding = m_scrollArea->padding();
    const Vector4 border = m_scrollArea->border();
    float viewportWidth = areaSize.x - padding.w - padding.y - border.w - border.y;
    float viewportHeight = areaSize.y - padding.x - padding.z - border.x - border.z;
    ScrollBar *bar = m_scrollArea->verticalScrollBar();
    if(m_scrollArea->horizontalScrollBar() && m_scrollArea->horizontalScrollBar()->isVisible()) {
        viewportHeight -= m_scrollArea->horizontalScrollBar()->size().y;
    }
    viewportHeight = std::max(0.0f, viewportHeight);
    const int maximum = static_cast<int>(std::max(0.0f, contentHeight - viewportHeight));
    const bool needVerticalScrollBar = maximum > 0;
    bar->setEnabled(needVerticalScrollBar);
    bar->setVisible(needVerticalScrollBar);
    if(needVerticalScrollBar) {
        viewportWidth -= bar->size().x;
    }
    viewportWidth = std::max(0.0f, viewportWidth);
    m_scrollContent->setSize(Vector2(viewportWidth, contentHeight));
    bar->setPageStep(static_cast<int>(viewportHeight));
    bar->setMaximum(maximum);
    if(bar->value() > maximum) {
        bar->setValue(maximum);
    }
}

void PropertyBrowser::commitProperty(const Object::ObjectList &objects, const TString &property,
                                     const Variant &value, PropertyEdit *source) {
    if(objects.empty() || property.isEmpty() || !value.isValid()) {
        return;
    }
    bool changed = false;
    for(Object *object : objects) {
        if(object && object->property(property.data()) != value) {
            changed = true;
            break;
        }
    }
    if(!changed) {
        refresh();
        return;
    }

    AssetConverterSettings *settings = dynamic_cast<AssetConverterSettings *>(objects.front());
    if(settings) {
        settings->setProperty(property.data(), value);
        refresh();
        return;
    }

    PropertyEdit *previousEditor = m_committingEditor;
    m_committingEditor = source;
    objectsChanged(propertyWithObjectTypes(objects, property), value);
    refresh();
    m_committingEditor = previousEditor;
}

bool PropertyBrowser::matchesFilter(const TString &text) const {
    return m_appliedFilter.isEmpty() || text.toLower().contains(m_appliedFilter);
}

void PropertyBrowser::onEditorSelectionChanged() {
    m_selectedObjects = m_currentEditor ? m_currentEditor->selected() : Object::ObjectList();
    setTopWidget(m_currentEditor ? m_currentEditor->propertiesWidget() : nullptr);
    refresh();
}

void PropertyBrowser::onEditorDestroyed() {
    AssetEditor *editor = m_currentEditor;
    m_currentEditor = nullptr;
    if(m_contextMenu) {
        Menu *contextMenu = m_contextMenu;
        m_contextMenu = nullptr;
        disconnect(contextMenu, _SIGNAL(aboutToHide()), this, _SLOT(onContextMenuHidden()));
        disconnect(contextMenu, _SIGNAL(destroyed()), this, _SLOT(onContextMenuDestroyed()));
        contextMenu->hide();
        if(contextMenu->parentWidget() != editor) {
            delete contextMenu;
        }
    }
    m_selectedObjects.clear();
    refresh();
}

void PropertyBrowser::onSearchChanged() {
    if(m_search) {
        const TString filter = m_search->text().toLower().trimmed();
        if(filter != m_appliedFilter) {
            m_appliedFilter = filter;
            m_propertiesDirty = true;
            refresh();
        }
    }
}

void PropertyBrowser::onPropertyToggled(bool checked) {
    CheckBox *checkBox = dynamic_cast<CheckBox *>(sender());
    EnabledPropertyEditor *editor =
            checkBox ? dynamic_cast<EnabledPropertyEditor *>(checkBox->parentWidget()) : nullptr;
    if(editor) {
        commitProperty(editor->editedObjects(), editor->propertyName(), Variant(checked), editor);
    }
}

void PropertyBrowser::onCustomPropertyChanged() {
    PropertyEdit *custom = dynamic_cast<PropertyEdit *>(sender());
    if(!custom ) {
        return;
    }
    if(!isPropertyEditorActive(custom)) {
        return;
    }
    Variant value = custom->data();
    if(!value.isValid()) {
        return;
    }
    commitProperty(custom->editedObjects(), custom->propertyName(), value, custom);
}

void PropertyBrowser::onFoldoutExpanded(bool expanded) {
    A_UNUSED(expanded);
    updateScrollRange();
}

void PropertyBrowser::onAreaContextMenuRequested(const Vector2 &position) {
    A_UNUSED(position);
    PropertyEdit *property = dynamic_cast<PropertyEdit *>(sender());
    if(!m_currentEditor || !property || !property->editedObject()) {
        return;
    }

    Menu *menu = m_currentEditor->propertyContextMenu(property->editedObject(),
                                                       property->propertyName());
    if(!menu) {
        return;
    }

    if(m_contextMenu && m_contextMenu != menu && m_contextMenu->isVisible()) {
        m_contextMenu->hide();
    }

    Canvas *rootCanvas = m_scrollArea ? m_scrollArea->canvas() : nullptr;
    for(Widget *parent = rootCanvas ? rootCanvas->parentWidget() : nullptr; parent;
        parent = parent->parentWidget()) {
        if(Canvas *parentCanvas = dynamic_cast<Canvas *>(parent)) {
            rootCanvas = parentCanvas;
        }
    }
    if(!rootCanvas) {
        return;
    }

    m_contextMenu = menu;
    disconnect(menu, _SIGNAL(aboutToHide()), this, _SLOT(onContextMenuHidden()));
    disconnect(menu, _SIGNAL(destroyed()), this, _SLOT(onContextMenuDestroyed()));
    connect(menu, _SIGNAL(aboutToHide()), this, _SLOT(onContextMenuHidden()));
    connect(menu, _SIGNAL(destroyed()), this, _SLOT(onContextMenuDestroyed()));
    menu->setParent(rootCanvas);
    menu->setAnchors(Vector2(0.0f), Vector2(0.0f));
    menu->setPivot(Vector2(0.0f, 1.0f));
    menu->show(Widget::mousePosition());
    property->acceptContextMenuEvent();
}

void PropertyBrowser::onContextMenuHidden() {
    Menu *menu = dynamic_cast<Menu *>(sender());
    if(!menu) {
        return;
    }

    disconnect(menu, _SIGNAL(aboutToHide()), this, _SLOT(onContextMenuHidden()));
    disconnect(menu, _SIGNAL(destroyed()), this, _SLOT(onContextMenuDestroyed()));
    if(m_currentEditor && menu->parentWidget() != m_currentEditor) {
        menu->setParent(m_currentEditor);
    }
    if(m_contextMenu == menu) {
        m_contextMenu = nullptr;
    }
}

void PropertyBrowser::onContextMenuDestroyed() {
    if(sender() == m_contextMenu) {
        m_contextMenu = nullptr;
    }
}
