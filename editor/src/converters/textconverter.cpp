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
#include "converters/textconverter.h"

#include <file.h>
#include <cstring>

#include "resources/text.h"

#define FORMAT_VERSION 1

TextConverterSettings::TextConverterSettings() {
    setVersion(FORMAT_VERSION);
}

StringList TextConverterSettings::typeNames() const {
    return { MetaType::name<Text>() };
}

void TextConverter::init() {
    AssetConverter::init();

    for(auto &it : suffixes()) {
        AssetConverterSettings::setDefaultImagePath(it, ":/Style/styles/dark/images/text.svg");
        AssetConverterSettings::setDocumentIconPath(it, ".editor/documents.png/Text");
    }
}

AssetConverter::ReturnCode TextConverter::convertFile(AssetConverterSettings *settings) {
    File src(settings->source());
    if(src.open(File::Read)) {
        Text *text = Engine::loadResource<Text>(settings->destination());
        if(text == nullptr) {
            text = Engine::objectCreate<Text>(settings->destination());
        }

        uint32_t uuid = settings->info().id;
        if(uuid == 0) {
            uuid = Engine::generateUUID();
            settings->info().id = uuid;
        }

        if(text->uuid() != uuid) {
            Engine::replaceUUID(text, uuid);
        }

        TString content(src.readAll());
        src.close();
        if(!content.isEmpty()) {
            text->setSize(content.size());
            memcpy(text->data(), content.data(), content.size());
        }

        return settings->saveBinary(text, settings->absoluteDestination());
    }

    return InternalError;
}

AssetConverterSettings *TextConverter::createSettings() {
    return new TextConverterSettings();
}
