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
#ifndef EDITORSETTINGSPLUGINMODEL_H
#define EDITORSETTINGSPLUGINMODEL_H

#include <editor/editorsettings.h>

#include <map>

class PluginSettings : public EditorSettings {
    A_OBJECT(PluginSettings, EditorSettings, Editor)

    A_NOENUMS()
    A_NOPROPERTIES()

public:
    PluginSettings();

    void refresh();
    void setProperty(const char *name, const Variant &value) override;

private:
    std::map<TString, int> m_pluginIndexes;
};

#endif // EDITORSETTINGSPLUGINMODEL_H
