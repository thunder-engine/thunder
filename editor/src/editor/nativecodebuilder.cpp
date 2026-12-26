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
#include "nativecodebuilder.h"

#include <url.h>
#include <log.h>
#include <file.h>

#include "editor/projectsettings.h"
#include "editor/pluginmanager.h"

#include <regex>

namespace {
    const char *gSdkPath("${sdkPath}");
    const char *gIncludePaths("${includePaths}");
    const char *gLibraryPaths("${libraryPaths}");
    const char *gLibraries("${libraries}");
    const char *gLibrariesEditor("${librariesEditor}");
    const char *gDefines("${defines}");

    const char *gFilesList("${FilesList}");

    const char *gLibrariesList("${LibrariesList}");
    const char *gEditorLibrariesList("${EditorLibrariesList}");

    const char *gRegisterModules("${RegisterModules}");
    const char *gModuleIncludes("${ModuleIncludes}");

    const char *gRegisterComponents("${RegisterComponents}");
    const char *gUnregisterComponents("${UnregisterComponents}");
    const char *gComponentNames("${ComponentNames}");
    const char *gIncludes("${Includes}");
}

/*!
    \class NativeCodeBuilder
    \brief Generates native project source files for the editor project.
    \inmodule Editor

    \enum NativeCodeBuilder::RHI

    Identifies the rendering hardware interface used by the generated project.

    \value Invalid No rendering hardware interface was selected.
    \value OpenGL The OpenGL rendering interface.
    \value Vulkan The Vulkan rendering interface.
    \value Metal The Metal rendering interface.

    \enum NativeCodeBuilder::PackagingMode

    Defines when generated project packaging is performed.

    \value None No packaging step is performed.
    \value Before Packaging is performed before the build.
    \value After Packaging is performed after the build.

    \fn NativeCodeBuilder::PackagingMode NativeCodeBuilder::packagingMode() const

    Returns the packaging mode used by the builder.

    \fn bool NativeCodeBuilder::isEmbedded() const

    Returns true if the generated project is embedded in the editor project.

    \fn NativeCodeBuilder::RHI NativeCodeBuilder::defaultRhi() const

    Returns the default rendering hardware interface for the generated project.
*/

/*!
    Constructs a native code builder and initializes project generation settings.
*/
NativeCodeBuilder::NativeCodeBuilder() {
    connect(&m_process, _SIGNAL(readyReadStandardOutput()), this, _SLOT(onReadOutput()) );
    connect(&m_process, _SIGNAL(readyReadStandardError()), this, _SLOT(onReadError()) );

    ProjectSettings *mgr = Editor::project();

    TString idName = mgr->projectName().remove(' ').toLower();
    idName.remove('_');
    m_values["${idName}"] = idName;

    TString sdk(mgr->sdkPath());

    m_incPath = {
        sdk + "/include/engine",
        sdk + "/include/modules",
        sdk + "/include/next",
        sdk + "/include/next/math",
        sdk + "/include/next/core"
    };

    m_defines = {
        TString("COMPANY_NAME=\"\\\"%1\\\"\"").arg(mgr->projectCompany()),
        TString("PRODUCT_NAME=\"\\\"%1\\\"\"").arg(mgr->projectName()),
        TString("PRODUCT_VERSION=\"\\\"%1\\\"\"").arg(mgr->projectVersion())
    };
}

/*!
    Builds the generated native project.
*/
bool NativeCodeBuilder::buildProject() {
    return false;
}

void NativeCodeBuilder::onBuildFinished(int exitCode) {
    if(exitCode == 0) {
        if(Editor::project()->targetPath().isEmpty()) {
            Editor::plugins()->reloadPlugin(m_artifact);
        }
    }

    aInfo() << name() << "Build finished";
    buildSuccessful(exitCode == 0);

    m_outdated = false;
}

void NativeCodeBuilder::onReadOutput() {
    parseLogs(m_process.readAllStandardOutput());
}

void NativeCodeBuilder::onReadError() {
    parseLogs(m_process.readAllStandardError());
}

void NativeCodeBuilder::generateProject() {
    aInfo() << name() << "Generating project";

    ProjectSettings *mgr = Editor::project();

    m_project = mgr->generatedPath() + "/";

    m_values[gSdkPath] = mgr->sdkPath();

    StringList modules = mgr->modules();
    StringList dependencyModules = Editor::plugins()->dependencies("module", modules);
    StringList processedModules;
    while(!dependencyModules.empty()) {
        TString module = dependencyModules.front();
        dependencyModules.erase(dependencyModules.begin());
        if(std::find(processedModules.begin(), processedModules.end(), module) == processedModules.end()) {
            processedModules.push_back(module);
            if(std::find(modules.begin(), modules.end(), module) == modules.end()) {
                modules.push_back(module);
            }
            for(auto &dependency : Editor::plugins()->dependencies("module", { module })) {
                if(std::find(dependencyModules.begin(), dependencyModules.end(), dependency) == dependencyModules.end()) {
                    dependencyModules.push_back(dependency);
                }
            }
        }
    }

    m_libs = Editor::plugins()->dependencies("lib", modules);
    for(auto &module : modules) {
        TString library = module.remove(' ').toLower();
        if(std::find(m_libs.begin(), m_libs.end(), library) == m_libs.end()) {
            m_libs.push_back(library);
        }
    }
    for(auto &library : platformLibraries()) {
        if(std::find(m_libs.begin(), m_libs.end(), library) == m_libs.end()) {
            m_libs.push_back(library);
        }
    }

    StringList editor = m_libs;
    for(auto &it : editor) {
        it += "-editor";
    }
    m_values[gLibrariesEditor] = formatList(editor, m_libsPref, m_libsSuff, m_libsSep);

    for(auto &stat : Editor::plugins()->dependencies("static", modules)) {
        if(std::find(m_libs.begin(), m_libs.end(), stat) == m_libs.end()) {
            m_libs.push_back(stat);
        }
    }

    m_values[gIncludePaths] = formatList(m_incPath, m_incPathPref, m_incPathSuff, m_incPathSep);
    m_values[gLibraryPaths] = formatList(m_libPath, m_libPathPref, m_libPathSuff, m_libPathSep);
    m_values[gLibraries] = formatList(m_libs, m_libsPref, m_libsSuff, m_libsSep);

    m_values[gFilesList] = formatList(StringList(m_sources.begin(), m_sources.end()), m_filePref, m_fileSuff, m_fileSep);
    m_values[gDefines] = formatList(m_defines, m_defPref, m_defSuff, m_defSep);

    const MetaObject *meta = mgr->metaObject();
    for(int i = 0; i < meta->propertyCount(); i++) {
        MetaProperty property = meta->property(i);
        m_values[TString("${%1}").arg(property.name())] = property.read(mgr).toString();
    }

    generateLoader(mgr->templatePath(), modules);
}

void NativeCodeBuilder::generateLoader(const TString &dst, const StringList &modules) {
    std::map<TString, TString> classes;
    // Generate plugin loader
    for(const TString &it : m_sources) {
        File file(it);
        if(file.open(File::Read)) {
            TString content(file.readAll());
            file.close();

            StringList lines = content.split('\n');
            bool valid = true;
            for(const TString &data : lines) {
                if(!valid && data.indexOf("*/") != -1) {
                    valid = true;
                }
                int comment = data.indexOf("/*");
                if(comment == -1) {
                    comment = data.indexOf("//");

                    static const std::regex rx("A_OBJECT\\((\\w+),(|\\s+)(\\w+),(|\\s+)(\\w+)\\)");
                    std::string str = data.toStdString();
                    auto words_begin = std::sregex_iterator(str.begin(), str.end(), rx);
                    auto words_end = std::sregex_iterator();

                    for(std::sregex_iterator i = words_begin; i != words_end; ++i) {
                        std::smatch match = *i;
                        if(valid && comment == -1) {
                            TString className = match[1].str();
                            classes[className] = it;
                        }
                    }
                } else if(data.indexOf("*/", comment + 2) == -1) {
                    valid = false;
                }
            }
        }
    }

    m_values[gRegisterComponents].clear();
    m_values[gUnregisterComponents].clear();
    m_values[gComponentNames].clear();
    m_values[gRegisterModules].clear();
    m_values[gModuleIncludes].clear();
    m_values[gLibrariesList].clear();
    m_values[gEditorLibrariesList].clear();

    std::set<TString> includes;
    auto it = classes.begin();
    while(it != classes.end()) {
        includes.insert(TString("#include \"") + it->second + "\"\n");
        m_values[gRegisterComponents].append(TString(4, ' ') + it->first + "::registerClassFactory(m_engine);\n");
        m_values[gUnregisterComponents].append(TString(4, ' ') + it->first + "::unregisterClassFactory(m_engine);\n");
        TString value = TString("\"        \\\"") + it->first + "\\\"";
        it++;
        if(it != classes.end()) {
            value += ",";
        }
        value += "\"\n";

        m_values[gComponentNames].append(value);
    }
    m_values[gIncludes] = TString::join(StringList(includes.begin(), includes.end()), "");

    for(auto &it : modules) {
        TString name(it);
        name.remove(' ');
        if(!name.isEmpty()) {
            m_values[gRegisterModules].append(TString(8, ' ') + "engine->addModule(new " + name + "(engine));\n");
            m_values[gModuleIncludes].append(TString("#include <") + name.toLower() + ".h>\n");
            m_values[gLibrariesList].append(TString(12, ' ') + "\"" + name.toLower() + "\",\n");
        }
    }

    TString name = Editor::project()->projectName() + "-editor";
    for(auto &it : Editor::plugins()->plugins()) {
        Url info(it);
        if(name != info.baseName()) {
            m_values[gEditorLibrariesList].append(TString(12, ' ') + "\"" + info.baseName() + "\",\n");
        }
    }

    updateTemplate(dst + "/plugin.cpp", project() + "plugin.cpp");
    updateTemplate(dst + "/application.cpp", project() + "application.cpp");
}

TString NativeCodeBuilder::formatList(const StringList &list, const TString &pref, const TString &suff, const TString &sep) const {
    TString result;
    for(int i = 0; i < list.size(); ++i) {
        result += pref + (*std::next(list.begin(), i)) + suff;
        if(i < (list.size() - 1)) {
            result += sep;
        }
    }
    return result;
}

void NativeCodeBuilder::parseLogs(const TString &log) {
    for(const TString &it : log.split("\r\n")) {
        if(!it.isEmpty()) {
            if(it.contains(" error ") || it.contains(" error:")) {
                aError() << name() << it;
            } else if(it.contains(" warning ") || it.contains(" warning:")) {
                aWarning() << name() << it;
            } else {
                aInfo() << name() << it;
            }
        }
    }
}
