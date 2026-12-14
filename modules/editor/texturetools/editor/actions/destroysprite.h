#ifndef DESTROYSPRITE_H
#define DESTROYSPRITE_H

#include <editor/undostack.h>
#include "../spritecontrollerinterface.h"

class DestroySprite : public UndoCommand {
public:
    DestroySprite(SpriteControllerInterface *ctrl, UndoCommand *group = nullptr);
    void undo() override;
    void redo() override;

protected:
    TString m_key;

    VariantMap m_back;

    SpriteControllerInterface *m_controller;

};

#endif // DESTROYSPRITE_H
