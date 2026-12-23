#ifndef CHANGENODEPROPERTY_H
#define CHANGENODEPROPERTY_H

#include <editor/undostack.h>
#include "../graphcontrollerbase.h"

class ChangeNodeProperty : public UndoCommand {
public:
    ChangeNodeProperty(const Object::ObjectList &objects, const TString &property, const Variant &value, GraphControllerBase *ctrl, const TString &name, UndoCommand *group = nullptr);
    void undo() override;
    void redo() override;

protected:
    TString m_property;

    Variant m_value;

    std::list<uint32_t> m_objects;

    GraphControllerBase *m_controller;

};

#endif // CHANGENODEPROPERTY_H
