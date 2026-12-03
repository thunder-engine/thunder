/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#include "filepathedit.h"

#include <components/button.h>
#include <components/lineedit.h>
#include <components/layout.h>

#include <editor/assetconverter.h>
#include <editor/projectsettings.h>
#include <filedialog.h>
#include <url.h>

FilePathPropertyEditor::FilePathPropertyEditor() :
        PropertyEdit(),
        m_file(false) {
    m_path = Widget::createWidget<LineEdit>("FilePathValue", this);
    m_select = Widget::createWidget<Button>("SelectFilePath", this);
    if(m_path) {
        m_path->setSize(Vector2(0.0f, 24.0f));
        m_path->setSelectAllOnFocus(true);
        addEditor(m_path);
        connect(m_path, _SIGNAL(editingFinished()), this, _SLOT(onEditingFinished()));
    }
    if(m_select) {
        m_select->setText("...");
        m_select->setSize(Vector2(28.0f, 24.0f));
        m_select->setHorizontalPolicy(Widget::Fixed);
        m_select->setVerticalPolicy(Widget::Fixed);
        editorLayout()->addWidget(m_select);
        connect(m_select, _SIGNAL(clicked()), this, _SLOT(onSelectClicked()));
    }
}

void FilePathPropertyEditor::setFileMode(bool file) {
    m_file = file;
}

Variant FilePathPropertyEditor::data() const {
    return m_path ? Variant(m_path->text()) : Variant();
}

void FilePathPropertyEditor::setData(const Variant &data) {
    if(m_path && data.isValid()) {
        m_path->setText(data.toString());
    }
}

void FilePathPropertyEditor::setMixedValue(bool mixed) {
    PropertyEdit::setMixedValue(mixed);
    if(m_path && mixed) {
        m_path->setText(TString());
        m_path->setPlaceholderText("Multiple Values");
    }
}

void FilePathPropertyEditor::onSelectClicked() {
    Url url(m_path ? m_path->text() : TString());
    FileDialog dialog;
    dialog.setDirectory(url.dir().isEmpty() ? Editor::project()->contentPath() : url.absoluteDir());
    if(m_file) {
        dialog.setWindowTitle("Select File");
        dialog.setMode(FileDialog::OpenFile);
    } else {
        dialog.setWindowTitle("Open Directory");
        dialog.setMode(FileDialog::OpenDirectory);
    }
    if(dialog.exec()) {
        const TString path = dialog.getSelectedFile();
        if(!path.isEmpty() && m_path) {
            m_path->setText(path);
            editFinished();
        }
    }
}

void FilePathPropertyEditor::onEditingFinished() {
    editFinished();
}

PropertyEdit *FilePathPropertyEditor::createEditor(uint32_t type, const TString &editor) {
    if(type == MetaType::STRING && editor == "FilePath") {
        FilePathPropertyEditor *result = new FilePathPropertyEditor();
        result->setFileMode(true);
        return result;
    }
    return nullptr;
}
