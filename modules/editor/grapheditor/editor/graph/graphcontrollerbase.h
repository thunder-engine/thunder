#ifndef GRAPHCONTROLLERBASE_H
#define GRAPHCONTROLLERBASE_H

#include <graph/abstractnodegraph.h>

class GraphControllerBase {
public:
    virtual ~GraphControllerBase() = default;

    virtual AbstractNodeGraph *graph() = 0;
    virtual Object::ObjectList selected() = 0;
    virtual std::list<int32_t> selectedLinks() const = 0;
    virtual void selectNodes(const std::list<int32_t> &nodes) = 0;
    virtual void selectLinks(const std::list<int32_t> &links) = 0;
    virtual void composeLinks() = 0;
};

template<class Controller>
class GraphControllerAdapter final : public GraphControllerBase {
public:
    explicit GraphControllerAdapter(Controller *controller) :
            m_controller(controller) {
    }

    AbstractNodeGraph *graph() override { return m_controller->graph(); }
    Object::ObjectList selected() override { return m_controller->selected(); }
    std::list<int32_t> selectedLinks() const override { return m_controller->selectedLinks(); }
    void selectNodes(const std::list<int32_t> &nodes) override { m_controller->selectNodes(nodes); }
    void selectLinks(const std::list<int32_t> &links) override { m_controller->selectLinks(links); }
    void composeLinks() override { m_controller->composeLinks(); }

private:
    Controller *m_controller;
};

#endif // GRAPHCONTROLLERBASE_H
