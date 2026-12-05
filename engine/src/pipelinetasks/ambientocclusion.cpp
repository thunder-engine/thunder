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

#include "pipelinetasks/ambientocclusion.h"

#include "components/private/postprocessorsettings.h"

#include "resources/material.h"
#include "resources/rendertarget.h"

#include "pipelinecontext.h"
#include "commandbuffer.h"

#define KERNEL_SIZE 16

namespace {
    const char *gAmbientOcclusion("g.ambientocclusion");

    const char *gAmbientRadius("ambientOcclusion/radius");
    const char *gAmbientBias("ambientOcclusion/bias");
    const char *gAmbientPower("ambientOcclusion/power");
};

AmbientOcclusion::AmbientOcclusion() :
        m_noiseTexture(Engine::objectCreate<Texture>("aoNoiseTexture")),
        m_aoTexture(Engine::objectCreate<Texture>("aoOcclusion")),
        m_blurTexture(Engine::objectCreate<Texture>("aoBlur")),
        m_aoTarget(Engine::objectCreate<RenderTarget>("aoTarget")),
        m_blurTarget(Engine::objectCreate<RenderTarget>("aoBlurTarget")),
        m_occlusion(nullptr),
        m_blur(nullptr),
        m_radius(0.2f),
        m_bias(0.025f),
        m_power(2.0f),
        m_toDisable(false) {

    setName("AmbientOcclusion");

    Engine::setValue(gAmbientOcclusion, m_enabled);

    PostProcessSettings::registerSetting(gAmbientRadius, m_radius);
    PostProcessSettings::registerSetting(gAmbientBias, m_bias);
    PostProcessSettings::registerSetting(gAmbientPower, m_power);

    m_noiseTexture->setFormat(Texture::RGBA32Float);
    m_noiseTexture->setWrap(Texture::Repeat);
    m_noiseTexture->setFiltering(Texture::None);
    m_noiseTexture->resize(4, 4);

    Texture::Surface &s = m_noiseTexture->surface(0);

    Vector4 *ptr = reinterpret_cast<Vector4 *>(s.front().data());
    for(int32_t i = 0; i < KERNEL_SIZE; i++) {
        ptr[i].x = RANGE(0.0f, 1.0f) * 2.0f - 1.0f;
        ptr[i].y = RANGE(0.0f, 1.0f) * 2.0f - 1.0f;
        ptr[i].z = 0.0f;
        ptr[i].w = 0.0f;

        //ptr[i].normalize();
    }

    m_aoTexture->setFormat(Texture::R8);
    m_aoTexture->setFlags(Texture::Render);

    m_aoTarget->setColorAttachment(0, m_aoTexture);

    m_blurTexture->setFormat(Texture::R8);
    m_blurTexture->setFlags(Texture::Render);

    m_blurTarget->setColorAttachment(0, m_blurTexture);
    m_blurTarget->setFlags(RenderTarget::ClearColor);
    m_blurTarget->setClearColor(Vector4(1.0f));

    {
        Material *material = Engine::loadResource<Material>(".engine/SSAO.shader");
        if(material) {
            m_occlusion = material->createInstance();

            Vector3 samplesKernel[KERNEL_SIZE];
            for(int32_t i = 0; i < KERNEL_SIZE; i++) {
                samplesKernel[i].x = RANGE(0.0f, 1.0f) * 2.0f - 1.0f;
                samplesKernel[i].y = RANGE(0.0f, 1.0f) * 2.0f - 1.0f;
                samplesKernel[i].z = RANGE(0.0f, 1.0f);

                samplesKernel[i].normalize();
                samplesKernel[i] *= RANGE(0.0f, 1.0f);

                float scale = static_cast<float>(i) / KERNEL_SIZE;
                scale = MIX(0.1f, 1.0f, scale * scale);
                samplesKernel[i] *= scale;
            }
            m_occlusion->setVector3("samplesKernel", samplesKernel);
            m_occlusion->setTexture("noiseMap", m_noiseTexture);

            m_occlusion->setFloat("radius", &m_radius);
            m_occlusion->setFloat("bias", &m_bias);
            m_occlusion->setFloat("power", &m_power);
        }
    }
    {
        Material *material = Engine::loadResource<Material>(".engine/BlurOcclusion.shader");
        if(material) {
            m_blur = material->createInstance();
            m_blur->setTexture("aoMap", m_aoTexture);
        }
    }

    m_outputs.push_back(std::make_pair(m_blurTexture->name(), m_blurTexture));
}

AmbientOcclusion::~AmbientOcclusion() {
    if(m_noiseTexture) {
        m_noiseTexture->deleteLater();
    }
    if(m_aoTexture) {
        m_aoTexture->deleteLater();
    }
    if(m_blurTexture) {
        m_blurTexture->deleteLater();
    }

    if(m_aoTarget) {
        m_aoTarget->deleteLater();
    }
    if(m_blurTarget) {
        m_blurTarget->deleteLater();
    }

    delete m_occlusion;
    delete m_blur;
}

void AmbientOcclusion::analyze(World *world) {
    A_UNUSED(world);
    float radius = PostProcessSettings::defaultValue(gAmbientRadius).toFloat();
    float bias = PostProcessSettings::defaultValue(gAmbientBias).toFloat();
    float power = PostProcessSettings::defaultValue(gAmbientPower).toFloat();
    for(auto pool : m_context->culledPostEffectSettings()) {
        const PostProcessSettings *settings = pool.first;
        Variant radiusValue = settings->readValue(gAmbientRadius);
        if(radiusValue.isValid()) {
            radius = MIX(m_radius, radiusValue.toFloat(), pool.second);
        }
        Variant biasValue = settings->readValue(gAmbientBias);
        if(biasValue.isValid()) {
            bias = MIX(bias, biasValue.toFloat(), pool.second);
        }
        Variant powerValue = settings->readValue(gAmbientPower);
        if(powerValue.isValid()) {
            power = MIX(power, powerValue.toFloat(), pool.second);
        }
    }
    if(radius != m_radius) {
        m_radius = radius;
        if(m_occlusion) {
            m_occlusion->setFloat("radius", &m_radius);
        }
    }
    if(bias != m_bias) {
        m_bias = bias;
        if(m_occlusion) {
            m_occlusion->setFloat("bias", &m_bias);
        }
    }
    if(power != m_power) {
        m_power = power;
        if(m_occlusion) {
            m_occlusion->setFloat("power", &m_power);
        }
    }
}

void AmbientOcclusion::exec() {
    CommandBuffer *buffer = m_context->buffer();

    buffer->beginDebugMarker("AmbientOcclusion");

    buffer->setViewport(0, 0, m_aoTexture->width(), m_aoTexture->height());
    if(m_toDisable) {
        buffer->setRenderTarget(m_blurTarget);
        m_enabled = false;
        m_toDisable = false;
    } else {
        if(m_occlusion) {
            buffer->setRenderTarget(m_aoTarget);
            buffer->drawMesh(PipelineContext::defaultPlane(), 0, Material::Opaque, *m_occlusion);
        }

        if(m_blur) {
            buffer->setRenderTarget(m_blurTarget);
            buffer->drawMesh(PipelineContext::defaultPlane(), 0, Material::Opaque, *m_blur);
        }
    }

    buffer->endDebugMarker();
}

void AmbientOcclusion::resize(int32_t width, int32_t height) {
    PipelineTask::resize(width, height);

    m_aoTexture->resize(width, height);
    m_blurTexture->resize(width, height);
}

void AmbientOcclusion::setEnabled(bool enable) {
    if(!enable) {
        m_toDisable = true;
    } else {
        m_enabled = enable;
    }
}
