#include "tiledsetconverter.h"

#include "tiledmapconverter.h"

#include <bson.h>
#include <file.h>

#include <tilemap.h>
#include <sprite.h>

#include <editor/projectsettings.h>

#define FORMAT_VERSION 1

TiledSetConverterSettings::TiledSetConverterSettings() {
    setVersion(FORMAT_VERSION);
}

StringList TiledSetConverterSettings::typeNames() const {
    return { MetaType::name<TileSet>() };
}

void TiledSetConverter::init() {
    AssetConverter::init();

    for(auto &it : suffixes()) {
        AssetConverterSettings::setDefaultImagePath(it, ":/Style/styles/dark/images/tileset.svg");
        AssetConverterSettings::setDocumentIconPath(it, ".editor/documents.png/Tileset");
    }
}

AssetConverter::ReturnCode TiledSetConverter::convertFile(AssetConverterSettings *settings) {
    File file(settings->source());
    if(file.open(File::Read)) {
        TString buffer(file.readAll());
        file.close();

        pugi::xml_document doc;
        pugi::xml_parse_result result = doc.load_buffer(buffer.data(), buffer.size());

        if(result) {
            pugi::xml_node ts = doc.document_element();
            if(std::string(ts.name()) == "tileset") {
                TileSet *tileSet = Engine::loadResource<TileSet>(settings->destination());
                if(tileSet == nullptr) {
                    tileSet = Engine::objectCreate<TileSet>(settings->destination());
                }

                uint32_t uuid = settings->info().id;
                if(uuid == 0) {
                    uuid = Engine::generateUUID();
                    settings->info().id = uuid;
                }

                if(tileSet->uuid() != uuid) {
                    Engine::replaceUUID(tileSet, uuid);
                }

                TiledMapConverter::parseTileset(ts, settings->source(), *tileSet);

                return settings->saveBinary(tileSet, settings->absoluteDestination());
            }
        }
    }

    return InternalError;
}

AssetConverterSettings *TiledSetConverter::createSettings() {
    return new TiledSetConverterSettings();
}
