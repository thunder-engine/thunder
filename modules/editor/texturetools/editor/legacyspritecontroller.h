#ifndef LEGACYSPRITECONTROLLER_H
#define LEGACYSPRITECONTROLLER_H

#include <viewport/legacycameracontroller.h>

#include "../converter/textureconverter.h"

#include "tools/spritetool.h"

#include "legacyspriteedit.h"
#include "spritecontrollerinterface.h"

class LegacySpriteController : public LegacyCameraController, public SpriteControllerInterface {
    Q_OBJECT

public:
    LegacySpriteController(LegacySpriteEdit *editor);

    TextureImportSettings *settings() const override { return m_settings; }
    void setSettings(TextureImportSettings *settings) override;

    void setSize(uint32_t width, uint32_t height) override;
    uint32_t width() const override { return m_width; }
    uint32_t height() const override { return m_height; }

    bool isSelected(const TString &key) const override;
    void selectElement(const TString &key) override;
    TString selectedElement() const override;

    bool isDrag() const override { return m_drag; }
    void setDrag(bool drag) override;

    Vector3 world() const override;

    UndoStack *undoRedo() const override { return m_editor->undoRedo(); }

    Object::ObjectList selected() override;

signals:
    void selectionChanged();

    void updated() override;

private:
    void drawHandles() override;

private:
    TString m_key;

    TextureImportSettings *m_settings;

    EditorTool *m_spriteTool;

    LegacySpriteEdit *m_editor;

    uint32_t m_width;
    uint32_t m_height;

    Vector3 m_world;

    bool m_drag;
};


#endif // LEGACYSPRITECONTROLLER_H
