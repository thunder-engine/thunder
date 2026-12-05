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
#include <engine.h>

#include <editor.h>

#include <log.h>
#include <file.h>
#include <adapters/handlers/embeddedfilehandler.h>
#include <adapters/handlers/defaultfilehandler.h>
#include <systems/resourcesystem.h>

#include <global.h>

#include "main/mainwindow.h"

#include <crtdbg.h>

int main(int argc, char *argv[]) {
    Engine::setOrganizationName(COMPANY_NAME);
    Engine::setApplicationName(EDITOR_NAME);
    Engine::setApplicationVersion(TString(SDK_VERSION) + " rev " + REVISION);
    Log::setLogLevel(Log::DBG);
    File::setHandler(new EmbeddedFileHandler(new DefaultFileHandler));

    Engine engine;
    Engine::resourceSystem()->loadBundle(EDITOR_NAME);
    Editor::init(argc, argv);

    MainWindow window;
    if(!window.create()) {
        return 1;
    }

    TString project;
    if(argc > 1) {
        project = argv[1];
    }
    if(!project.isEmpty()) {
        window.onOpenProject(project);
    }

    return window.exec();
}
