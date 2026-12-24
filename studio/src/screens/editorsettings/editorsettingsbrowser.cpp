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
#include "editorsettingsbrowser.h"

#include <button.h>
#include <frame.h>
#include <layout.h>

#include <editor/editorsettings.h>

#include "screens/propertybrowser/propertybrowser.h"

#include <log.h>

#include <set>

EditorSettingsBrowser::EditorSettingsBrowser() :
        m_groupPanel(nullptr),
        m_groupLayout(nullptr),
        m_propertyBrowser(nullptr),
        m_settings(nullptr) {

    setIcon(Engine::loadResource<Sprite>(".editor/editor.png/Eqalizer"));
}

void EditorSettingsBrowser::composeComponent() {
    Widget::composeComponent();

    Layout *rootLayout = new Layout;
    rootLayout->setOrientation(Widget::Horizontal);
    rootLayout->setSpacing(4);
    setLayout(rootLayout);

    m_groupPanel = Widget::createWidget<Frame>("EditorSettingsGroups", this);
    if(!m_groupPanel) {
        aError() << "Unable to create the Editor Settings group panel.";
        return;
    }
    m_groupPanel->setSize(Vector2(160.0f, 0.0f));
    m_groupPanel->setHorizontalPolicy(Widget::Fixed);
    m_groupPanel->setVerticalPolicy(Widget::Expanding);
    m_groupLayout = new Layout;
    m_groupLayout->setOrientation(Widget::Vertical);
    m_groupLayout->setSpacing(2);
    m_groupPanel->setLayout(m_groupLayout);
    rootLayout->addWidget(m_groupPanel);

    m_propertyBrowser = Widget::createWidget<PropertyBrowser>("EditorSettingsProperties", this);
    if(!m_propertyBrowser) {
        aError() << "Unable to create the Editor Settings property browser.";
        return;
    }
    m_propertyBrowser->setHorizontalPolicy(Widget::Expanding);
    m_propertyBrowser->setVerticalPolicy(Widget::Expanding);
    rootLayout->addWidget(m_propertyBrowser);
    connect(m_propertyBrowser, _SIGNAL(objectsChanged(TString,Variant)),
            this, _SLOT(onSettingsUpdated(TString,Variant)));
}

void EditorSettingsBrowser::init(EditorSettings *settings) {
    if(!settings || !m_groupLayout || !m_propertyBrowser) {
        aError() << "Unable to initialize the Editor Settings browser.";
        return;
    }

    m_settings = settings;
    m_propertyBrowser->setObject(settings);

    for(Button *button : m_groupButtons) {
        m_groupLayout->removeWidget(button);
        button->setParent(nullptr);
        button->deleteLater();
    }
    m_groupButtons.clear();

    std::set<TString> groups;
    for(const TString &name : settings->dynamicPropertyNames()) {
        if(name.isEmpty() || name.front() == '_') {
            continue;
        }
        const int separator = name.indexOf('/');
        if(separator > 0) {
            groups.insert(name.left(separator));
        }
    }
    if(groups.empty()) {
        groups.insert("General");
    }
    groups.insert("Plugins");

    for(const TString &group : groups) {
        Button *button = Widget::createWidget<Button>(group, m_groupPanel);
        if(!button) {
            aError() << "Unable to create Editor Settings group" << group;
            continue;
        }
        button->setText(group);
        button->setSize(Vector2(0.0f, 26.0f));
        button->setHorizontalPolicy(Widget::Expanding);
        button->setVerticalPolicy(Widget::Fixed);
        button->setCheckable(true);
        m_groupLayout->addWidget(button);
        connect(button, _SIGNAL(clicked()), this, _SLOT(onGroupClicked()));
        m_groupButtons.push_back(button);
    }

    if(!m_groupButtons.empty()) {
        m_groupButtons.front()->setChecked(true);
        m_propertyBrowser->setGroup(m_groupButtons.front()->name());
    }
}

void EditorSettingsBrowser::onGroupClicked() {
    Button *selected = dynamic_cast<Button *>(sender());
    if(!selected || !m_propertyBrowser) {
        return;
    }

    for(Button *button : m_groupButtons) {
        button->setChecked(button == selected);
    }

    if(selected->name() == "Plugins") {
        m_pluginSettings.refresh();
        m_propertyBrowser->setObject(&m_pluginSettings);
        m_propertyBrowser->setVisible(true);
        m_propertyBrowser->setGroup("Plugins");
        return;
    }
    m_propertyBrowser->setObject(m_settings);
    m_propertyBrowser->setVisible(true);
    m_propertyBrowser->setGroup(selected->name());
}

void EditorSettingsBrowser::onSettingsUpdated(const TString &property, Variant value) {
    const int separator = property.indexOf("::");
    const TString name = separator >= 0 ?
                property.mid(separator + 2, property.length() - separator - 2) : property;
    if(name.startsWith("Plugins/")) {
        m_pluginSettings.setValue(name, value);
        return;
    }
    if(m_settings) {
        m_settings->setValue(name, value);
    }
}
