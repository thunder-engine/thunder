#include "shadergraphconverter.h"

#include <url.h>
#include <log.h>

#include <editor/projectsettings.h>

#include <converters/shaderbuilder/shaderbuilder.h>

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
        AssetConverterSettings::setDefaultImagePath(it, ":/Style/styles/dark/images/material.svg");
        AssetConverterSettings::setDocumentIconPath(it, ".editor/documents.png/Material");
    }
}

TString ShaderGraphConverter::templatePath() const {
    return ":/shaders/Material.mtl";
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
    
    // Получаем только функциональное тело шейдера из графа (GLSL код без RHI defines)
    VariantMap shaderBody = nodeGraph.shaderBody();
    
    if(shaderBody.empty()) {
        return InternalError;
    }
    
    // Передаём функциональное тело в ShaderBuilder для создания материала
    // ShaderBuilder добавит RHI defines, скомпилирует под все RHI и создаст Material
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