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
#ifndef ASSETCONVERTER_H
#define ASSETCONVERTER_H

#include <QImage>

#include <editor.h>
#include <systems/resourcesystem.h>

class Actor;
class AssetConverterSettings;
class Sprite;

class EDITOR_EXPORT AssetConverter : public Object {
public:
    enum ReturnCode {
        Success = 0,
        InternalError,
        Unsupported,
        Skipped,
        Deferred
    };

    virtual void init();
    virtual StringList suffixes() const = 0;

    virtual ReturnCode convertFile(AssetConverterSettings *settings) = 0;
    virtual AssetConverterSettings *createSettings() = 0;
    virtual void finalizeBatch() {}
    virtual void onFileRemoved(const TString &source) { A_UNUSED(source); }

    virtual void renameAsset(AssetConverterSettings *settings, const TString &oldName, const TString &newName);

    virtual void createFromTemplate(const TString &destination);

    virtual TString templatePath() const;

    virtual Actor *createActor(const AssetConverterSettings *settings, const TString &guid) const;

};

class EDITOR_EXPORT AssetConverterSettings : public Object {
    A_OBJECT(AssetConverterSettings, Object, Editor)

    A_METHODS(
        A_SIGNAL(AssetConverterSettings::updated)
    )

    struct SubItem {
        ResourceSystem::ResourceInfo info;

        QImage image;

        bool dirty = true;
    };

public:
    AssetConverterSettings();
    ~AssetConverterSettings();

    AssetConverter *converter();
    void setConverter(AssetConverter *converter);

    uint32_t type() const;

    virtual StringList typeNames() const;
    TString typeName() const override;

    virtual bool isReadOnly() const;

    virtual bool isOutdated() const;

    virtual bool isCode() const;

    virtual bool isDir() const;
    Sprite *icon(const TString &uuid) const;
    static Sprite *documentIcon(const TString &type);
    static void setDocumentIconPath(const TString &type, const TString &path);

    TString source() const;
    void setSource(const TString &source);

    TString destination() const;

    TString absoluteDestination() const;

    void resetIcon(const TString &uuid);
    QImage image(const TString &uuid);

    TString hash() const;

    ResourceSystem::ResourceInfo &info() const;

    uint32_t version() const;

    uint32_t currentVersion() const;
    void setCurrentVersion(uint32_t version);

    const StringList subKeys() const;

    void setSubItemsDirty();

    ResourceSystem::ResourceInfo subItem(const TString &key, const TString &type = TString());
    void setSubItem(const TString &name, const ResourceSystem::ResourceInfo &info, int lod);

    Variant subItemData(const TString &key) const;
    virtual void setSubItemData(const TString &name, const Variant &data);

    AssetConverter::ReturnCode saveBinary(Resource *resource, const TString &path);

    bool loadSettings();
    void saveSettings();
    void newSettings();

    bool isModified() const;
    void setModified();

    void setDirectory();

    static QImage documentImage(const TString &type);
    static void setDefaultImagePath(const TString &type, const TString &path);

    // signals
    void updated();

    std::list<std::pair<TString, TString>> &changedUuids();
    void clearChangedUuids();

    static TString fixUuid(const TString &uuid, const TString &type, int lod);

protected:
    void solveUuid(const TString &from, const TString &to);

    virtual TString propertyAllias(const TString &name) const;

    static TString defaultImagePath(const TString &type);

    void setVersion(uint32_t version);

    static QImage renderDocumentImage(const TString &path, const TString &color = TString("#0277bd"));

protected:
    bool m_valid;
    bool m_modified;
    bool m_dir;

    uint32_t m_version;
    uint32_t m_currentVersion;

    mutable ResourceSystem::ResourceInfo m_info;

    TString m_source;
    TString m_suffix;

    QImage m_image;

    std::map<TString, SubItem> m_subItems;

    std::list<std::pair<TString, TString>> m_changedUuids;

    static std::map<TString, TString> m_defaultImages;
    static std::map<TString, TString> m_defaultIcons;

    AssetConverter *m_converter;

};

#endif // ASSETCONVERTER_H
