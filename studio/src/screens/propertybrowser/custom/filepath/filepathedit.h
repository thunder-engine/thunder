/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#ifndef FILEPATHEDIT_H
#define FILEPATHEDIT_H

#include <editor/propertyedit.h>

class Button;
class LineEdit;

class FilePathPropertyEditor : public PropertyEdit {
    A_OBJECT(FilePathPropertyEditor, PropertyEdit, Editor)
    A_METHODS(
        A_SLOT(FilePathPropertyEditor::onSelectClicked),
        A_SLOT(FilePathPropertyEditor::onEditingFinished)
    )
    A_NOENUMS()
    A_NOPROPERTIES()
public:
    FilePathPropertyEditor();
    void setFileMode(bool file);

    Variant data() const override;
    void setData(const Variant &data) override;
    void setMixedValue(bool mixed) override;

    static PropertyEdit *createEditor(uint32_t type, const TString &editor);

private:
    void onSelectClicked();
    void onEditingFinished();

    LineEdit *m_path = nullptr;
    Button *m_select = nullptr;
    bool m_file;
};

#endif // FILEPATHEDIT_H
