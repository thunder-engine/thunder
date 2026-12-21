#ifndef SHADERGRAPHPLUGIN_H
#define SHADERGRAPHPLUGIN_H

#include <module.h>

class ShaderGraphPlugin : public Module {
public:
    ShaderGraphPlugin(Engine *engine);

    const char *metaInfo() const override;

    void *getObject(const char *name) override;

};

extern "C" {
    MODULE_EXPORT Module *moduleCreate(Engine *engine);
}

#endif // SHADERGRAPHPLUGIN_H