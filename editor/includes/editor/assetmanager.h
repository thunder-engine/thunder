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
#ifndef ASSETMANAGER_H
#define ASSETMANAGER_H

#include <set>

#include <editor.h>

#include <systems/resourcesystem.h>

class BaseAssetProvider;
class AssetConverter;
class AssetConverterSettings;
class CodeBuilder;

class EDITOR_EXPORT AssetManager : public Object {
    A_OBJECT(AssetManager, Object, General)

    A_METHODS(
        A_SIGNAL(AssetManager::directoryChanged),
        A_SIGNAL(AssetManager::importFinished),
        A_SIGNAL(AssetManager::prefabCreated),
        A_SIGNAL(AssetManager::buildSuccessful)
    )

public:
    AssetManager();
    ~AssetManager();

    void init();

    void setImportPath(const TString &path);

    void rescan();

    TString assetTypeName(const TString &source);

    void removeResource(const TString &source);
    void renameResource(const TString &oldName, const TString &newName);
    void duplicateResource(const TString &source);

    void makePrefab(const TString &source, const TString &target);

    bool pushToImport(const TString &source);
    bool pushToImport(const TString &source, const TString &localPrefix);
    void clearManifestLocalPrefixes();
    bool import(const TString &source, const TString &target);

    void registerConverter(AssetConverter *converter);
    AssetConverter *getConverter(const TString &source);

    std::list<AssetConverter *> converters() const;
    std::list<CodeBuilder *> builders() const;

    static void findFreeName(TString &name, const TString &path, const TString &suff = TString());

    TString uuidToPath(const TString &uuid) const;
    TString pathToUuid(const TString &path) const;
    TString pathToLocal(const TString &source) const;

    Actor *createActor(const TString &source);

    StringList labels() const;

    AssetConverterSettings *fetchSettings(const TString &source);

    bool pushToImport(AssetConverterSettings *settings);

    void createFromTemplate(const TString &destination);

    void registerAsset(const TString &source, const ResourceSystem::ResourceInfo &info);
    TString unregisterAsset(const TString &source);

    void dumpBundle();

    int pendingImportCount() const;
    void importNext();
    bool finishImport();
    bool runBuilders();

public: // slots
    void onBuildSuccessful(bool flag, CodeBuilder *builder);

public: // signals
    void directoryChanged(const TString &path);

    void importFinished();

    void prefabCreated(uint32_t clone);

    void buildSuccessful(bool flag);

protected:
    friend class BaseAssetProvider;

    std::map<TString, AssetConverter *> m_converters;

    std::map<TString, AssetConverterSettings *> m_converterSettings;

    std::map<TString, TString> m_paths;

    std::map<TString, TString> m_manifestLocalPrefixes;

    std::set<TString> m_labels;

    std::list<CodeBuilder *> m_builders;

    std::list<AssetConverterSettings *> m_importQueue;

    std::list<std::pair<TString, TString>> m_changedUUIDs;

    BaseAssetProvider *m_assetProvider;

    bool m_force;

protected:
    void convert(AssetConverterSettings *settings);

    void getChangedUUIDs();

    void fixUUIDs();
};

#endif // ASSETMANAGER_H
