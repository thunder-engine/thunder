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
#include "editor/codebuilder.h"

#include "resources/text.h"

#include "editor/assetmanager.h"

#include <file.h>
#include <url.h>

/*!
    \class CodeBuilder
    \brief Provides the base interface for generating project code.
    \inmodule Editor

    \fn bool CodeBuilder::buildProject()

    Builds the generated project.
*/

/*!
    \class BuilderSettings
    \brief The BuilderSettings class provides settings for code builders.
    \since Thunder 1.0
    \inmodule Editor

    BuilderSettings stores the settings for generating project code. It
    specifies the project file, source files, and output directory.

    \sa CodeBuilder
 */
BuilderSettings::BuilderSettings(CodeBuilder *builder) :
        m_builder(builder) {

}

StringList BuilderSettings::typeNames() const {
    return { MetaType::name<Text>() };
}

CodeBuilder *BuilderSettings::builder() const {
    return m_builder;
}

bool BuilderSettings::isCode() const {
    return true;
}

CodeBuilder::CodeBuilder() :
        m_outdated(false) {

}

/*!
    Initializes the code builder and registers icons for its file types.
*/
void CodeBuilder::init() {
    AssetConverter::init();

    for(auto &it : suffixes()) {
        AssetConverterSettings::setDocumentIconPath(it, ".editor/documents.png/Code");
    }
}

/*!
    Marks the builder as outdated and requests a project rebuild.
*/
AssetConverter::ReturnCode CodeBuilder::convertFile(AssetConverterSettings *) {
    makeOutdated();
    return Skipped;
}
/*!
    Returns persistent asset name or empty if not applicable;
*/
TString CodeBuilder::persistentName() const {
    return TString();
}
/*!
    Returns persistent asset UUID or empty if not applicable;
*/
TString CodeBuilder::persistentAsset() const {
    return TString();
}
/*!
    Notifies the asset manager that the build finished with the specified result.
*/
void CodeBuilder::buildSuccessful(bool flag) {
    Editor::assets()->onBuildSuccessful(flag, this);
}

AssetConverterSettings *CodeBuilder::createSettings() {
    return new BuilderSettings(this);
}

void CodeBuilder::renameAsset(AssetConverterSettings *settings, const TString &oldName, const TString &newName) {
    File file(settings->source());
    if(file.open(File::Read)) {
        TString data(file.readAll());
        file.close();

        static const StringList templates = {
            "class %1",
            "%1()",
            "(%1"
        };

        for(auto &it : templates) {
            data.replace(it.arg(oldName), it.arg(newName));
        }

        if(file.open(File::Write)) {
            file.write(data);
            file.close();
        }
    }
}

void CodeBuilder::updateTemplate(const TString &src, const TString &dst) {
    File file(src);

    if(file.open(File::Read)) {
        TString content(file.readAll());
        file.close();

        StringList source = content.split('\n');
        TString out;

        int begin = -1;
        int row = 0;
        for(TString data : source) {
            int index = -1;
            if(begin > -1) {
                index = data.indexOf("//-");
                if(index != -1) {
                    begin = -1;
                    out += data;
                }
            } else {
                auto it = m_values.begin();
                while(it != m_values.end()) {
                    if(it->first.at(0) == '$') {
                        data.replace(it->first, it->second);
                    }
                    it++;
                }

                out += data;
            }

            index = data.indexOf("//+");
            if(index != -1) {
                begin = row;

                TString key = data.mid(index + 3, data.length() - index - 3).trimmed();
                TString value = m_values[TString("$") + key];
                if(!value.isEmpty()) {
                    out += value;
                }
            }

            row++;
        }

        File::mkPath(Url(dst).dir());

        File outFile(dst);
        if(outFile.open(File::Write)) {
            outFile.write(out);
            outFile.close();
        }
    }
}

void CodeBuilder::copyTempalte(const TString &src, const TString &dst) {
    if(!File::exists(dst)) {
        File::mkPath(Url(dst).dir());

        File srcFile(src);
        if(srcFile.open(File::Read)) {
            TString data(srcFile.readAll());
            srcFile.close();

            File dstFile(dst);
            if(dstFile.open(File::Write)) {
                dstFile.write(data);
                dstFile.close();
            }
        }
    }
}

/*!
    Returns the target platforms supported by the builder.
*/
StringList CodeBuilder::platforms() const {
    return StringList();
}

/*!
    Returns the generated project path.
*/
TString CodeBuilder::project() const {
    return m_project;
}

/*!
    Returns the source files tracked by the builder.
*/
StringList CodeBuilder::sources() const {
    StringList list;
    for(auto &it : m_sources) {
        list.push_back(it);
    }
    return list;
}

/*!
    Scans the specified directory for source files supported by the builder.
*/
void CodeBuilder::rescanSources(const TString &path) {
    m_sources.clear();

    for(auto &filePath : File::list(path)) {
        TString suff = Url(filePath).completeSuffix().toLower();
        for(auto &it : suffixes()) {
            if(it == suff) {
                m_sources.insert(filePath);
                break;
            }
        }
    }
}

/*!
    Returns true if the builder has no tracked source files.
*/
bool CodeBuilder::isEmpty() const {
    return m_sources.empty();
}

/*!
    Marks the project as requiring a code build.
*/
void CodeBuilder::makeOutdated() {
    m_outdated = true;
}

/*!
    Returns true if the project requires a code build.
*/
bool CodeBuilder::isOutdated() const {
    return m_outdated;
}

/*!
    Returns a model describing the classes known to the builder.
*/
AbstractItemModel *CodeBuilder::classMap() const {
    return nullptr;
}
