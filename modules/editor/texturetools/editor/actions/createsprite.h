#ifndef CREATESPRITE_H
#define CREATESPRITE_H

#include <editor/undostack.h>
#include "../spritecontrollerinterface.h"

class CreateSprite : public UndoCommand {
public:
    CreateSprite(const Vector2 &min, const Vector2 &max, SpriteControllerInterface *ctrl, UndoCommand *group = nullptr);
    void undo() override;
    void redo() override;

protected:
    TString m_previous;
    TString m_key;
    Vector4 m_bounds;

    SpriteControllerInterface *m_controller;

};

#endif // CREATESPRITE_H
