#include "shadergraph.h"

#include <amath.h>
#include <engine.h>

#include <cstring>

#include "converter/shadergraph.h"
#include "converter/shadergraphconverter.h"
#include "editor/legacymaterialedit.h"
#include "editor/materialedit.h"

static const char *meta = \
"{"
"   \"module\": \"ShaderGraph\","
"   \"version\": \"1.0\","
"   \"description\": \"Shader Graph plugin for visual shader editing\","
"   \"author\": \"Evgeniy Prikazchikov\","
"   \"objects\": {"
"       \"ShaderGraph\": \"graph\","
"       \"ShaderGraphConverter\": \"converter\","
"       \"LegacyMaterialEdit\": \"legacyeditor\","
"       \"MaterialEdit\": \"editor\""
"   }"
"}";

Module *moduleCreate(Engine *engine) {
    return new ShaderGraphPlugin(engine);
}

ShaderGraphPlugin::ShaderGraphPlugin(Engine *engine) :
        Module(engine) {
}

const char *ShaderGraphPlugin::metaInfo() const {
    return meta;
}

void *ShaderGraphPlugin::getObject(const char *name) {
    if(strcmp(name, "ShaderGraph") == 0) {
        return new ShaderGraph;
    } else if(strcmp(name, "ShaderGraphConverter") == 0) {
        return new ShaderGraphConverter;
    } else if(strcmp(name, "LegacyMaterialEdit") == 0) {
        return new LegacyMaterialEdit;
    } else if(strcmp(name, "MaterialEdit") == 0) {
        return new MaterialEdit;
    }
    return nullptr;
}