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
#include <QCoreApplication>

#include <algorithm>
#include <cctype>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include <filesystem>

#include <engine.h>
#include <file.h>
#include <temporarydir.h>

#include <global.h>

#include <editor/assetmanager.h>
#include <editor/pluginmanager.h>
#include <editor/projectsettings.h>
#include <editor/editorsettings.h>
#include <editor/editorplatform.h>

#include "builder.h"
#include "rcc.h"

#include <log.h>

namespace {

struct BuilderOptions {
    std::string source;
    std::string target;
    std::string platform;
    std::string resourceManifest;
};

void printHelp(std::ostream &output, const char *program) {
    output << "Usage: " << program << " --target <directory> --source <project.forge|resources.trc> [options]\n"
           << "Thunder Engine Builder tool.\n\n"
           << "Options:\n"
           << "  -h, --help                 Display this help.\n"
           << "  -v, --version              Display version information.\n"
           << "  -s, --source <file>        Project file <.forge> or resource manifest <.trc>.\n"
           << "                             TRC paths are relative to the manifest; groups may set convert=\"true\".\n"
           << "  -t, --target <directory>   Build project or place generated C++ resources in <directory>.\n"
           << "  -p, --platform <platform>  Target platform for project builds or manifest output.\n"
           << "      --trc                  Run the resource compiler (must be the first argument).\n";
}

int parseOptions(int argc, char *argv[], BuilderOptions &options) {
    for(int i = 1; i < argc; ++i) {
        std::string argument(argv[i]);
        std::string option = argument;
        std::string value;
        bool hasValue = false;

        std::string::size_type separator = argument.find('=');
        if(separator != std::string::npos) {
            option = argument.substr(0, separator);
            value = argument.substr(separator + 1);
            hasValue = true;
        } else if(argument.size() > 2 && argument[0] == '-' && argument[1] != '-') {
            option = argument.substr(0, 2);
            value = argument.substr(2);
            if(!value.empty() && value[0] == '=') {
                value.erase(0, 1);
            }
            hasValue = true;
        }

        if(option == "-h" || option == "--help") {
            if(hasValue) {
                std::cerr << "Option " << option << " does not take a value.\n";
                return -1;
            }
            printHelp(std::cout, argv[0]);
            return 1;
        }
        if(option == "-v" || option == "--version") {
            if(hasValue) {
                std::cerr << "Option " << option << " does not take a value.\n";
                return -1;
            }
            std::cout << BUILDER_NAME << ' ' << SDK_VERSION << '\n';
            return 1;
        }

        std::string *destination = nullptr;
        if(option == "-s" || option == "--source") {
            destination = &options.source;
        } else if(option == "-t" || option == "--target") {
            destination = &options.target;
        } else if(option == "-p" || option == "--platform") {
            destination = &options.platform;
        } else if(option == "--trc") {
            std::cerr << (hasValue ? "The --trc option does not take a value.\n" :
                                     "The --trc option must be the first argument.\n");
            return -1;
        } else {
            std::cerr << "Unknown option: " << argument << '\n';
            printHelp(std::cerr, argv[0]);
            return -1;
        }

        if(!hasValue) {
            if(i + 1 >= argc) {
                std::cerr << "Missing value for " << option << ".\n";
                printHelp(std::cerr, argv[0]);
                return -1;
            }
            value = argv[++i];
        }
        if(value.empty()) {
            std::cerr << "Empty value for " << option << ".\n";
            printHelp(std::cerr, argv[0]);
            return -1;
        }
        *destination = value;
    }

    std::string sourceExtension = std::filesystem::path(options.source).extension().string();
    std::transform(sourceExtension.begin(), sourceExtension.end(), sourceExtension.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    if(sourceExtension == ".trc") {
        options.resourceManifest.swap(options.source);
    }

    if(options.platform == "editor") {
        std::cerr << "'editor' is not a target platform; omit --platform for resource generation.\n";
        return -1;
    }

    if(options.target.empty() ||
       (options.source.empty() && options.resourceManifest.empty())) {
        printHelp(std::cerr, argv[0]);
        return -1;
    }
    return 0;
}

}

int main(int argc, char *argv[]) {
    if(argc > 1 && std::string(argv[1]) == "--trc") {
        std::vector<char *> arguments;
        arguments.reserve(argc - 1);
        arguments.push_back(argv[0]);
        for(int i = 2; i < argc; ++i) {
            arguments.push_back(argv[i]);
        }
        return runResourceCompiler(static_cast<int>(arguments.size()), arguments.data());
    }

    BuilderOptions options;
    const int parseResult = parseOptions(argc, argv, options);
    if(parseResult != 0) {
        return parseResult < 0 ? 1 : 0;
    }

    QCoreApplication a(argc, argv);

    QCoreApplication::setOrganizationName(COMPANY_NAME);
    QCoreApplication::setApplicationName(BUILDER_NAME);
    QCoreApplication::setApplicationVersion(SDK_VERSION);
    Log::setLogLevel(Log::DBG);

    Engine::setOrganizationName(COMPANY_NAME);
    Engine::setApplicationName(BUILDER_NAME);
    Engine::setApplicationVersion(TString(SDK_VERSION) + " rev " + REVISION);

    Engine engine;
    Engine::setPlatformAdaptor(&EditorPlatform::instance());

    Builder *builder = new Builder();
    Log::addHandler(builder);

    aInfo() << "Starting builder...";

    Editor::init(argc, argv);

    std::unique_ptr<TemporaryDir> internalWorkspace;
    const bool manifestOnly = options.source.empty();
    std::string projectPath = options.source;
    if(manifestOnly) {
        internalWorkspace.reset(new TemporaryDir("builder"));
        if(!internalWorkspace->isValid()) {
            const TString temporaryError(internalWorkspace->errorString());

            internalWorkspace.reset(new TemporaryDir("builder", TString(options.target)));
            if(internalWorkspace->isValid()) {
                std::cerr << "Temporary location is not usable (" << temporaryError.data()
                          << "), workspace created at: " << internalWorkspace->path().data() << '\n';
            } else {
                std::cerr << "Unable to create a temporary workspace for resource generation.\n"
                          << "  temporary location: " << temporaryError.data() << '\n'
                          << "  build target: " << internalWorkspace->errorString().data() << '\n';
                return 1;
            }
        }
        projectPath = (internalWorkspace->path() + "/internal.forge").toStdString();
        const TString temporaryProjectPath(projectPath);
        File projectFile(temporaryProjectPath);
        if(!projectFile.open(File::Write)) {
            aError() << "Unable to create temporary project file:" << temporaryProjectPath;
            return 1;
        }
        if(projectFile.write("{}") != 1) {
            projectFile.close();
            aError() << "Unable to write temporary project file:" << temporaryProjectPath;
            return 1;
        }
        projectFile.close();
    }

    Editor::project()->init(projectPath, options.target, !manifestOnly);
    // Strict after project initialization
    Editor::assets()->init();

    if(!Editor::plugins()->rescanProject(Editor::project()->pluginsPath())) {
        aWarning() << "Not all plugins were loaded.";
    }
    Editor::plugins()->initSystems();

    if(!options.resourceManifest.empty() &&
       !builder->setResourceManifest(TString(options.resourceManifest), manifestOnly)) {
        return 1;
    }

    builder->setPlatform(TString(options.platform));
    return builder->run();
}
