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
#ifndef PROPERTYBROWSER_H
#define PROPERTYBROWSER_H

#include <editor/editorgadget.h>
#include <object.h>

#include <vector>

class AbstractScrollArea;
class AssetEditor;
class Foldout;
class LineEdit;
class Menu;
class PropertyEdit;
class Widget;

class PropertyBrowser : public EditorGadget {
    A_OBJECT(PropertyBrowser, EditorGadget, Editor)

    A_METHODS(
        A_SLOT(PropertyBrowser::onEditorDestroyed),
        A_SLOT(PropertyBrowser::onEditorSelectionChanged),
        A_SLOT(PropertyBrowser::onSelectionChanged),
        A_SLOT(PropertyBrowser::onUpdated),
        A_SLOT(PropertyBrowser::onObjectsChanged),
        A_SLOT(PropertyBrowser::onObjectSelected),
        A_SLOT(PropertyBrowser::onSearchChanged),
        A_SLOT(PropertyBrowser::onPropertyToggled),
        A_SLOT(PropertyBrowser::onCustomPropertyChanged),
        A_SLOT(PropertyBrowser::onFoldoutExpanded),
        A_SLOT(PropertyBrowser::setTopWidget),
        A_SLOT(PropertyBrowser::onAreaContextMenuRequested),
        A_SLOT(PropertyBrowser::onContextMenuHidden),
        A_SLOT(PropertyBrowser::onContextMenuDestroyed)
    )
    A_NOENUMS()
    A_NOPROPERTIES()

public:
    PropertyBrowser();
    ~PropertyBrowser() override;

    void setCurrentEditor(AssetEditor *editor) override;
    Object::ObjectList selected() override;
    void onSelectionChanged() override;
    void onUpdated() override;
    void onObjectsChanged(const TString &property, Variant value) override;
    void onObjectSelected(Object *object);
    void setObject(Object *object);
    void setGroup(const TString &group);
    void setTopWidget(Widget *widget);

protected:
    void composeComponent() override;
    void update(const Vector2 &pos) override;

private:
    struct DynamicPropertyState {
        TString name;
        uint32_t type;
        TString typeName;
        TString hints;
        bool common;

        bool operator==(const DynamicPropertyState &other) const {
            return name == other.name && type == other.type && typeName == other.typeName &&
                   hints == other.hints && common == other.common;
        }
    };

    struct PropertyEditorState {
        PropertyEdit *editor;
        Variant value;
        bool mixed;
    };

    static void registerBuiltinPropertyEditors();
    static TString propertyEditorName(const TString &hints, uint32_t type, const TString &typeName);
    static TString displayName(const TString &name);

    void refresh();
    void rebuildProperties(const std::vector<Object::ObjectList> &groups,
                           const std::vector<DynamicPropertyState> &dynamic);
    void clearProperties();
    bool updatePropertyEditors();
    std::vector<Object::ObjectList> propertyObjectGroups() const;
    std::vector<DynamicPropertyState> dynamicProperties(
            const std::vector<Object::ObjectList> &groups) const;
    bool isPropertyEditorActive(PropertyEdit *editor) const;
    void addObjectProperties(const Object::ObjectList &objects);
    void addEditorSettingProperties(const Object::ObjectList &objects);
    bool addPropertyRows(Foldout *foldout, const Object::ObjectList &objects);
    bool addPropertyRow(Widget *parent, const Object::ObjectList &objects,
                        const TString &property, uint32_t type, const TString &typeName,
                        const TString &hints, bool readOnly,
                        const TString &displayName = TString());
    void addEnabledControl(Foldout *foldout, const Object::ObjectList &objects);
    void updateScrollRange();
    void commitProperty(const Object::ObjectList &objects, const TString &property, const Variant &value,
                        PropertyEdit *source = nullptr);
    bool matchesFilter(const TString &text) const;

    void onEditorSelectionChanged();
    void onEditorDestroyed();
    void onSearchChanged();
    void onPropertyToggled(bool checked);
    void onCustomPropertyChanged();
    void onFoldoutExpanded(bool expanded);

    void onAreaContextMenuRequested(const Vector2 &position);
    void onContextMenuHidden();
    void onContextMenuDestroyed();

private:
    LineEdit *m_search;
    AbstractScrollArea *m_scrollArea;
    Widget *m_scrollContent;
    Menu *m_contextMenu;
    TString m_appliedFilter;
    TString m_group;
    Widget *m_topWidget;
    Object::ObjectList m_selectedObjects;
    std::vector<Object::ObjectList> m_renderedObjectGroups;
    std::vector<DynamicPropertyState> m_renderedDynamicProperties;
    bool m_propertiesDirty;
    std::vector<PropertyEditorState> m_propertyEditors;
    PropertyEdit *m_committingEditor;
};

#endif // PROPERTYBROWSER_H
