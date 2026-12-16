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
#ifndef NAVIGATIONPANEL_H
#define NAVIGATIONPANEL_H

#include <editor/editorgadget.h>

#include <navigationsystem.h>

class Button;
class ComboBox;
class Label;
class Layout;
class LineEdit;
class Menu;
class Slider;

class NavigationPanel : public EditorGadget {
    A_OBJECT(NavigationPanel, EditorGadget, Editor)
    A_METHODS(
        A_SLOT(NavigationPanel::onAddType),
        A_SLOT(NavigationPanel::onRemoveType),
        A_SLOT(NavigationPanel::onTypeSelected),
        A_SLOT(NavigationPanel::onAgentTypeChanged),
        A_SLOT(NavigationPanel::onSlopeChanged)
    )
    A_NOENUMS()
    A_NOPROPERTIES()

public:
    NavigationPanel();

private:
    void loadSettings();
    void saveSettings();
    void updateEditor(bool rebuildTypeMenu = true);
    void updateAgentType();
    Widget *addField(Layout *layout, const TString &name, const TString &title);

    void onAddType();
    void onRemoveType();
    void onTypeSelected(int index);
    void onAgentTypeChanged();
    void onSlopeChanged(int value);

    void onUpdated() override {}
    void onSelectionChanged() override {}
    void onObjectsChanged(const TString &property, Variant value) override;

private:
    std::vector<AgentType> m_agentTypes;
    ComboBox *m_typeButton;
    Button *m_addButton;
    Button *m_removeButton;
    Menu *m_typeMenu;
    LineEdit *m_name;
    LineEdit *m_radius;
    LineEdit *m_height;
    LineEdit *m_step;
    Slider *m_slope;
    Label *m_slopeValue;
    int m_currentType;
    bool m_updating;
};

#endif // NAVIGATIONPANEL_H
