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
#include "converters/translatorconverter.h"

#include <file.h>

#define FORMAT_VERSION 1

TranslatorConverterSettings::TranslatorConverterSettings() {
    setVersion(FORMAT_VERSION);
}

StringList TranslatorConverterSettings::typeNames() const {
    return { MetaType::name<Translator>() };
}

void TranslatorConverter::init() {
    AssetConverter::init();

    for(auto &it : suffixes()) {
        AssetConverterSettings::setDocumentIconPath(it, ".editor/documents.png/L10N");
    }
}

AssetConverter::ReturnCode TranslatorConverter::convertFile(AssetConverterSettings *settings) {
    File src(settings->source());
    if(src.open(File::Read)) {
        Translator *loc = Engine::loadResource<Translator>(settings->destination());
        if(loc == nullptr) {
            loc = Engine::objectCreate<Translator>(settings->destination());
        }

        uint32_t uuid = settings->info().id;
        if(uuid == 0) {
            uuid = Engine::generateUUID();
            settings->info().id = uuid;
        }

        if(loc->uuid() != uuid) {
            Engine::replaceUUID(loc, uuid);
        }

        TString content(src.readAll());
        StringList lines = content.split('\n');
        for(const TString &line : lines) {
            if(!line.isEmpty()) {
                StringList split = line.split(';');
                if(split.size() >= 2) {
                    loc->setPair(split.front(), split.back());
                }
            }
        }
        src.close();

        return settings->saveBinary(loc, settings->absoluteDestination());
    }

    return InternalError;
}

AssetConverterSettings *TranslatorConverter::createSettings() {
    return new TranslatorConverterSettings();
}
