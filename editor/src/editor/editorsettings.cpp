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
#include "editorsettings.h"

#include <file.h>
#include <json.h>
#include <log.h>
#include <standardpaths.h>
#include <url.h>

#define STUDIO_NAME "Studio"

namespace {
    const TString gEditorSection("editor");
    const TString gLauncherSection("launcher");
    const TString gWindowSection("window");

    TString settingsDirectoryPath() {
        const TString directory = StandardPaths::appendOrganizationAndApp(
                    StandardPaths::writableLocation(StandardPaths::ConfigLocation),
                    COMPANY_NAME,
                    STUDIO_NAME);
        return directory;
    }

    TString settingsFilePath() {
        return settingsDirectoryPath() + "/settings.json";
    }

    TString projectSettingsFilePath(const TString &projectId) {
        if(projectId.isEmpty()) {
            return TString();
        }
        return settingsDirectoryPath() + "/" + projectId + ".json";
    }

    enum class SettingsFileState {
        Missing,
        Loaded,
        Error
    };

    SettingsFileState readSettingsFile(VariantMap &settings) {
        const TString path = settingsFilePath();
        if(!File::exists(path)) {
            settings.clear();
            return SettingsFileState::Missing;
        }

        File file(path);
        if(!file.open(File::Read)) {
            aWarning() << "Unable to read settings file:" << path.toStdString();
            return SettingsFileState::Error;
        }

        const Variant parsed = Json::load(TString(file.readAll()));
        if(parsed.type() != MetaType::VARIANTMAP) {
            aWarning() << "Unable to parse settings file:" << path.toStdString();
            return SettingsFileState::Error;
        }
        settings = parsed.toMap();
        return SettingsFileState::Loaded;
    }

    bool writeJsonFile(const TString &path, const Variant &value, const char *description) {
        if(!value.isValid()) {
            aWarning() << "Unable to serialize invalid" << description << "data.";
            return false;
        }
        const TString directory = Url(path).absoluteDir();
        if(!File::isDir(directory) && !File::mkPath(directory)) {
            aWarning() << "Unable to create" << description << "directory:" << directory.toStdString();
            return false;
        }

        File file(path);
        if(!file.open(File::Write)) {
            aWarning() << "Unable to write" << description << "file:" << path.toStdString();
            return false;
        }
        const TString serialized = Json::save(value, 0);
        if(file.write(serialized) != serialized.length()) {
            aWarning() << "Unable to save" << description << "file:" << path.toStdString();
            return false;
        }
        return true;
    }

    bool writeSettingsFile(const VariantMap &settings) {
        return writeJsonFile(settingsFilePath(), Variant(settings), "settings");
    }

    bool writeProjectSettingsFile(const TString &projectId, const Variant &value) {
        const TString path = projectSettingsFilePath(projectId);
        if(path.isEmpty()) {
            aWarning() << "Unable to save project settings for invalid project ID:"
                       << projectId.toStdString();
            return false;
        }
        return writeJsonFile(path, value, "project settings");
    }

    Variant readProjectSettingsFile(const TString &path, bool &exists) {
        exists = File::exists(path);
        if(!exists) {
            return Variant();
        }
        File file(path);
        if(!file.open(File::Read)) {
            aWarning() << "Unable to read project settings file:" << path.toStdString();
            return Variant();
        }
        const Variant parsed = Json::load(TString(file.readAll()));
        if(parsed.type() != MetaType::VARIANTLIST && parsed.type() != MetaType::VARIANTMAP) {
            aWarning() << "Unable to parse project settings file:" << path.toStdString();
            return Variant();
        }
        return parsed;
    }
}

EditorSettings *EditorSettings::m_pInstance = nullptr;

EditorSettings::EditorSettings() {

}

Variant EditorSettings::value(const TString &name) {
    // Check editor settings first
    auto it = m_settings.find(name);
    if(it != m_settings.end()) {
        return it->second;
    }
    
    // Check launcher settings
    it = m_launcherSettings.find(name);
    if(it != m_launcherSettings.end()) {
        return it->second;
    }
    
    return Variant();
}

void EditorSettings::registerValue(const TString &name, const Variant &defaultValue, const TString &tag) {
    auto it = m_settings.find(name);
    if(it == m_settings.end()) {
        // Value not found, set default
        m_settings[name] = defaultValue;
    }
}

void EditorSettings::setValue(const TString &name, const Variant &value) {
    // Check if the value exists in launcher settings
    auto launcherIt = m_launcherSettings.find(name);
    if(launcherIt != m_launcherSettings.end()) {
        if(!value.isValid()) {
            m_launcherSettings.erase(launcherIt);
        } else {
            launcherIt->second = value;
        }
        updated();
        return;
    }
    
    // Otherwise, use editor settings
    if(!value.isValid()) {
        m_settings.erase(name);
    } else {
        m_settings[name] = value;
    }
    updated();
}

Variant EditorSettings::projectValue(const TString &projectId) {
    const TString path = projectSettingsFilePath(projectId);
    if(path.isEmpty()) {
        aWarning() << "Unable to read project settings for invalid project ID:"
                   << projectId.toStdString();
        return Variant();
    }

    bool exists = false;
    Variant value = readProjectSettingsFile(path, exists);
    if(exists) {
        return value;
    }

    return Variant();
}

void EditorSettings::setProjectValue(const TString &projectId, const Variant &value) {
    if(value.type() != MetaType::VARIANTLIST && value.type() != MetaType::VARIANTMAP) {
        aWarning() << "Unable to save project settings with unsupported JSON type for ID:"
                   << projectId.toStdString();
        return;
    }
    writeProjectSettingsFile(projectId, value);
}

void EditorSettings::setWindowGeometry(const TString &name, const WindowGeometry &geometry) {
    if(geometry.width <= 0 || geometry.height <= 0) {
        aWarning() << "Unable to save invalid window geometry for key:" << name.toStdString();
        return;
    }

    // Write simplified format: m_windowSettings["windows"][name] is a map
    VariantMap windowsMap;
    auto windowsIt = m_windowSettings.find("windows");
    if(windowsIt != m_windowSettings.end() && windowsIt->second.type() == MetaType::VARIANTMAP) {
        windowsMap = windowsIt->second.toMap();
    }

    VariantMap geometryMap;
    geometryMap["x"] = geometry.x;
    geometryMap["y"] = geometry.y;
    geometryMap["width"] = geometry.width;
    geometryMap["height"] = geometry.height;
    geometryMap["maximized"] = geometry.maximized;
    geometryMap["fullScreen"] = geometry.fullScreen;

    windowsMap[name] = Variant(geometryMap);
    m_windowSettings["windows"] = Variant(windowsMap);
}

bool EditorSettings::windowGeometry(const TString &name, WindowGeometry &geometry) {
    // Read simplified format: m_windowSettings["windows"] is a map
    auto windowsIt = m_windowSettings.find("windows");
    if(windowsIt == m_windowSettings.end() || windowsIt->second.type() != MetaType::VARIANTMAP) {
        return false;
    }

    const VariantMap windowsMap = windowsIt->second.toMap();
    auto geometryIt = windowsMap.find(name);
    if(geometryIt == windowsMap.end() || geometryIt->second.type() != MetaType::VARIANTMAP) {
        return false;
    }

    const VariantMap geometryData = geometryIt->second.toMap();
    auto x = geometryData.find("x");
    auto y = geometryData.find("y");
    auto width = geometryData.find("width");
    auto height = geometryData.find("height");
    auto maximized = geometryData.find("maximized");
    auto fullScreen = geometryData.find("fullScreen");

    if(x == geometryData.end() || y == geometryData.end() ||
       width == geometryData.end() || height == geometryData.end() ||
       maximized == geometryData.end() || fullScreen == geometryData.end()) {
        return false;
    }

    geometry.x = x->second.toInt();
    geometry.y = y->second.toInt();
    geometry.width = width->second.toInt();
    geometry.height = height->second.toInt();
    geometry.maximized = maximized->second.toBool();
    geometry.fullScreen = fullScreen->second.toBool();
    return geometry.width > 0 && geometry.height > 0;
}

void EditorSettings::loadSettings() {
    VariantMap settings;
    const SettingsFileState fileState = readSettingsFile(settings);
    if(fileState == SettingsFileState::Error) {
        return;
    }

    // Read simplified format: settings["editor"] is a map of key-value pairs
    auto it = settings.find(gEditorSection);
    if(it != settings.end() && it->second.type() == MetaType::VARIANTMAP) {
        m_settings = it->second.toMap();
    }

    // Read launcher settings
    auto launcherIt = settings.find(gLauncherSection);
    if(launcherIt != settings.end() && launcherIt->second.type() == MetaType::VARIANTMAP) {
        m_launcherSettings = launcherIt->second.toMap();
    }

    // Read window settings
    auto windowIt = settings.find(gWindowSection);
    if(windowIt != settings.end() && windowIt->second.type() == MetaType::VARIANTMAP) {
        m_windowSettings = windowIt->second.toMap();
    }
}

void EditorSettings::saveSettings() {
    VariantMap settings;
    const SettingsFileState fileState = readSettingsFile(settings);
    if(fileState == SettingsFileState::Error) {
        return;
    }

    // Write simplified format: settings["editor"] is a map of key-value pairs
    settings[gEditorSection] = Variant(m_settings);
    
    // Write launcher settings
    if(!m_launcherSettings.empty()) {
        settings[gLauncherSection] = Variant(m_launcherSettings);
    }
    
    // Write window settings
    if(!m_windowSettings.empty()) {
        settings[gWindowSection] = Variant(m_windowSettings);
    }
    
    writeSettingsFile(settings);
}

TString EditorSettings::propertyTag(const TString &hint, const TString &tag) const {
    StringList list(hint.split(','));
    for(TString it : list) {
        int index = it.indexOf(tag);
        if(index > -1) {
            return it.remove(tag);
        }
    }
    return TString();
}

void EditorSettings::setProperty(const char *name, const Variant &value) {
    Object::setProperty(name, value);
    setValue(TString(name), value);
}

void EditorSettings::updated() {
    emitSignal(_SIGNAL(updated()));
}
