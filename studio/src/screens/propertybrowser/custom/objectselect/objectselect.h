/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#ifndef OBJECTSELECT_H
#define OBJECTSELECT_H

#include <editor/propertyedit.h>

class Button;
class Frame;
class Image;
class LineEdit;
class ObjectPicker;
class Scene;
class Sprite;

class ReferencePropertyEditor : public PropertyEdit {
    A_OBJECT(ReferencePropertyEditor, PropertyEdit, Editor)
    A_METHODS(
        A_SLOT(ReferencePropertyEditor::onSelectClicked),
        A_SLOT(ReferencePropertyEditor::onObjectSelected),
        A_SLOT(ReferencePropertyEditor::onClearRequested)
    )
    A_NOENUMS()
    A_NOPROPERTIES()
public:
    ReferencePropertyEditor();
    ~ReferencePropertyEditor() override;

    void setReferenceType(uint32_t type, bool resource);

    void setObjects(const Object::ObjectList &objects, const TString &property) override;
    void setEditorHint(const TString &hint) override;
    Variant data() const override;
    void setData(const Variant &data) override;
    void setMixedValue(bool mixed) override;

    static PropertyEdit *createEditor(uint32_t type, const TString &editor);

protected:
    bool onDrop(const TString &mimeType, const TString &data, int x, int y) override;

private:
    bool setSelectedObject(Object *object);
    void setObjectData(const Variant &data);
    void setTemplateData(const Variant &data);
    void setAssetIcon(Sprite *sprite);

    void onSelectClicked();
    void onObjectSelected(Object *object);
    void onClearRequested();

    Variant m_data;

    uint32_t m_type;
    bool m_resource;

    TString m_hint;
    TString m_referenceType;

    Image *m_icon = nullptr;
    LineEdit *m_value = nullptr;
    Button *m_select = nullptr;
    Scene *m_scene = nullptr;
};

#endif // OBJECTSELECT_H
