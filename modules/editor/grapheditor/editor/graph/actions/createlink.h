#ifndef CREATELINK_H
#define CREATELINK_H

#include <editor/undostack.h>
#include "../graphcontrollerbase.h"

class CreateLink : public UndoCommand {
public:
    CreateLink(int sender, int oport, int receiver, int iport, GraphControllerBase *ctrl, const TString &name = "Create Link", UndoCommand *parent = nullptr);

    void undo() override;
    void redo() override;

private:
    GraphControllerBase *m_controller;

    int m_sender;
    int m_oPort;
    int m_receiver;
    int m_iPort;

    int m_index;
};

#endif // CREATELINK_H
