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
#include "navigationpanel.h"

#include <button.h>
#include <combobox.h>
#include <engine.h>
#include <label.h>
#include <layout.h>
#include <lineedit.h>
#include <log.h>
#include <menu.h>
#include <progressbar.h>
#include <slider.h>

#include <editor.h>
#include <editor/projectsettings.h>

NavigationPanel::NavigationPanel() :
        m_typeButton(nullptr),
        m_addButton(nullptr),
        m_removeButton(nullptr),
        m_typeMenu(nullptr),
        m_name(nullptr),
        m_radius(nullptr),
        m_height(nullptr),
        m_step(nullptr),
        m_slope(nullptr),
        m_slopeValue(nullptr),
        m_currentType(0),
        m_updating(false) {
    setName("Navigation");

    Layout *rootLayout = new Layout;
    rootLayout->setOrientation(Widget::Vertical);
    rootLayout->setSpacing(2);
    setLayout(rootLayout);

    Widget *typeRow = Widget::createWidget<Widget>("AgentTypeRow", this);
    typeRow->setHorizontalPolicy(Widget::Expanding);
    typeRow->setVerticalPolicy(Widget::Preferred);

    Layout *typeLayout = new Layout;
    typeLayout->setOrientation(Widget::Horizontal);
    typeLayout->setSpacing(2);
    typeRow->setLayout(typeLayout);

    m_typeButton = Widget::createWidget<ComboBox>("AgentType", typeRow);
    m_typeButton->setSize(Vector2(0.0f, 24.0f));
    m_typeButton->setHorizontalPolicy(Widget::Expanding);
    m_typeButton->setVerticalPolicy(Widget::Fixed);

    m_addButton = Widget::createWidget<Button>("AddAgentType", typeRow);
    m_addButton->setIcon(Engine::loadResource<Sprite>(".engine/ui.png/Plus"));
    m_addButton->setIconSize(Vector2(12.0f));
    m_addButton->setSize(Vector2(24.0f));
    m_addButton->setHorizontalPolicy(Widget::Preferred);
    m_addButton->setVerticalPolicy(Widget::Fixed);

    m_removeButton = Widget::createWidget<Button>("RemoveAgentType", typeRow);
    m_removeButton->setIcon(Engine::loadResource<Sprite>(".engine/ui.png/Minus"));
    m_removeButton->setIconSize(Vector2(12.0f));
    m_removeButton->setSize(Vector2(24.0f));
    m_removeButton->setHorizontalPolicy(Widget::Preferred);
    m_removeButton->setVerticalPolicy(Widget::Fixed);

    typeLayout->addWidget(m_typeButton);
    typeLayout->addWidget(m_addButton);
    typeLayout->addWidget(m_removeButton);
    rootLayout->addWidget(typeRow);

    m_typeMenu = m_typeButton->findChild<Menu *>();
    if(!m_typeMenu) {
        aError() << "Unable to create the agent type selection menu.";
    } else {
        connect(m_typeMenu, _SIGNAL(triggered(int)), this, _SLOT(onTypeSelected(int)));
    }
    connect(m_addButton, _SIGNAL(clicked()), this, _SLOT(onAddType()));
    connect(m_removeButton, _SIGNAL(clicked()), this, _SLOT(onRemoveType()));

    Widget *nameRow = addField(rootLayout, "AgentNameRow", "Name");
    m_name = Widget::createWidget<LineEdit>("AgentName", nameRow);
    m_name->setHorizontalPolicy(Widget::Expanding);
    m_name->setVerticalPolicy(Widget::Preferred);

    Widget *radiusRow = addField(rootLayout, "AgentRadiusRow", "Radius");
    m_radius = Widget::createWidget<LineEdit>("AgentRadius", radiusRow);
    m_radius->setHorizontalPolicy(Widget::Expanding);
    m_radius->setVerticalPolicy(Widget::Preferred);

    Widget *heightRow = addField(rootLayout, "AgentHeightRow", "Height");
    m_height = Widget::createWidget<LineEdit>("AgentHeight", heightRow);
    m_height->setHorizontalPolicy(Widget::Expanding);
    m_height->setVerticalPolicy(Widget::Preferred);

    Widget *stepRow = addField(rootLayout, "AgentStepRow", "Step Height");
    m_step = Widget::createWidget<LineEdit>("AgentStep", stepRow);
    m_step->setHorizontalPolicy(Widget::Expanding);
    m_step->setVerticalPolicy(Widget::Preferred);

    Widget *slopeRow = addField(rootLayout, "AgentSlopeRow", "Max Slope");
    Widget *slopeControls = Widget::createWidget<Widget>("AgentSlopeControls", slopeRow);
    slopeControls->setHorizontalPolicy(Widget::Expanding);
    slopeControls->setVerticalPolicy(Widget::Preferred);
    Layout *slopeLayout = new Layout;
    slopeLayout->setOrientation(Widget::Horizontal);
    slopeLayout->setSpacing(4);
    slopeControls->setLayout(slopeLayout);

    m_slope = Widget::createWidget<Slider>("AgentSlope", slopeControls);
    m_slope->setMinimum(0);
    m_slope->setMaximum(60);
    m_slope->setSize(Vector2(100.0f, 20.0f));
    m_slope->setMinimumSize(Vector2(80.0f, 20.0f));
    m_slope->setHorizontalPolicy(Widget::Expanding);
    if(m_slope->background()) {
        m_slope->background()->setBackgroundColor(Vector4(0.24f, 0.24f, 0.24f, 1.0f));
    }
    m_slopeValue = Widget::createWidget<Label>("AgentSlopeValue", slopeControls);
    m_slopeValue->setSize(Vector2(40.0f, 20.0f));
    m_slopeValue->setAlign(Alignment::Center | Alignment::Middle);
    m_slopeValue->setHorizontalPolicy(Widget::Fixed);
    slopeLayout->addWidget(m_slope);
    slopeLayout->addWidget(m_slopeValue);

    connect(m_name, _SIGNAL(editingFinished()), this, _SLOT(onAgentTypeChanged()));
    connect(m_radius, _SIGNAL(editingFinished()), this, _SLOT(onAgentTypeChanged()));
    connect(m_height, _SIGNAL(editingFinished()), this, _SLOT(onAgentTypeChanged()));
    connect(m_step, _SIGNAL(editingFinished()), this, _SLOT(onAgentTypeChanged()));
    connect(m_slope, _SIGNAL(valueChanged(int)), this, _SLOT(onSlopeChanged(int)));

    loadSettings();
}

void NavigationPanel::loadSettings() {
    VariantMap navigation = Editor::project()->property("navigation").toMap();
    auto it = navigation.find("navmesh");
    if(it != navigation.end()) {
        for(const Variant &item : it->second.toList()) {
            VariantMap data = item.toMap();
            if(data.empty()) {
                continue;
            }

            AgentType type;
            type.name = data["name"].toString();
            type.height = data["height"].toFloat();
            type.radius = data["radius"].toFloat();
            type.maxClimb = data["maxClimb"].toFloat();
            type.maxSlope = data["maxSlope"].toFloat();
            m_agentTypes.push_back(type);
        }
    }

    if(m_agentTypes.empty()) {
        m_agentTypes.push_back(AgentType());
    }

    for(size_t i = 0; i < m_agentTypes.size(); i++) {
        NavigationSystem::setAgentType(static_cast<int>(i), m_agentTypes[i]);
    }
    updateEditor();
}

void NavigationPanel::saveSettings() {
    VariantList types;
    for(const AgentType &type : m_agentTypes) {
        types.push_back(VariantMap({
            {"name", type.name},
            {"height", type.height},
            {"radius", type.radius},
            {"maxClimb", type.maxClimb},
            {"maxSlope", type.maxSlope}
        }));
    }

    VariantMap navigation = Editor::project()->property("navigation").toMap();
    navigation["navmesh"] = types;
    Editor::project()->setProperty("navigation", navigation);
    Editor::project()->saveSettings();

    for(size_t i = 0; i < m_agentTypes.size(); i++) {
        NavigationSystem::setAgentType(static_cast<int>(i), m_agentTypes[i]);
    }
}

void NavigationPanel::updateEditor(bool rebuildTypeMenu) {
    m_updating = true;
    if(m_typeMenu) {
        if(rebuildTypeMenu) {
            m_typeMenu->clear();
            for(size_t i = 0; i < m_agentTypes.size(); i++) {
                m_typeMenu->addAction(m_agentTypes[i].name);
            }
        }
        for(size_t i = 0; i < m_agentTypes.size(); i++) {
            m_typeMenu->setItemState(static_cast<int>(i), true, true, static_cast<int>(i) == m_currentType);
        }
    }

    if(m_agentTypes.empty()) {
        m_updating = false;
        return;
    }

    m_currentType = CLAMP(m_currentType, 0, static_cast<int>(m_agentTypes.size()) - 1);
    const AgentType &type = m_agentTypes[m_currentType];
    m_typeButton->setText(type.name);
    m_name->setText(type.name);
    m_radius->setText(TString::number(type.radius));
    m_height->setText(TString::number(type.height));
    m_step->setText(TString::number(type.maxClimb));
    m_slope->setValue(static_cast<int>(type.maxSlope));
    m_slopeValue->setText(TString::number(m_slope->value()));
    m_removeButton->setEnabled(m_agentTypes.size() > 1);
    m_updating = false;
}

void NavigationPanel::updateAgentType() {
    if(m_updating || m_currentType < 0 || m_currentType >= static_cast<int>(m_agentTypes.size())) {
        return;
    }

    AgentType &type = m_agentTypes[m_currentType];
    type.name = m_name->text().toStdString();
    type.radius = m_radius->text().toFloat();
    type.height = m_height->text().toFloat();
    type.maxClimb = m_step->text().toFloat();
    type.maxSlope = m_slope->value();

    m_typeButton->setText(type.name);
    if(m_typeMenu) {
        m_typeMenu->setItemText(m_currentType, type.name);
    }
    saveSettings();
}

void NavigationPanel::onAddType() {
    AgentType type;
    type.name = TString("Agent ") + std::to_string(m_agentTypes.size());
    m_agentTypes.push_back(type);
    m_currentType = static_cast<int>(m_agentTypes.size()) - 1;
    updateEditor();
    saveSettings();
}

void NavigationPanel::onRemoveType() {
    if(m_agentTypes.size() <= 1 || m_currentType < 0 ||
       m_currentType >= static_cast<int>(m_agentTypes.size())) {
        return;
    }

    m_agentTypes.erase(m_agentTypes.begin() + m_currentType);
    m_currentType = MIN(m_currentType, static_cast<int>(m_agentTypes.size()) - 1);
    updateEditor();
    saveSettings();
}

void NavigationPanel::onTypeSelected(int index) {
    if(index < 0 || index >= static_cast<int>(m_agentTypes.size())) {
        return;
    }

    m_currentType = index;
    updateEditor(false);
}

void NavigationPanel::onAgentTypeChanged() {
    updateAgentType();
}

void NavigationPanel::onSlopeChanged(int value) {
    m_slopeValue->setText(TString::number(value));
    updateAgentType();
}

void NavigationPanel::onObjectsChanged(const TString &property, Variant value) {
    A_UNUSED(property);
    A_UNUSED(value);
}

Widget *NavigationPanel::addField(Layout *layout, const TString &name, const TString &title) {
    Widget *row = Widget::createWidget<Widget>(name, this);
    row->setHorizontalPolicy(Widget::Expanding);
    row->setVerticalPolicy(Widget::Preferred);

    Layout *rowLayout = new Layout;
    rowLayout->setOrientation(Widget::Horizontal);
    rowLayout->setSpacing(2);
    row->setLayout(rowLayout);

    Label *label = Widget::createWidget<Label>(name + "Label", row);
    label->setText(Engine::translate(title.data()));
    label->setSize(Vector2(100.0f, 20.0f));
    label->setHorizontalPolicy(Widget::Preferred);
    label->setVerticalPolicy(Widget::Preferred);

    rowLayout->addWidget(label);
    layout->addWidget(row);
    return row;
}
