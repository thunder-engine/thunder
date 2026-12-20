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
#include "asseteditor.h"

#include <filedialog.h>
#include <log.h>
#include <message.h>

#include <editor/assetmanager.h>
#include <editor/projectsettings.h>

AssetEditor::AssetEditor() :
        m_undoRedo(new UndoStack),
        m_active(false) {
}

AssetEditor::~AssetEditor() {
    editorClosing();
    delete m_undoRedo;
}

bool AssetEditor::isActive() const {
    return m_active;
}

void AssetEditor::setActive(bool active) {
    m_active = active;
}

StringList AssetEditor::componentGroups() const {
    return StringList();
}

Object::ObjectList AssetEditor::selected() const {
    return Object::ObjectList();
}

bool AssetEditor::maskPropertyType() const {
    return false;
}

VariantMap AssetEditor::saveState() {
    return VariantMap();
}

void AssetEditor::restoreState(const VariantMap &data) {
    A_UNUSED(data);
}

void AssetEditor::backup() {
}

void AssetEditor::restore() {
}

void AssetEditor::onActivated() {
    m_active = true;
}

void AssetEditor::onNewAsset() {
    m_settings.clear();
    m_undoRedo->clear();
}

void AssetEditor::loadAsset(AssetConverterSettings *settings) {
    m_settings = { settings };
    m_undoRedo->clear();
}

void AssetEditor::onOpenAsset() {
    if(!Editor::project() || !Editor::assets()) {
        aError() << "Unable to open an asset before the project is initialized.";
        return;
    }

    FileDialog dialog;
    dialog.setMode(FileDialog::OpenFile);
    dialog.setWindowTitle(TString("Open ") + assetType());

    StringList filters;
    for(const TString &suffix : suffixes()) {
        filters.push_back(TString("*.") + suffix);
    }
    dialog.addFilter(assetType(), filters);
    dialog.setDirectory(Editor::project()->contentPath());

    if(dialog.exec()) {
        TString path = dialog.getSelectedFile();
        if(!path.isEmpty()) {
            AssetConverterSettings *settings = Editor::assets()->fetchSettings(path);
            if(settings) {
                loadAsset(settings);
            } else {
                aWarning() << "Unable to load asset settings for" << path;
            }
        }
    }
}

void AssetEditor::onSave() {
    if(!m_settings.empty() && m_settings.front()) {
        saveAsset(m_settings.front()->source());
    }
}

void AssetEditor::onSaveAs() {
    saveAsset();
}

void AssetEditor::onCutAction() {
}

void AssetEditor::onCopyAction() {
}

void AssetEditor::onPasteAction() {
}

void AssetEditor::onUndoAction() {
    m_undoRedo->undo();
}

void AssetEditor::onRedoAction() {
    m_undoRedo->redo();
}

void AssetEditor::onObjectCreate(const TString &type) {
    A_UNUSED(type);
}

void AssetEditor::onObjectsSelected(bool force) {
    A_UNUSED(force);
}

void AssetEditor::changeParent(const Object::ObjectList &objects, Object *parent, int position) {
    A_UNUSED(objects);
    A_UNUSED(parent);
    A_UNUSED(position);
}

std::list<Widget *> AssetEditor::propertiesActionWidgets(Object *object) {
    A_UNUSED(object);
    return std::list<Widget *>();
}

void AssetEditor::onDropAsset(const TString &path, bool additive) {
    A_UNUSED(path);
    A_UNUSED(additive);
}

void AssetEditor::onSelectionDeleted() {
}

void AssetEditor::onUpdated() {
    updated();
}

void AssetEditor::onObjectsChanged(const TString &property, const Variant &value) {
    A_UNUSED(property);
    A_UNUSED(value);
}

std::list<AssetConverterSettings *> &AssetEditor::openedDocuments() {
    return m_settings;
}

UndoStack *AssetEditor::undoRedo() const {
    return m_undoRedo;
}

bool AssetEditor::isModified() const {
    return !m_undoRedo->isClean();
}

bool AssetEditor::checkSave() {
    if(!isModified()) {
        return true;
    }

    Message message;
    message.setIcon(Message::Question);
    message.setText("The asset has been modified.");
    message.setInformativeText("Do you want to save your changes?");
    message.setStandardButtons(Message::Yes | Message::No | Message::Cancel);
    message.setDefaultButton(Message::Cancel);

    const int result = message.exec();
    if(result == Message::Cancel) {
        return false;
    }
    if(result == Message::Yes) {
        onSave();
        return !isModified();
    }

    discardChanges();
    return true;
}

void AssetEditor::cleanModified() const {
    m_undoRedo->setClean();
}

void AssetEditor::discardChanges() {
    cleanModified();
}

void AssetEditor::saveAsset(const TString &path) {
    A_UNUSED(path);
    cleanModified();
}

void AssetEditor::updated() {
    emitSignal(_SIGNAL(updated()));
}

void AssetEditor::objectsHierarchyChanged(Object *root) {
    emitSignal(_SIGNAL(objectsHierarchyChanged(Object *)), Variant::fromValue(root));
}

void AssetEditor::selectionChanged() {
    emitSignal(_SIGNAL(selectionChanged()));
}

void AssetEditor::objectsChanged(const TString &property, const Variant &value) {
    emitSignal(_SIGNAL(objectsChanged(TString,Variant)), property, value);
}

void AssetEditor::copyPasteChanged() {
    emitSignal(_SIGNAL(copyPasteChanged()));
}

void AssetEditor::dropAsset(const TString &path) {
    emitSignal(_SIGNAL(dropAsset(TString)), path);
}

void AssetEditor::editorClosing() {
    emitSignal(_SIGNAL(editorClosing()));
}
