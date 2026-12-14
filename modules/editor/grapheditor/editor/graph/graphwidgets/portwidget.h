#ifndef PORTWIDGET_H
#define PORTWIDGET_H

#include <frame.h>

class NodePort;
class Label;

class PortWidget : public Widget {
    A_OBJECT(PortWidget, Widget, Editor/Graph)

    A_METHODS(
        A_SIGNAL(PortWidget::pressed),
        A_SIGNAL(PortWidget::released)
    )

public:
    PortWidget();
    ~PortWidget();

    void portUpdate();

    NodePort *port() const;
    void setNodePort(NodePort *port);
    void setLabelVisible(bool visible);

    Frame *knob() const;

public:
    void pressed(int position);

    void released(int position);

private:
    void update(const Vector2 &pos) override;

    void composeComponent() override;

private:
    NodePort *m_port;

    Label *m_label;
    Widget *m_editor;

    Frame *m_knob;

    bool m_hovered;

};

#endif // PORTWIDGET_H
