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
#ifndef EDITORSETTINGS_H
#define EDITORSETTINGS_H

#include <cstdint>

#include <editor.h>
#include <variant.h>

class EDITOR_EXPORT EditorSettings : public Object {
    A_OBJECT(EditorSettings, Object, Editor)

    A_METHODS(
        A_SIGNAL(EditorSettings::updated)
    )

public:
    struct WindowGeometry {
        int32_t x = 0;
        int32_t y = 0;
        int32_t width = 0;
        int32_t height = 0;
        bool maximized = false;
        bool fullScreen = false;
    };

    EditorSettings();

    void registerValue(const TString &name, const Variant &value, const TString &annotation = TString());

    Variant value(const TString &name);
    void setValue(const TString &name, const Variant &value);

    void setProperty(const char *name, const Variant &value) override;
    Variant projectValue(const TString &projectId);
    void setProjectValue(const TString &projectId, const Variant &value);

    void setWindowGeometry(const TString &name, const WindowGeometry &geometry);
    bool windowGeometry(const TString &name, WindowGeometry &geometry);

    void loadSettings();
    void saveSettings();

    TString propertyTag(const TString &hint, const TString &tag) const;

public: // signals
    void updated();

private:
    VariantMap m_settings;
    VariantMap m_launcherSettings;
    VariantMap m_windowSettings;
    static EditorSettings *m_pInstance;

};

#endif // EDITORSETTINGS_H
