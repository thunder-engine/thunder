#ifndef SELECTSPRITE_H
#define SELECTSPRITE_H

#include <editor/undostack.h>
#include "../spritecontrollerinterface.h"

class SelectSprite : public UndoCommand {
public:
    SelectSprite(const TString &key, SpriteControllerInterface *ctrl, UndoCommand *group = nullptr);
    void undo() override;
    void redo() override;

protected:
    TString m_key;

    SpriteControllerInterface *m_controller;

};

#endif // SELECTSPRITE_H
