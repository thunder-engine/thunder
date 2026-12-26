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
#include "settings.h"

#include <file.h>
#include <json.h>
#include <log.h>
#include <standardpaths.h>

#define EDITOR_NAME "WorldEditor"

namespace {
    TString settingsDirectoryPath() {
        const TString directory = StandardPaths::appendOrganizationAndApp(
                    StandardPaths::writableLocation(StandardPaths::ConfigLocation),
                    COMPANY_NAME,
                    EDITOR_NAME);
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

    bool readSettingsFile(VariantMap &settings) {
        File file(settingsFilePath());
        if(file.open(File::Read)) {
            TString data(file.readAll());
            file.close();
            settings = Json::load(data).toMap();
            return true;
        }
        return false;
    }

    bool writeSettingsFile(const VariantMap &settings) {
        TString dir = settingsDirectoryPath();
        if(!File::exists(dir) && !File::mkPath(dir)) {
            aError() << "Unable to create settings directory:" << dir;
            return false;
        }

        File file(settingsFilePath());
        if(file.open(File::Write)) {
            file.write(Json::save(settings, 0));
            file.close();
            return true;
        }
        return false;
    }

    bool writeProjectSettingsFile(const TString &projectId, const Variant &data) {
        TString path = projectSettingsFilePath(projectId);
        if(path.isEmpty()) {
            return false;
        }

        TString dir = settingsDirectoryPath();
        if(!File::exists(dir) && !File::mkPath(dir)) {
            aError() << "Unable to create settings directory:" << dir;
            return false;
        }

        File file(path);
        if(file.open(File::Write)) {
            file.write(Json::save(data, 0));
            file.close();
            return true;
        }
        return false;
    }
}

Variant Settings::value(const TString &key, const Variant &defaultValue) {
    VariantMap settings;
    if(!readSettingsFile(settings)) {
        return defaultValue;
    }

    auto it = settings.find(key);
    if(it != settings.end()) {
        return it->second;
    }
    return defaultValue;
}

void Settings::setValue(const TString &key, const Variant &value) {
    VariantMap settings;
    readSettingsFile(settings);
    settings[key] = value;
    writeSettingsFile(settings);
}

Variant Settings::projectValue(const TString &projectId) {
    TString path = projectSettingsFilePath(projectId);
    if(path.isEmpty()) {
        return Variant();
    }

    File file(path);
    if(file.open(File::Read)) {
        TString data(file.readAll());
        file.close();
        return Json::load(data);
    }
    return Variant();
}

void Settings::setProjectValue(const TString &projectId, const Variant &value) {
    writeProjectSettingsFile(projectId, value);
}

void Settings::setWindowGeometry(const TString &key, const WindowGeometry &geometry) {
    VariantMap geo;
    geo["x"] = geometry.x;
    geo["y"] = geometry.y;
    geo["width"] = geometry.width;
    geo["height"] = geometry.height;
    geo["maximized"] = geometry.maximized;
    geo["fullScreen"] = geometry.fullScreen;

    setValue(key, Variant(geo));
}

bool Settings::windowGeometry(const TString &key, WindowGeometry &geometry) {
    Variant value = Settings::value(key);
    if(value.type() != MetaType::VARIANTMAP) {
        return false;
    }

    VariantMap map = value.toMap();
    auto it = map.find("x");
    if(it != map.end()) geometry.x = it->second.toInt();
    it = map.find("y");
    if(it != map.end()) geometry.y = it->second.toInt();
    it = map.find("width");
    if(it != map.end()) geometry.width = it->second.toInt();
    it = map.find("height");
    if(it != map.end()) geometry.height = it->second.toInt();
    it = map.find("maximized");
    if(it != map.end()) geometry.maximized = it->second.toBool();
    it = map.find("fullScreen");
    if(it != map.end()) geometry.fullScreen = it->second.toBool();

    return true;
}
