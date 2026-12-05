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
#include "builder.h"

#include <log.h>
#include <url.h>
#include <file.h>
#include <editor/projectsettings.h>
#include <editor/pluginmanager.h>
#include <editor/editorsettings.h>
#include <editor/assetmanager.h>
#include <editor/assetconverter.h>
#include <editor/nativecodebuilder.h>
#include <editor/editorplatform.h>

#include <compat/zip.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <thread>
#include <vector>

#include <pugixml.hpp>

#include "rcc.h"

bool Builder::setResourceManifest(const TString &manifest, bool codeGenerationOnly) {
    const std::filesystem::path manifestPath =
            std::filesystem::absolute(std::filesystem::u8path(manifest.data())).lexically_normal();
    std::ifstream input(manifestPath, std::ios::binary);
    if(!input) {
        aError() << "Unable to open resource manifest:" << TString(manifestPath.u8string());
        return false;
    }

    const std::string xml((std::istreambuf_iterator<char>(input)),
                          std::istreambuf_iterator<char>());
    pugi::xml_document document;
    const pugi::xml_parse_result result = document.load_buffer(xml.data(), xml.size());
    if(!result) {
        aError() << "Unable to parse resource manifest:" << TString(manifestPath.u8string())
                 << result.description();
        return false;
    }

    const pugi::xml_node root = document.document_element();
    if(!root || std::string(root.name()) != "TRC") {
        aError() << "Resource manifest must have a TRC root element:"
                 << TString(manifestPath.u8string());
        return false;
    }

    std::vector<ManifestFile> manifestFiles;
    bool foundGroup = false;
    for(pugi::xml_node group : root.children()) {
        if(group.type() != pugi::node_element) {
            continue;
        }
        if(std::string(group.name()) != "group") {
            aError() << "Unexpected element in resource manifest:" << group.name();
            return false;
        }
        foundGroup = true;
        bool groupConvert = false;
        const pugi::xml_attribute groupConvertAttribute = group.attribute("convert");
        if(groupConvertAttribute) {
            const std::string value(groupConvertAttribute.as_string());
            if(value != "true" && value != "false") {
                aError() << "The group convert attribute must be 'true' or 'false'.";
                return false;
            }
            groupConvert = value == "true";
        }

        TString localPrefix(group.attribute("prefix").as_string());
        TString normalizedPrefix(localPrefix);
        normalizedPrefix.replace('\\', '/');
        for(const TString &component : normalizedPrefix.split('/')) {
            if(component == "..") {
                aError() << "Invalid resource group prefix:" << localPrefix;
                return false;
            }
        }

        for(pugi::xml_node file : group.children()) {
            if(file.type() != pugi::node_element) {
                continue;
            }
            if(std::string(file.name()) != "file") {
                aError() << "Unexpected element in resource group:" << file.name();
                return false;
            }

            TString relativePath(file.text().as_string());
            relativePath = relativePath.trimmed();
            if(relativePath.isEmpty()) {
                aError() << "Empty file path in resource manifest.";
                return false;
            }

            const std::filesystem::path relative = std::filesystem::u8path(relativePath.data());
            if(relative.is_absolute()) {
                aError() << "Resource manifest paths must be relative:" << relativePath;
                return false;
            }

            if(file.attribute("convert")) {
                aError() << "The convert attribute must be set on the group, not the file:"
                         << relativePath;
                return false;
            }
            const bool convert = groupConvert;

            const std::filesystem::path source =
                    std::filesystem::absolute(manifestPath.parent_path() / relative).lexically_normal();
            std::error_code error;
            if(!std::filesystem::is_regular_file(source, error) || error) {
                aError() << "Resource file does not exist or is not a file:"
                         << TString(source.u8string());
                return false;
            }

            const TString sourcePath(source.u8string());
            if(convert && !Editor::assets()->getConverter(sourcePath)) {
                aError() << "No asset converter is available for manifest file:" << sourcePath;
                return false;
            }
            manifestFiles.push_back({sourcePath, localPrefix, convert});
        }
    }

    if(!foundGroup) {
        aError() << "Resource manifest contains no resource groups.";
        return false;
    }

    m_resourceManifest = TString(manifestPath.u8string());
    m_manifestOnly = codeGenerationOnly;
    m_manifestFiles.swap(manifestFiles);
    Editor::assets()->clearManifestLocalPrefixes();
    return true;
}

Builder::Builder() :
        m_manifestOnly(false),
        m_exitCode(0),
        m_finished(false) {

    connect(Editor::assets(), _SIGNAL(buildSuccessful(bool)), this, _SLOT(onBuildSuccessful(bool)));
}

void Builder::pollImport() {
    AssetManager *manager = Editor::assets();
    while(manager->pendingImportCount()) {
        manager->importNext();
    }
    if(manager->finishImport()) {
        if(m_exitCode != 0) {
            return;
        }
        if(!m_resourceManifest.isEmpty()) {
            if(!compileManifestResources()) {
                m_finished = true;
                m_exitCode = 1;
                return;
            }
            if(m_manifestOnly) {
                m_finished = true;
                return;
            }
        }
        if(Editor::project()->currentPlatformName() == "bundle") {
            packageAssets();
        } else {
            startNativeBuild();
        }
    }
}

int Builder::run() {
    while(m_exitCode == 0 && !m_finished) {
        pollImport();
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
    return m_exitCode;
}

void Builder::abort() {
    m_exitCode = 1;
}

void Builder::setRecord(Log::LogTypes type, const char *record) {
    const char *level = "";
    switch(type) {
        case Log::CRT: level = "[ critical ]"; break;
        case Log::ERR: level = "[ error ]"; break;
        case Log::WRN: level = "[ warning ]"; break;
        case Log::INF: level = "[ info ]"; break;
        case Log::DBG: level = "[ debug ]"; break;
        default: break;
    }

    std::cout << level << record << std::endl;
    if(type <= Log::ERR) {
        abort();
    }
}

void Builder::setPlatform(const TString &platform) {
    ProjectSettings *project = Editor::project();
    Editor::settings()->loadSettings();
    if(m_manifestOnly) {
        if(!platform.isEmpty()) {
            project->setCurrentPlatform(platform);
        }
        EditorPlatform::instance().setImportPath(project->importPath());
        rescanAssets();
        pollImport();
        return;
    } else if(platform.isEmpty()) {
        for(const TString &it : project->platforms()) {
            m_platformsToBuild.push(it);
        }
        if(m_platformsToBuild.empty()) {
            aError() << "No target platforms are available for this project.";
            m_exitCode = 1;
            return;
        }
    } else {
        m_platformsToBuild.push(platform);
    }

    if(!m_platformsToBuild.empty()) {
        project->setCurrentPlatform(m_platformsToBuild.top());
        EditorPlatform::instance().setImportPath(Editor::project()->importPath());
        m_platformsToBuild.pop();

        if(project->currentPlatformName() != "bundle") {
            NativeCodeBuilder *builder = project->currentBuilder();
            if(builder) {
                builder->convertFile(nullptr);
            }
        }

        rescanAssets();
        pollImport();
    }
}

void Builder::rescanAssets() {
    if(!m_manifestOnly) {
        Editor::assets()->rescan();
    }
    for(const ManifestFile &file : m_manifestFiles) {
        if(file.convert) {
            Editor::assets()->pushToImport(file.source, file.localPrefix);
        }
    }
}

bool Builder::compileManifestResources() {
    ProjectSettings *project = Editor::project();
    TString targetPath = project->targetPath() + "/generated";
    if(!m_manifestOnly) {
        targetPath += TString("/") + project->currentPlatformName();
    }
    if(!File::exists(targetPath) && !File::mkPath(targetPath)) {
        aError() << "Unable to create resource output directory at:" << targetPath;
        return false;
    }

    std::map<std::string, std::string> sourceOverrides;
    std::map<std::string, std::string> resourceNameOverrides;
    std::vector<ResourceCompilerFile> additionalFiles;
    for(const ManifestFile &file : m_manifestFiles) {
        if(!file.convert) {
            continue;
        }

        AssetConverterSettings *settings = Editor::assets()->fetchSettings(file.source);
        if(!settings || settings->info().uuid.isEmpty()) {
            aError() << "Resource file was not converted:" << file.source;
            return false;
        }

        const TString convertedPath = project->importPath() + "/" + settings->info().uuid;
        if(!File::exists(convertedPath)) {
            aError() << "Converted resource output does not exist:" << convertedPath;
            return false;
        }
        sourceOverrides.emplace(
                    std::filesystem::u8path(file.source.data()).lexically_normal().u8string(),
                    std::filesystem::u8path(convertedPath.data()).lexically_normal().u8string());
        const std::string sourcePath =
                std::filesystem::u8path(file.source.data()).lexically_normal().u8string();
        resourceNameOverrides.emplace(sourcePath, settings->info().uuid.data());
        for(const TString &key : settings->subKeys()) {
            const ResourceSystem::ResourceInfo info = settings->subItem(key);
            const TString subItemPath = project->importPath() + "/" + info.uuid;
            if(!File::exists(subItemPath)) {
                aError() << "Converted subresource output does not exist:" << subItemPath;
                return false;
            }
            additionalFiles.emplace_back(
                        std::filesystem::u8path(subItemPath.data()).lexically_normal().u8string(),
                        info.uuid.data());
        }
    }
    const TString indexPath = project->importPath() + "/index";
    if(File::exists(indexPath)) {
        additionalFiles.emplace_back(
                    std::filesystem::u8path(indexPath.data()).lexically_normal().u8string(),
                    "index");
    }

    const TString outputPath = targetPath +
                               (m_manifestOnly ? "/editor_resources.cpp" : "/resources.cpp");
    std::vector<std::string> arguments = {
        BUILDER_NAME,
        "--output",
        outputPath.data(),
        m_resourceManifest.data()
    };
    std::vector<char *> argv;
    argv.reserve(arguments.size());
    for(std::string &argument : arguments) {
        argv.push_back(argument.data());
    }

    aInfo() << "Generating project resources from:" << m_resourceManifest
            << "to:" << outputPath;
    return runResourceCompiler(static_cast<int>(argv.size()), argv.data(), sourceOverrides,
                               resourceNameOverrides, additionalFiles) == 0;
}

void Builder::packageAssets() {
    ProjectSettings *project = Editor::project();
    TString targetPath = project->targetPath() + "/" + project->currentPlatformName();

    if(!File::exists(targetPath) && !File::mkPath(targetPath)) {
        aError() << "Unable to create build directory at:" << targetPath;
        m_finished = true;
        m_exitCode = 1;
        return;
    }

    if(!package(targetPath)) {
        m_finished = true;
        m_exitCode = 1;
        return;
    }

    if(!m_platformsToBuild.empty()) {
        project->setCurrentPlatform(m_platformsToBuild.top());
        EditorPlatform::instance().setImportPath(Editor::project()->importPath());
        m_platformsToBuild.pop();
        rescanAssets();
        pollImport();
        return;
    }

    m_finished = true;
}

bool Builder::package(const TString &target) {
    TString pak = target + "/base.pak";

    aInfo() << "Packaging Assets to:" << pak << target;

    zipFile zf = zipOpen(pak.data(), 0);
    if(!zf) {
        aError() << "Can't open package.";
        return false;
    }
    const auto failPackage = [&](const TString &message) {
        zipClose(zf, nullptr);
        File::remove(pak);
        aError() << message;
        return false;
    };

    StringList list(File::list(Editor::project()->importPath()));
    for(auto &it : list) {
        if(File::isFile(it)) {
            Url info(it);

            TString origin = Editor::assets()->uuidToPath(info.baseName());
            aInfo() << "\tCoping:" << origin.data();

            File inFile(it);
            if(!inFile.open(File::Read)) {
                return failPackage(TString("Can't open input file: ") + it);
            }

            zip_fileinfo zi = {0};
            if(zipOpenNewFileInZip(zf, info.name().data(), &zi, nullptr, 0,
                                   nullptr, 0, nullptr, Z_DEFLATED,
                                   Z_NO_COMPRESSION) != ZIP_OK) {
                inFile.close();
                return failPackage(TString("Can't add file to package: ") + it);
            }

            ByteArray data(inFile.readAll());
            inFile.close();

            if(zipWriteInFileInZip(zf, data.data(), data.size()) != ZIP_OK) {
                zipCloseFileInZip(zf);
                return failPackage(TString("Can't write file to package: ") + it);
            }
            if(zipCloseFileInZip(zf) != ZIP_OK) {
                return failPackage(TString("Can't close packaged file: ") + it);
            }
        }
    }

    if(zipClose(zf, nullptr) != ZIP_OK) {
        File::remove(pak);
        aError() << "Can't finalize package:" << pak;
        return false;
    }

    aInfo() << "Packaging Done.";
    return true;
}

void Builder::onBuildSuccessful(bool buildResult) {
    if(!buildResult) {
        m_exitCode = 1;
        return;
    }

    ProjectSettings *project = Editor::project();
    TString targetPath = project->targetPath() + "/" + project->currentPlatformName();

    if(!File::exists(targetPath) && !File::mkPath(targetPath)) {
        aDebug() << "Unable to create build directory at:" << targetPath;
    }

    // Clean install dir
    for(auto &it : File::list(targetPath)) {
        File::remove(it);
    }

    bool result = true;
    for(const TString &it : project->artifacts()) {
        result &= File::copy(it, targetPath + "/" + Url(it).name());
    }

    if(result) {
        aInfo() << "New build copied to:" << targetPath;

        // Package after
        NativeCodeBuilder *builder = project->currentBuilder();
        if(builder && builder->packagingMode() == NativeCodeBuilder::After) {
            // Package right to install dir
            if(!package(targetPath)) {
                m_exitCode = 1;
                m_finished = true;
                return;
            }
        }

        if(m_exitCode != 0) {
            return;
        }

        if(!m_platformsToBuild.empty()) {
            project->setCurrentPlatform(m_platformsToBuild.top());
            EditorPlatform::instance().setImportPath(Editor::project()->importPath());
            m_platformsToBuild.pop();
            rescanAssets();
            pollImport();

            return;
        }
    }

    m_finished = true;
    m_exitCode = result ? 0 : 1;
}

void Builder::startNativeBuild() {
    ProjectSettings *project = Editor::project();
    NativeCodeBuilder *builder = project->currentBuilder();
    if(!builder) {
        aError() << "No native code builder available for platform:"
                 << project->currentPlatformName();
        m_exitCode = 1;
        return;
    }
    if(builder->packagingMode() == NativeCodeBuilder::Before) {
        if(!package(project->cachePath() + "/" + project->currentPlatformName())) {
            m_exitCode = 1;
            return;
        }
    }
    if(builder->buildProject()) {
        return;
    }
    m_exitCode = 1;
}
