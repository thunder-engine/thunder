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
#include "converters/animconverter.h"

#include <json.h>
#include <file.h>

#define FORMAT_VERSION 3

namespace {
    const char *gTracks("Tracks");
}

AnimImportSettings::AnimImportSettings() {
    setVersion(FORMAT_VERSION);
}

StringList AnimImportSettings::typeNames() const {
    return { MetaType::name<AnimationClip>() };
}

bool AnimImportSettings::isReadOnly() const {
    return false;
}

void AnimConverter::init() {
    AssetConverter::init();

    for(auto &it : suffixes()) {
        AssetConverterSettings::setDefaultImagePath(it, ":/Style/styles/dark/images/anim.svg");
        AssetConverterSettings::setDocumentIconPath(it, ".editor/documents.png/Animation");
    }
}

AssetConverter::ReturnCode AnimConverter::convertFile(AssetConverterSettings *settings) {
    File src(settings->source());
    if(src.open(File::Read)) {
        AnimationClip *clip = Engine::loadResource<AnimationClip>(settings->destination());
        if(clip == nullptr) {
            clip = Engine::objectCreate<AnimationClip>(settings->destination());
        }

        uint32_t uuid = settings->info().id;
        if(uuid == 0) {
            uuid = Engine::generateUUID();
            settings->info().id = uuid;
        }

        if(clip->uuid() != uuid) {
            Engine::replaceUUID(clip, uuid);
        }

        VariantMap map;
        map[gTracks] = readJson(src.readAll(), settings).toList();
        ResourceSystem::loadResourceData(clip, map);
        src.close();

        return settings->saveBinary(clip, settings->absoluteDestination());
    }

    return InternalError;
}

AssetConverterSettings *AnimConverter::createSettings() {
    return new AnimImportSettings();
}

Variant AnimConverter::readJson(const TString &data, AssetConverterSettings *settings) {
    Variant result = Json::load(data);

    bool update = false;
    switch(settings->currentVersion()) {
        case 0: toVersion1(result); update = true; [[fallthrough]];
        case 2: toVersion3(result); update = true;
        default: break;
    }

    if(update) {
        File src(settings->source());
        if(src.open(File::Write)) {
            src.write(Json::save(result, 0));
            src.close();
        }
    }

    return result;
}

void AnimConverter::toVersion1(Variant &variant) {
    PROFILE_FUNCTION();

    // Create all declared objects
    VariantList &objects = *(reinterpret_cast<VariantList *>(variant.data()));
    for(auto &it : objects) {
        VariantList &o = *(reinterpret_cast<VariantList *>(it.data()));
        if(o.size() >= 5) {
            auto i = o.begin();
            ++i;
            ++i;
            ++i;
            ++i;

            // Load base properties
            VariantMap &properties = *(reinterpret_cast<VariantMap *>((*i).data()));
            VariantMap propertiesNew;
            for(auto &prop : properties) {
                TString property(prop.first);

                property.replace("_Rotation", "quaternion");
                property[0] = std::tolower(property[0]);

                propertiesNew[property.toStdString()] = prop.second;
            }
            properties = propertiesNew;
        }
    }
}

void AnimConverter::toVersion3(Variant &variant) {
    PROFILE_FUNCTION();

    // Create all declared objects
    for(auto &trackIt : *(reinterpret_cast<VariantList *>(variant.data()))) {
        VariantList &trackData = *(reinterpret_cast<VariantList *>(trackIt.data()));
        auto i = trackData.begin();

        i++;
        i++;
        i++;

        for(auto &it : (*i).toList()) {
            VariantList &curveList = *(reinterpret_cast<VariantList *>(it.data()));
            auto t = curveList.begin();

            curveList.remove(*t);
        }
    }
}
