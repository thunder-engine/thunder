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
#include "converters/physicmaterialconverter.h"

#include <json.h>

#include "resources/physicmaterial.h"

#define FORMAT_VERSION 1

PhysicMaterialImportSettings::PhysicMaterialImportSettings() {
    setVersion(FORMAT_VERSION);
}

StringList PhysicMaterialImportSettings::typeNames() const {
    return { MetaType::name<PhysicMaterial>() };
}

AssetConverterSettings *PhysicMaterialConverter::createSettings() {
    return new PhysicMaterialImportSettings();
}

void PhysicMaterialConverter::init() {
    AssetConverter::init();

    for(auto &it : suffixes()) {
        AssetConverterSettings::setDefaultImagePath(it, ":/Style/styles/dark/images/fixture.svg");
        AssetConverterSettings::setDocumentIconPath(it, ".editor/documents.png/Fixture");
    }
}

AssetConverter::ReturnCode PhysicMaterialConverter::convertFile(AssetConverterSettings *settings) {
    File src(settings->source());
    if(src.open(File::Read)) {
        PhysicMaterial *material = Engine::loadResource<PhysicMaterial>(settings->destination());
        if(material == nullptr) {
            material = Engine::objectCreate<PhysicMaterial>(settings->destination());
        }

        uint32_t uuid = settings->info().id;
        if(uuid == 0) {
            uuid = Engine::generateUUID();
            settings->info().id = uuid;
        }

        if(material->uuid() != uuid) {
            Engine::replaceUUID(material, uuid);
        }

        VariantMap map = Json::load(src.readAll()).toMap();
        src.close();

        material->setFriction(map["Friction"].toFloat());
        material->setRestitution(map["Restitution"].toFloat());
        material->setDensity(map["Density"].toFloat());

        return settings->saveBinary(material, settings->absoluteDestination());
    }

    return InternalError;
}
