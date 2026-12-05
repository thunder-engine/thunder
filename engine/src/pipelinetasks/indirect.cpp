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

#include "pipelinetasks/indirect.h"

#include "components/private/postprocessorsettings.h"

#include "components/world.h"
#include "components/camera.h"

#include "resources/material.h"
#include "resources/rendertarget.h"

#include "pipelinecontext.h"
#include "commandbuffer.h"

namespace {
    const char *gEnvironmentMap("deferredIndirect/environmentMap");
    const char *gIblMap("iblMap");
};

DeferredIndirect::DeferredIndirect() :
        m_iblMaterial(nullptr),
        m_cameraTexture(Engine::objectCreate<Texture>("cameraTexture")),
        m_iblTexture(nullptr),
        m_iblTarget(Engine::objectCreate<RenderTarget>("deferredIndirect")) {

    setName("Indirect");

    m_inputs.push_back("In");
    m_inputs.push_back("Normals");
    m_inputs.push_back("Params");
    m_inputs.push_back("Depth");
    m_inputs.push_back("SSAO");
    m_inputs.push_back("SSLR");

    m_outputs.push_back(std::make_pair("Result", nullptr));

    PostProcessSettings::registerSetting(gEnvironmentMap, Variant::fromValue(m_iblTexture));

    // Building camera background color texture cubemap
    m_cameraTexture->setFormat(Texture::RGBA8);
    m_cameraTexture->setFiltering(Texture::Bilinear);
    m_cameraTexture->resize(1, 1);
    m_cameraTexture->clear();

    Texture::Surface surface;
    surface.push_back({0, 0, 0, 255});

    for(int i = 0; i < 6; i++) {
        m_cameraTexture->addSurface(surface);
    }

    // Building material instance
    Material *mtl = Engine::loadResource<Material>(".engine/IblReflections.shader");
    if(mtl) {
        m_iblMaterial = mtl->createInstance();
        m_iblMaterial->setTexture(gIblMap, m_cameraTexture);
    }

}

DeferredIndirect::~DeferredIndirect() {
    if(m_iblMaterial) {
        delete m_iblMaterial;
    }

    if(m_cameraTexture) {
        m_cameraTexture->deleteLater();
    }

    if(m_iblTexture) {
        m_iblTexture->deleteLater();
    }

    if(m_iblTarget) {
        m_iblTarget->deleteLater();
    }
}

void DeferredIndirect::analyze(World *world) {
    A_UNUSED(world);
    Camera *camera = Camera::current();
    if(camera) {
        Vector4 color(camera->color());
        if(color != m_cameraColor) {
            m_cameraColor = color;

            for(int i = 0; i < 6; i++) {
                Texture::Surface &surface = m_cameraTexture->surface(i);
                surface[0][0] = uint8_t(m_cameraColor.x * 255);
                surface[0][1] = uint8_t(m_cameraColor.y * 255);
                surface[0][2] = uint8_t(m_cameraColor.z * 255);
                surface[0][3] = uint8_t(m_cameraColor.w * 255);
            }
            m_cameraTexture->setDirty();
        }
    }

    for(auto it : m_context->culledPostEffectSettings()) {
        Texture *texture = it.first->readValue(gEnvironmentMap).value<Texture *>();
        if(texture != m_iblTexture) {
            m_iblTexture = texture;
            if(m_iblMaterial) {
                m_iblMaterial->setTexture(gIblMap, m_iblTexture ? m_iblTexture : m_cameraTexture);
            }
        }
    }
}

void DeferredIndirect::exec() {
    CommandBuffer *buffer = m_context->buffer();

    buffer->beginDebugMarker("ReflectionIndirect");
    if(m_iblMaterial) {
        buffer->setRenderTarget(m_iblTarget);
        buffer->drawMesh(PipelineContext::defaultPlane(), 0, Material::Opaque, *m_iblMaterial);
    }
    buffer->endDebugMarker();
}

void DeferredIndirect::setInput(int index, Texture *texture) {
    if(m_iblMaterial) {
        switch(index) {
            case 0: { // In
                m_iblTarget->setColorAttachment(0, texture);
                m_outputs.front().second = texture;
            } break;
            case 1: { // normalsMap
                m_iblMaterial->setTexture("normalsMap", texture);
            } break;
            case 2: { // paramsMap
                m_iblMaterial->setTexture("paramsMap", texture);
            } break;
            case 3: { // depthMap
                m_iblMaterial->setTexture("depthMap", texture);
            } break;
            case 4: { // aoMap
                m_iblMaterial->setTexture("aoMap", texture);
            } break;
            case 5: { // sslrMap
                m_iblMaterial->setTexture("sslrMap", texture);
            } break;
            default: break;
        }
    }
}
