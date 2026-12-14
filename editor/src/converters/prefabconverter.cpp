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
#include "converters/prefabconverter.h"

#include "components/actor.h"

#include <QFile>

#include <json.h>
#include <file.h>
#include <sprite.h>

#include <editor/pluginmanager.h>
#include <editor/projectsettings.h>

#define FORMAT_VERSION 5

PrefabConverterSettings::PrefabConverterSettings() {
    setVersion(FORMAT_VERSION);
}

StringList PrefabConverterSettings::typeNames() const {
    return { MetaType::name<Prefab>() };
}

bool PrefabConverterSettings::isReadOnly() const {
    return false;
}

AssetConverterSettings *PrefabConverter::createSettings() {
    return new PrefabConverterSettings();
}

void PrefabConverter::init() {
    AssetConverter::init();

    for(auto &it : suffixes()) {
        AssetConverterSettings::setDefaultImagePath(it, ":/Style/styles/dark/images/prefab.svg");
        AssetConverterSettings::setDocumentIconPath(it, ".editor/documents.png/Prefab");
    }
}

TString PrefabConverter::templatePath() const {
    return ":/Templates/Prefab.fab";
}

void PrefabConverter::createFromTemplate(const TString &destination) {
    const TString path = templatePath();
    TString data;
    File file(path);
    if(file.open(File::Read)) {
        data = TString(file.readAll());
        file.close();
    } else {
        QFile legacyFile(path.data());
        if(!legacyFile.open(QFile::ReadOnly)) {
            return;
        }
        data = legacyFile.readAll().toStdString();
        legacyFile.close();
    }

    if(!data.isEmpty()) {
        Variant variant = Json::load(data);

        std::unordered_map<uint32_t, uint32_t> idPairs;

        VariantList &objects = *(reinterpret_cast<VariantList *>(variant.data()));
        for(auto &object : objects) {
            VariantList &o = *(reinterpret_cast<VariantList *>(object.data()));
            if(o.size() >= 5) {
                auto i = o.begin();
                ++i; // type
                uint32_t id = static_cast<uint32_t>((*i).toInt());
                uint32_t newId = ObjectSystem::generateUUID();
                idPairs[id] = newId;
                (*i) = newId;
                ++i;
                auto it = idPairs.find(static_cast<uint32_t>((*i).toInt()));
                if(it != idPairs.end()) {
                    (*i) = it->second;
                }
            }
        }

        File dst(destination);
        if(dst.open(File::Write)) {
            dst.write(Json::save(variant));
            dst.close();
        }
    }
}

void PrefabConverter::makePrefab(Actor *actor, AssetConverterSettings *settings) {
    File file(settings->source());
    if(file.open(File::Write)) {
        Prefab *fab = Engine::objectCreate<Prefab>(settings->destination());
        fab->setActor(actor);

        file.write(Json::save(Engine::toVariant(fab), 0));
        file.close();

        settings->saveSettings();
    }
}

Actor *PrefabConverter::createActor(const AssetConverterSettings *settings, const TString &guid) const {
    PROFILE_FUNCTION();

    Prefab *prefab = Engine::loadResource<Prefab>(guid);
    if(prefab && prefab->actor()) {
        Actor *actor = static_cast<Actor *>(prefab->actor()->clone());

        Object::ObjectList children = actor->getChildren(); // Need to copy a list
        for(auto &it : children) {
            it->blockSerialization(true);
        }
        return actor;
    }
    return AssetConverter::createActor(settings, guid);
}

AssetConverter::ReturnCode PrefabConverter::convertFile(AssetConverterSettings *settings) {
    PROFILE_FUNCTION();

    File src(settings->source());
    if(src.open(File::Read)) {
        Variant data = readJson(src.readAll(), settings);
        src.close();

        Resource *resource = dynamic_cast<Resource *>(Engine::toObject(data));
        if(resource) {
            settings->info().id = resource->uuid();

            return settings->saveBinary(resource, settings->absoluteDestination());
        }
    }
    return InternalError;
}

Variant PrefabConverter::readJson(const TString &data, AssetConverterSettings *settings) {
    PROFILE_FUNCTION();

    Variant result = Json::load(data);

    bool update = false;
    switch(settings->currentVersion()) {
        case 0: update |= toVersion1(result); [[fallthrough]];
        case 1: update |= toVersion2(result); [[fallthrough]];
        case 2: update |= toVersion3(result); [[fallthrough]];
        case 3: update |= toVersion4(result); [[fallthrough]];
        case 4: update |= toVersion5(result); [[fallthrough]];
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

bool PrefabConverter::toVersion1(Variant &variant) {
    PROFILE_FUNCTION();

    // Create all declared objects
    VariantList objects = variant.toList();
    for(auto &object : objects) {
        VariantList &o = *(reinterpret_cast<VariantList *>(object.data()));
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
                property.replace("Use_Kerning", "kerning");
                property.replace("Audio_Clip", "clip");
                property.remove('_');

                property[0] = std::tolower(property.at(0));

                propertiesNew[property] = prop.second;
            }
            properties = propertiesNew;
        }
    }
    return true;
}

bool PrefabConverter::toVersion2(Variant &variant) {
    A_UNUSED(variant);
    return false;
}

bool PrefabConverter::toVersion3(Variant &variant) {
    A_UNUSED(variant);
    return false;
}

bool PrefabConverter::toVersion4(Variant &variant) {
    A_UNUSED(variant);
    return false;
}

bool PrefabConverter::toVersion5(Variant &variant) {
    Object *object = Engine::toObject(variant);
    if(object) {
        if(object->typeName() == "Actor") {
            Prefab *resource = Engine::objectCreate<Prefab>();

            object->setParent(resource);
            resource->setActor(dynamic_cast<Actor *>(object));

            variant = Engine::toVariant(resource);
        }
    }

    return true;
}
