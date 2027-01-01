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
#include "rendermtsystem.h"

#include <components/camera.h>
#include <components/world.h>

#include "resources/meshmt.h"
#include "resources/texturemt.h"
#include "resources/materialmt.h"
#include "resources/rendertargetmt.h"
#include "resources/computebuffermt.h"
#include "resources/computeshadermt.h"

#include "systems/resourcesystem.h"

#include "commandbuffermt.h"
#include "wrappermt.h"

#include <pipelinecontext.h>
#if defined(__APPLE__)
#include <objc/message.h>
#include <objc/runtime.h>
#include <QuartzCore/QuartzCore.hpp>
#endif

static int32_t registered = 0;

RenderMtSystem::RenderMtSystem(Engine *engine) :
        RenderSystem(),
        m_engine(engine),
        m_currentLayer(nullptr) {

    PROFILE_FUNCTION();

    if(registered == 0) {
        ResourceSystem *system = Engine::resourceSystem();

        TextureMt::registerClassFactory(system);
        RenderTargetMt::registerClassFactory(system);
        MaterialMt::registerClassFactory(system);
        MeshMt::registerClassFactory(system);
        ComputeBufferMt::registerClassFactory(system);
        ComputeShaderMt::registerClassFactory(system);

        CommandBufferMt::registerClassFactory(system);
    }
    ++registered;
}

RenderMtSystem::~RenderMtSystem() {
    PROFILE_FUNCTION();

    --registered;
    if(registered == 0) {
        ResourceSystem *system = Engine::resourceSystem();

        TextureMt::unregisterClassFactory(system);
        RenderTargetMt::unregisterClassFactory(system);
        MaterialMt::unregisterClassFactory(system);
        MeshMt::unregisterClassFactory(system);
        ComputeBufferMt::unregisterClassFactory(system);
        ComputeShaderMt::unregisterClassFactory(system);

        CommandBufferMt::unregisterClassFactory(system);
    }

    setName("RenderMT");
}
/*!
    Initialization of render.
*/
bool RenderMtSystem::init() {
    PROFILE_FUNCTION();

    return RenderSystem::init();
}
/*!
    Main drawing procedure.
*/
void RenderMtSystem::update(World *world) {
    PROFILE_FUNCTION();

    PipelineContext *context = pipelineContext();
    if(context) {
        NS::AutoreleasePool *pool = NS::AutoreleasePool::alloc()->init();

        void *layer = RenderSystem::windowHandle();
        if(layer) {
            setCurrentView(layer);
        }

        if(!m_currentLayer) {
            pool->release();
            return;
        }

        MTL::CommandBuffer *cmdMt = WrapperMt::queue()->commandBuffer();
        RenderTargetMt *defaultTarget = static_cast<RenderTargetMt *>(context->defaultTarget());
        if(!defaultTarget) {
            pool->release();
            return;
        }

#if defined(__APPLE__)
        using SendDrawable = void *(*)(void *, SEL);
        CA::MetalDrawable *drawable =
                reinterpret_cast<CA::MetalDrawable *>(reinterpret_cast<SendDrawable>(objc_msgSend)(
                        m_currentLayer, sel_registerName("nextDrawable")));
#else
        CA::MetalDrawable *drawable = nullptr;
#endif
        if(!drawable) {
            pool->release();
            return;
        }

        MTL::RenderPassDescriptor *desc = MTL::RenderPassDescriptor::alloc()->init();
        if(!desc) {
            pool->release();
            return;
        }
        MTL::RenderPassColorAttachmentDescriptor *color =
                MTL::RenderPassColorAttachmentDescriptor::alloc()->init();
        if(!color) {
            desc->release();
            pool->release();
            return;
        }
        color->setTexture(drawable->texture());
        color->setClearColor(MTL::ClearColor(0.0, 0.0, 0.0, 0.0));
        color->setLoadAction((defaultTarget->flags() & RenderTarget::ClearColor)
                             ? MTL::LoadActionClear : MTL::LoadActionDontCare);
        color->setStoreAction(MTL::StoreActionStore);
        desc->colorAttachments()->setObject(color, 0);
        defaultTarget->setNativeHandle(desc);

        CommandBufferMt *cmd = static_cast<CommandBufferMt *>(context->buffer());
        cmd->begin(cmdMt);
        RenderSystem::update(world);
        cmd->end();
        
        cmdMt->presentDrawable(drawable);
        cmdMt->commit();

        pool->release();
    }
}

void RenderMtSystem::setCurrentView(void *layer) {
    m_currentLayer = layer;
}
