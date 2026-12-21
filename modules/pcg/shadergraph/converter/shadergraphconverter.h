#ifndef SHADERGRAPHCONVERTER_H
#define SHADERGRAPHCONVERTER_H

#include <editor/assetconverter.h>

class ShaderGraphConverterSettings : public AssetConverterSettings {
    A_OBJECT(ShaderGraphConverterSettings, AssetConverterSettings, Editor)

public:
    ShaderGraphConverterSettings();

private:
    StringList typeNames() const override;

};

class ShaderGraphConverter : public AssetConverter {
public:
    ShaderGraphConverter();

    void init() override;

private:
    TString templatePath() const override;

    StringList suffixes() const override;
    ReturnCode convertFile(AssetConverterSettings *) override;

    AssetConverterSettings *createSettings() override;

    Actor *createActor(const AssetConverterSettings *settings, const TString &guid) const override;

};

#endif // SHADERGRAPHCONVERTER_H