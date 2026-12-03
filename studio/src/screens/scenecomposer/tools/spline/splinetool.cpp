/*
    This file is part of Thunder Engine.

    Copyright 2008-2026 Evgeniy Prikazchikov

    Licensed under the Apache License, Version 2.0 (the "License");
    you may not use this file except in compliance with the License.
    You may obtain a copy of the License at

        http://www.apache.org/licenses/LICENSE-2.0

    Unless required by applicable law or agreed to in writing, software
    distributed under the License is distributed on an "AS IS" BASIS,
    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
    See the License for the specific language governing permissions and
    limitations under the License.
*/
#include "splinetool.h"

#include <components/actor.h>
#include <components/transform.h>
#include <components/camera.h>

#include <viewport/handles.h>
#include <viewport/handletools.h>

#include <gizmos.h>
#include <input.h>

#include "../../objectcontroller.h"

#include "splinepanel.h"

SplineTool::SplineTool(ObjectController *controller) :
        EditorTool(),
        m_dotColor(Vector4(0.0f, 0.0f, 0.0f, 1.0f)),
        m_dotColorSelected(Vector4(1.0f, 1.0f, 1.0f, 1.0f)),
        m_lineColor(Vector4(1.0f, 1.0f, 0.0f, 1.0f)),
        m_controller(controller),
        m_spline(nullptr),
        m_splinePanel(nullptr),
        m_dotSize(0.003f),
        m_index(-1),
        m_tangent(0),
        m_canceled(false) {

}

void SplineTool::setPointIndex(int index) {
    m_index = index;
    if(m_splinePanel) {
        m_splinePanel->updateValues();
    }
}

void SplineTool::update(bool center, bool local, bool snap) {
    EditorTool::update(center, local, snap);

    Actor *actor = m_controller->selectList().begin()->object;
    if(actor) {
        Spline *spline = actor->getComponent<Spline>();
        if(spline) {
            Vector3 camera(m_controller->camera()->transform()->position());

            int hoverPoint = -1;
            int hoverTangent = 0;

            Transform *t = spline->transform();
            Matrix4 m(t->worldTransform());

            bool isDrag = m_controller->isDrag();

            const float sense = Handles::s_Sense * 0.2f;

            if(Input::isKeyDown(Input::KEY_DELETE) && m_index > -1) {
                m_controller->undoRedo()->push(new DeleteSplinePoint(this));
            }

            for(int i = 0; i < spline->pointsCount(); i++) {
                Spline::Point point(spline->point(i));

                bool selected = (i == m_index);

                Gizmos::drawSolidBox(point.position, (camera - point.position).length() * m_dotSize, selected && (m_tangent == 0) ? m_dotColorSelected : m_dotColor, &m);
                float distance = HandleTools::distanceToPoint(m, point.position, Handles::s_Mouse);
                if(distance <= sense) {
                    hoverPoint = i;
                }
                if(selected) {
                    Vector3 position(point.position);

                    Gizmos::drawLines({point.position, point.tangentIn, point.tangentOut}, {0, 1, 0, 2}, m_lineColor, &m);
                    Gizmos::drawSolidBox(point.tangentIn, (camera - point.position).length() * m_dotSize, (m_tangent == 1) ? m_dotColorSelected : m_dotColor, &m);
                    Gizmos::drawSolidBox(point.tangentOut, (camera - point.position).length() * m_dotSize, (m_tangent == 2) ? m_dotColorSelected : m_dotColor, &m);

                    distance = HandleTools::distanceToPoint(m, point.tangentIn, Handles::s_Mouse);
                    if(distance <= sense) {
                        hoverTangent = 1;
                    } else {
                        distance = HandleTools::distanceToPoint(m, point.tangentOut, Handles::s_Mouse);
                        if(distance <= sense) {
                            hoverTangent = 2;
                        }
                    }

                    if(m_tangent == 1) {
                        position = point.tangentIn;
                    } else if(m_tangent == 2) {
                        position = point.tangentOut;
                    }

                    m_world = Handles::moveTool(position, Quaternion(), isDrag);
                    if(isDrag) {
                        Vector3 delta(m_world - m_savedWorld);
                        if(m_tangent == 0) {
                            point.position += delta;
                            point.tangentIn += delta;
                            point.tangentOut += delta;
                        } else {
                            if(m_tangent == 1) {
                                point.tangentIn += delta;
                                if(!point.breaked) {
                                    point.tangentOut -= delta;
                                }
                            }
                            if(m_tangent == 2) {
                                if(!point.breaked) {
                                    point.tangentIn -= delta;
                                }
                                point.tangentOut += delta;
                            }
                        }
                        m_savedWorld = m_world;
                        spline->setPoint(m_index, point);
                        if(m_splinePanel) {
                            m_splinePanel->updateValues();
                        }
                    }
                }
            }

            if(Input::isMouseButtonUp(Input::MOUSE_LEFT) && !isDrag) {
                if(!m_canceled) {
                    if(m_index > -1 || m_tangent || hoverPoint > -1 || hoverTangent) {
                        m_controller->undoRedo()->push(new SelectSplinePoint(hoverPoint, hoverTangent, this));
                    }
                } else {
                    m_canceled = false;
                }
            }
        }
    }
}

void SplineTool::beginControl() {
    EditorTool::beginControl();

    if(m_index > -1) {
        Actor *actor = m_controller->selectList().begin()->object;
        if(actor) {
            Spline *spline = actor->getComponent<Spline>();
            if(spline) {
                m_point = spline->point(m_index);
            }
        }

        m_savedWorld = m_world;
    }
}

void SplineTool::endControl() {
    EditorTool::beginControl();

    if(m_index > -1) {
        Actor *actor = m_controller->selectList().begin()->object;
        if(actor) {
            Spline *spline = actor->getComponent<Spline>();
            if(spline) {
                Spline::Point point(spline->point(m_index));

                spline->setPoint(m_index, m_point);

                m_controller->undoRedo()->push(new ChangeSplinePoint(point, this));
            }
        }
    }
}

void SplineTool::cancelControl() {
    EditorTool::beginControl();

    if(m_index > -1) {
        Actor *actor = m_controller->selectList().begin()->object;
        if(actor) {
            Spline *spline = actor->getComponent<Spline>();
            if(spline) {
                spline->setPoint(m_index, m_point);
            }
        }

        m_canceled = true;
    }
}

TString SplineTool::icon() const {
    return ".editor/composer.png/Spline";
}

TString SplineTool::name() const {
    return "Spline Tool";
}

TString SplineTool::component() const {
    return Spline::metaClass()->name();
}

bool SplineTool::blockSelection() const {
    return true;
}

Widget *SplineTool::panel(Widget *parent) {
    if(m_splinePanel == nullptr && parent) {
        m_splinePanel = Widget::createWidget<SplinePanel>("SplinePanel", parent);
    }
    if(m_splinePanel) {
        m_splinePanel->setTool(this);
    }
    return m_splinePanel;
}

void SplineTool::update() {
    if(m_splinePanel) {
        m_splinePanel->updateValues();
    }
}

Spline *SplineTool::spline() {
    Actor *actor = m_controller->selectList().begin()->object;
    if(actor) {
        return actor->getComponent<Spline>();
    }
    return nullptr;
}

SelectSplinePoint::SelectSplinePoint(int index, int tangent, SplineTool *tool, const TString &name, UndoCommand *group) :
        UndoCommand(name, group),
        m_tool(tool),
        m_index(index),
        m_tangent(tangent) {

}
void SelectSplinePoint::redo() {
    int index = m_tool->pointIndex();
    int tangent = m_tool->tangent();

    m_tool->setTangent(m_tangent);
    if(m_tangent > 0) {
        m_tool->setPointIndex(index);
    } else {
        m_tool->setPointIndex(m_index);
    }

    m_index = index;
    m_tangent = tangent;
}

ChangeSplinePoint::ChangeSplinePoint(const Spline::Point &point, SplineTool *tool, const TString &name, UndoCommand *group) :
        UndoCommand(name, group),
        m_tool(tool),
        m_point(point) {

}
void ChangeSplinePoint::redo() {
    Spline *spline = m_tool->spline();
    if(spline) {
        int index = m_tool->pointIndex();
        Spline::Point point(spline->point(index));
        spline->setPoint(index, m_point);
        m_tool->update();

        m_point = point;
    }
}

DeleteSplinePoint::DeleteSplinePoint(SplineTool *tool, const TString &name, UndoCommand *group) :
        UndoCommand(name, group),
        m_tool(tool),
        m_index(-1),
        m_tangent(0) {

}
void DeleteSplinePoint::undo() {
    Spline *spline = m_tool->spline();
    if(spline) {
        spline->insertPoint(m_index, m_point);
        m_tool->setTangent(m_tangent);
        m_tool->setPointIndex(m_index);
    }
}
void DeleteSplinePoint::redo() {
    Spline *spline = m_tool->spline();
    if(spline) {
        m_index = m_tool->pointIndex();
        m_tangent = m_tool->tangent();
        m_point = spline->point(m_index);
        spline->removePoint(m_index);
        m_tool->setTangent(0);
        m_tool->setPointIndex(-1);
    }
}

InsertSplinePoint::InsertSplinePoint(float factor, SplineTool *tool, const TString &name, UndoCommand *group) :
        UndoCommand(name, group),
        m_tool(tool),
        m_factor(factor),
        m_index(-1) {

}
void InsertSplinePoint::undo() {
    Spline *spline = m_tool->spline();
    if(spline) {
        spline->removePoint(m_index);
        m_tool->setPointIndex(m_index - 1);
    }
}
void InsertSplinePoint::redo() {
    Spline *spline = m_tool->spline();
    if(spline) {
        m_index = m_tool->pointIndex();

        Spline::Point a = spline->point(m_index);
        if(m_index < (spline->pointsCount() - 1)) { // interpolation
            Spline::Point b = spline->point(m_index + 1);
            Vector3 v = CMIX(a.position, a.tangentOut, b.tangentIn, b.position, m_factor);
            if(a.breaked) {
                a.tangentIn = MIX(a.position, v, 0.5f);
                a.tangentOut = MIX(b.position, v, 0.5f);
            } else {
                Vector3 delta(v - a.position);
                a.tangentIn += delta;
                a.tangentOut += delta;
            }
            a.position = v;
        } else if(spline->pointsCount() > 1) { // extrapolation
            Spline::Point b = spline->point(m_index - 1);
            Vector3 delta((a.position - b.position) * m_factor);
            a.position += delta;
            a.tangentIn += delta;
            a.tangentOut += delta;
        }

        spline->insertPoint(m_index + 1, a);
        m_tool->setPointIndex(m_index + 1);
        m_index += 1;

    }
}
