#include "shadergraphconverter.h"

#include <url.h>
#include <log.h>

#include <editor/projectsettings.h>

#include <converters/shaderbuilder.h>

#include "shadergraph.h"

ShaderGraphConverterSettings::ShaderGraphConverterSettings() {
}

StringList ShaderGraphConverterSettings::typeNames() const {
    return {"ShaderGraph"};
}

ShaderGraphConverter::ShaderGraphConverter() {
}

void ShaderGraphConverter::init() {
    AssetConverter::init();

    for(auto &it : suffixes()) {
        AssetConverterSettings::setDocumentIconPath(it, ".editor/documents.png/Material");
    }
}

TString ShaderGraphConverter::templatePath() const {
    return "/shaders/Material.mtl";
}

StringList ShaderGraphConverter::suffixes() const {
    return {"mtl"};
}

AssetConverter::ReturnCode ShaderGraphConverter::convertFile(AssetConverterSettings *settings) {
    Url info(settings->source());
    
    ShaderGraph nodeGraph;
    nodeGraph.load(settings->source());
    if(!nodeGraph.buildGraph()) {
        return InternalError;
    }
    
    if(settings->currentVersion() != settings->version()) {
        nodeGraph.save(settings->source());
    }
    
    VariantMap shaderBody = nodeGraph.shaderBody();
    
    if(shaderBody.empty()) {
        return InternalError;
    }

    if(!ShaderBuilder::createMaterialFromShaderBody(settings->destination(), shaderBody)) {
        return InternalError;
    }
    
    return Success;
}

AssetConverterSettings *ShaderGraphConverter::createSettings() {
    return new ShaderGraphConverterSettings;
}

Actor *ShaderGraphConverter::createActor(const AssetConverterSettings *settings, const TString &guid) const {
    return nullptr;
}
