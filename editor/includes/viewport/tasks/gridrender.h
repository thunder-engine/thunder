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
#ifndef GRIDRENDER_H
#define GRIDRENDER_H

#include "pipelinetask.h"
#include "pipelinecontext.h"
#include "commandbuffer.h"

#include "camera.h"
#include "transform.h"

#include "rendertarget.h"

#include "editor/editorsettings.h"

#include "../legacycameracontroller.h"

namespace {
    const char *gGridColor("Viewport/Grid/Color");
}

class GridRender : public PipelineTask {
public:
    GridRender() :
            m_controller(nullptr),
            m_resultTarget(Engine::objectCreate<RenderTarget>("Grid.ResultTarget")),
            m_plane(PipelineContext::defaultPlane()),
            m_grid(nullptr),
            m_scale(1.0f) {

        Material *m = Engine::loadResource<Material>(".editor/grid.shader");
        if(m) {
            m_grid = m->createInstance();
            int yOnly = 0;
            int ortho = 0;
            int gridMode = 0;
            Vector2 gridOffset(0.0f);
            m_grid->setInteger("ortho", &ortho);
            m_grid->setInteger("yOnly", &yOnly);
            m_grid->setInteger("gridMode", &gridMode);
            m_grid->setVector2("gridOffset", &gridOffset);
        }

        m_inputs.push_back("In");
        m_inputs.push_back("depthMap");

        m_outputs.push_back(std::make_pair("Result", nullptr));

        connect(Editor::settings(), _SIGNAL(updated()), this, _SLOT(loadSettings()));

        Editor::settings()->registerValue(gGridColor, Vector4(0.4f, 0.4f, 0.4f, 0.4f), "editor=Color");

        loadSettings();
    }

    void setController(CameraControllerCore *ctrl) {
        m_controller = ctrl;
    }

    void loadSettings() {
        m_gridColor = Editor::settings()->value(gGridColor).toVector4();
        if(m_grid) {
            m_grid->setVector4("mainColor", &m_gridColor);
        }
    }

    int scale() const {
        return m_scale;
    }

    void setInput(int index, Texture *texture) override {
        if(texture) {
            if(texture->depthBits() > 0) {
                m_resultTarget->setDepthAttachment(texture);
            } else {
                m_resultTarget->setColorAttachment(0, texture);

                m_outputs.front().second = texture;
            }
        }
    }

private:
    void exec() override {
        Camera *camera = Camera::current();

        Transform *transform = camera->transform();
        Vector3 cam = transform->position();
        Vector3 pos(cam.x, 0.0f, cam.z);
        uint32_t hash = transform->hash();

        Quaternion rot;

        Vector3 planeScale(1.0f);

        enum OreintationTypes {
            XZ,
            XY,
            ZY
        };

        int orientation = XZ;

        float zoom = 0.0f;

        Vector4 gridColor(m_gridColor);

        int32_t ortho = camera->orthographic() ? 1 : 0;
        if(ortho) {
            float height = camera->orthoSize();
            Mathf::hashCombine(hash, height);

            m_scale = 1.0f;
            while(m_scale < height * 0.01f) {
                m_scale *= 10;
            }

            zoom = height / (float)m_height;
            float i;
            gridColor.w = modf(height / (float)m_scale, &i);

            planeScale = Vector3(height * camera->ratio(), height, 1.0f);

            float depth = camera->farPlane() * 0.5f;
            LegacyCameraController::Axis axis = LegacyCameraController::Axis::Z;
            if(m_controller) {
                axis = m_controller->gridAxis();
            }

            switch(axis) {
                case LegacyCameraController::Axis::X: {
                    rot = Quaternion(Vector3(0, 1, 0), 90.0f);
                    pos = Vector3(cam.x/* + ((side == LegacyCameraController::ViewSide::VIEW_LEFT) ? depth : -depth)*/, cam.y, cam.z);
                    orientation = ZY;
                } break;
                case LegacyCameraController::Axis::Y: {
                    rot = Quaternion(Vector3(1, 0, 0), 90.0f);
                    pos = Vector3(cam.x, cam.y/* + ((side == LegacyCameraController::ViewSide::VIEW_TOP) ? -depth : depth)*/, cam.z);
                    orientation = XZ;
                } break;
                case LegacyCameraController::Axis::Z: {
                    rot = Quaternion();
                    pos = Vector3(cam.x, cam.y, cam.z/* + ((side == LegacyCameraController::ViewSide::VIEW_FRONT) ? -depth : depth)*/);
                    orientation = XY;
                } break;
                default: break;
            }

            if(camera->isScreenSpace()) {
                pos += planeScale * 0.5f;
            }

        } else {
            Ray ray = camera->castRay(0.0f, 0.0f);

            Ray::Hit hit;
            ray.intersect(Plane(Vector3(0, 0, 0), Vector3(1, 0, 0), Vector3(0, 0, 1)), &hit, true);

            float length = MIN(hit.distance, camera->farPlane()) * 0.01f;

            m_scale = 1;
            while(m_scale < length) {
                m_scale *= 10;
            }

            zoom = m_scale * 0.01f;

            planeScale = m_scale * 1000.0f;

            pos.y = 0.0f;

            rot = Quaternion(Vector3(1, 0, 0), 90.0f);
        }

        if(m_grid) {
            m_grid->setTransform(Matrix4(pos, rot, planeScale), 0, hash);
            m_grid->setInteger("ortho", &ortho);
            float scale = static_cast<float>(m_scale);
            m_grid->setFloat("scale", &scale);
            m_grid->setFloat("width", &zoom);
            m_grid->setInteger("orientation", &orientation);
            m_grid->setVector4("gridColor", &gridColor);

            CommandBuffer *buffer = m_context->buffer();

            buffer->beginDebugMarker("GridRender");

            buffer->setRenderTarget(m_resultTarget);
            buffer->drawMesh(m_plane, 0, Material::Translucent, *m_grid);

            buffer->endDebugMarker();
        }
    }

private:
    Vector4 m_gridColor;

    CameraControllerCore *m_controller;

    RenderTarget *m_resultTarget;

    Mesh *m_plane;

    MaterialInstance *m_grid;

    int m_scale;

};

#endif // GRIDRENDER_H
