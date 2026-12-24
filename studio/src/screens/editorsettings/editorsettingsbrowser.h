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
#ifndef EDITORSETTINGSBROWSER_H
#define EDITORSETTINGSBROWSER_H

#include <widget.h>

#include <vector>

#include "pluginmodel.h"

class Button;
class EditorSettings;
class Frame;
class Layout;
class PropertyBrowser;

class EditorSettingsBrowser : public Widget {
    A_OBJECT(EditorSettingsBrowser, Widget, Editor)

    A_METHODS(
        A_SLOT(EditorSettingsBrowser::onGroupClicked),
        A_SLOT(EditorSettingsBrowser::onSettingsUpdated)
    )
    A_NOENUMS()
    A_NOPROPERTIES()

public:
    EditorSettingsBrowser();

    void init(EditorSettings *settings);

protected:
    void composeComponent() override;

private:
    void onGroupClicked();
    void onSettingsUpdated(const TString &property, Variant value);

private:
    Frame *m_groupPanel;
    Layout *m_groupLayout;
    PropertyBrowser *m_propertyBrowser;
    EditorSettings *m_settings;
    PluginSettings m_pluginSettings;
    std::vector<Button *> m_groupButtons;
};

#endif // EDITORSETTINGSBROWSER_H
