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
#include <editor.h>

#include "projectsettings.h"
#include "editorsettings.h"
#include "pluginmanager.h"

#include "editor/editorgadget.h"
#include "editor/asseteditor.h"
#include "editor/documentmodel.h"
#include "editor/assetmanager.h"

#include <url.h>

#include <algorithm>

/*!
    \module Editor

    \title Thunder Engine Editor API's

    \brief Contains Editor management classes.
*/

/*!
    \class Editor
    \brief Provides access to the editor's documents, gadgets, settings, and plugins.
    \inmodule Editor

    The Editor class coordinates the main editor services and the currently
    opened asset editors.
*/

std::list<EditorGadget *> Editor::s_gadgets;

AssetEditor *Editor::s_currentEditor = nullptr;
DocumentModel *Editor::s_documentModel = nullptr;

EditorSettings *Editor::s_editorSettings = nullptr;
ProjectSettings *Editor::s_projectSettings = nullptr;
AssetManager *Editor::s_assetManager = nullptr;
PluginManager *Editor::s_pluginManager = nullptr;

TString Editor::m_binPath;

Editor::Editor() {

}

Editor::~Editor() {

}

void Editor::init(int argc, char *argv[]) {
    if(argc > 0) {
        Url url(argv[0]);
        m_binPath = url.absoluteDir();
    }

    Editor::plugins()->init(&Engine::instance());
}

void Editor::initDocumentSystem() {
    s_documentModel = new DocumentModel;
    for(auto &it : Editor::plugins()->extensions("editor")) {
        addEditor(reinterpret_cast<AssetEditor *>(Editor::plugins()->getPluginObject(it)));
    }
    for(auto &it : Editor::plugins()->extensions("gadget")) {
        addGadget(reinterpret_cast<EditorGadget *>(Editor::plugins()->getPluginObject(it)));
    }
}

void Editor::backup() {
    if(s_documentModel) {
        for(AssetEditor *editor : s_documentModel->documents()) {
            editor->backup();
        }
    }
}

void Editor::restore() {
    if(s_documentModel) {
        for(AssetEditor *editor : s_documentModel->documents()) {
            editor->restore();
        }
    }
}

void Editor::addEditor(AssetEditor *editor) {
    if(s_documentModel) {
        s_documentModel->addEditor(editor);
    }
}

bool Editor::closeEditor(AssetEditor *editor) {
    if(!s_documentModel || !s_documentModel->closeFile(editor)) {
        return false;
    }
    if(s_currentEditor == editor) {
        setCurrentEditor(nullptr);
    }
    return true;
}

AssetEditor *Editor::openAssetFile(const TString &path) {
    AssetEditor *editor = s_documentModel ? s_documentModel->openFile(path) : nullptr;
    if(editor) {
        setCurrentEditor(editor);
    }
    return editor;
}

AssetEditor *Editor::currentEditor() {
    return s_documentModel ? s_documentModel->currentEditor() : s_currentEditor;
}

void Editor::setCurrentEditor(AssetEditor *editor) {
    AssetEditor *previous = s_currentEditor;
    s_currentEditor = editor;
    
    if(previous && previous != editor) {
        previous->setActive(false);
    }
    
    if(s_documentModel) {
        s_documentModel->setCurrentEditor(editor);
    }
    for(EditorGadget *gadget : s_gadgets) {
        gadget->setCurrentEditor(editor);
    }
}

std::list<AssetEditor *> Editor::documents() {
    return s_documentModel ? s_documentModel->documents() : std::list<AssetEditor *>();
}

void Editor::addGadget(EditorGadget *gadget) {
    if(gadget && std::find(s_gadgets.begin(), s_gadgets.end(), gadget) == s_gadgets.end()) {
        s_gadgets.push_back(gadget);
        gadget->setCurrentEditor(s_currentEditor);

        if(s_documentModel) {
            connect(s_documentModel, _SIGNAL(updated()), gadget, _SLOT(onUpdated()));
            connect(s_documentModel, _SIGNAL(selectionChanged()), gadget, _SLOT(onSelectionChanged()));
        }
    }
}

std::list<EditorGadget *> Editor::gadgets() {
    return s_gadgets;
}

EditorSettings *Editor::settings() {
    if(s_editorSettings == nullptr) {
        s_editorSettings = new EditorSettings;
    }
    return s_editorSettings;
}

ProjectSettings *Editor::project() {
    if(s_projectSettings == nullptr) {
        s_projectSettings = new ProjectSettings;
    }
    return s_projectSettings;
}

AssetManager *Editor::assets() {
    if(s_assetManager == nullptr) {
        s_assetManager = new AssetManager;
    }
    return s_assetManager;
}

PluginManager *Editor::plugins() {
    if(s_pluginManager == nullptr) {
        s_pluginManager = new PluginManager;
    }
    return s_pluginManager;
}

TString Editor::applicationDirPath() {
    return m_binPath;
}
