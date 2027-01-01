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
#include "commandbuffermt.h"

#include "resources/meshmt.h"
#include "resources/materialmt.h"
#include "resources/rendertargetmt.h"
#include "resources/computeshadermt.h"
#include <algorithm>

CommandBufferMt::CommandBufferMt() :
        m_commandBuffer(nullptr),
        m_encoder(nullptr),
        m_renderPassDescriptor(nullptr),
        m_currentFrame(0) {

}

void CommandBufferMt::begin(MTL::CommandBuffer *cmd) {
    PROFILE_FUNCTION();

    m_commandBuffer = cmd;
    m_currentFrame = (m_currentFrame + 1) % WrapperMt::framesInFlight();

    CommandBuffer::begin();
}

void CommandBufferMt::end() {
    if(m_encoder) {
        m_encoder->endEncoding();
        m_encoder = nullptr;
    }
    m_renderPassDescriptor = nullptr;
}

MTL::RenderCommandEncoder *CommandBufferMt::encoder() const {
    return m_encoder;
}

bool CommandBufferMt::refreshRenderEncoder() {
    RenderTargetMt *target = static_cast<RenderTargetMt *>(m_target);
    if(!target || !m_commandBuffer) {
        if(m_encoder) {
            m_encoder->endEncoding();
            m_encoder = nullptr;
        }
        m_renderPassDescriptor = nullptr;
        return false;
    }

    MTL::RenderPassDescriptor *descriptor = target->nativeHandle();
    if(!descriptor) {
        if(m_encoder) {
            m_encoder->endEncoding();
            m_encoder = nullptr;
        }
        m_renderPassDescriptor = nullptr;
        return false;
    }

    if(!m_encoder || descriptor != m_renderPassDescriptor) {
        if(m_encoder) {
            m_encoder->endEncoding();
        }
        m_encoder = m_commandBuffer->renderCommandEncoder(descriptor);
        m_renderPassDescriptor = descriptor;
        if(m_target) {
            m_encoder->setLabel(NS::String::string(m_target->name().data(), NS::UTF8StringEncoding));
        }
        return true;
    }

    return false;
}

void CommandBufferMt::dispatchCompute(ComputeInstance &shader, int32_t groupsX, int32_t groupsY, int32_t groupsZ) {
    PROFILE_FUNCTION();

    ComputeInstanceMt &instance = static_cast<ComputeInstanceMt &>(shader);

    MTL::ComputeCommandEncoder *encoder = m_commandBuffer->computeCommandEncoder();
    if(instance.bind(this, encoder)) {
        MTL::Size threadgroupSize(instance.maxTotalThreadsPerThreadgroup(), 1, 1);

        encoder->dispatchThreads(MTL::Size(groupsX, groupsY, groupsZ), threadgroupSize);

        encoder->endEncoding();
    }
}

void CommandBufferMt::drawMesh(Mesh *mesh, uint32_t sub, uint32_t layer, MaterialInstance &instance) {
    PROFILE_FUNCTION();

    refreshRenderEncoder();
    if(mesh && m_encoder) {
        MaterialInstanceMt &instanceMt = static_cast<MaterialInstanceMt &>(instance);
        if(instanceMt.bind(*this, layer, static_cast<RenderTargetMt *>(m_target)->globalBuffer(m_currentFrame), m_currentFrame)) {
            MeshMt *meshMt = static_cast<MeshMt *>(mesh);
            meshMt->bind(m_encoder, 2);

            MTL::PrimitiveType primitiveType = MTL::PrimitiveTypeTriangle;
            switch(meshMt->topology()) {
                case Mesh::TriangleStrip: primitiveType = MTL::PrimitiveTypeTriangleStrip; break;
                case Mesh::Lines: primitiveType = MTL::PrimitiveTypeLine; break;
                case Mesh::LineStrip: primitiveType =  MTL::PrimitiveTypeLineStrip; break;
                default: break;
            }

            //m_encoder->setTriangleFillMode(wire ? MTL::TriangleFillModeLines : MTL::TriangleFillModeFill);

            if(meshMt->indices().empty()) {
                m_encoder->drawPrimitives(primitiveType, 0, meshMt->vertices().size(), instance.instanceCount(), 0);

                PROFILER_STAT(POLYGONS, index - 2 * count);
            } else {
                const uint32_t indexStart = static_cast<uint32_t>(meshMt->indexStart(sub));
                const uint32_t byteOffset = indexStart * static_cast<uint32_t>(sizeof(uint32_t));
                m_encoder->drawIndexedPrimitives(primitiveType, meshMt->indexCount(sub), MTL::IndexTypeUInt32, meshMt->indexBuffer(),
                                                 byteOffset, instance.instanceCount(), 0, 0);

                PROFILER_STAT(POLYGONS, (index / 3) * count);
            }

            PROFILER_STAT(DRAWCALLS, 1);
        }
    }
}

void CommandBufferMt::setRenderTarget(RenderTarget *target, uint32_t level) {
    PROFILE_FUNCTION();

    if(m_encoder) {
        m_encoder->endEncoding();
        m_encoder = nullptr;
    }
    m_renderPassDescriptor = nullptr;

    CommandBuffer::setRenderTarget(target, level);

    RenderTargetMt *targetMt = static_cast<RenderTargetMt *>(m_target);
    if(targetMt) {
        targetMt->setLevel(level);

        if(!(targetMt->flags() & RenderTarget::Atlas)) {
            targetMt->updateGlobalMemory(m_currentFrame, m_global);
        }

        if(refreshRenderEncoder()) {
            const int32_t targetWidth = targetMt->width();
            const int32_t targetHeight = targetMt->height();
            if(targetWidth > 0 && targetHeight > 0) {
                m_viewport.originX = 0.0f;
                m_viewport.originY = 0.0f;
                m_viewport.width = static_cast<float>(targetWidth);
                m_viewport.height = static_cast<float>(targetHeight);
                m_viewport.znear = 0.0f;
                m_viewport.zfar = 1.0f;
                m_encoder->setViewport(m_viewport);
                m_encoder->setScissorRect({static_cast<NS::UInteger>(0),
                                           static_cast<NS::UInteger>(0),
                                           static_cast<NS::UInteger>(targetWidth),
                                           static_cast<NS::UInteger>(targetHeight)});
            }
        }
    }
}

void CommandBufferMt::setViewport(int32_t x, int32_t y, int32_t width, int32_t height) {
    CommandBuffer::setViewport(x, y, width, height);

    if(m_target && m_target->flags() & RenderTarget::Atlas && m_target->tileIndex() >= 0) {
        static_cast<RenderTargetMt *>(m_target)->updateGlobalMemory(m_currentFrame, m_global);
    }

    refreshRenderEncoder();
    if(m_encoder) {
        if(RenderTargetMt *target = static_cast<RenderTargetMt *>(m_target)) {
            const int32_t targetWidth = target->width();
            const int32_t targetHeight = target->height();
            if(targetWidth > 0 && targetHeight > 0) {
                x = std::max<int32_t>(0, std::min<int32_t>(x, targetWidth));
                y = std::max<int32_t>(0, std::min<int32_t>(y, targetHeight));
                width = std::max<int32_t>(0, std::min<int32_t>(width, targetWidth - x));
                height = std::max<int32_t>(0, std::min<int32_t>(height, targetHeight - y));
            }
        }
        if(width <= 0 || height <= 0) {
            return;
        }
        m_viewport.originX = (float)x;
        m_viewport.originY = (float)y;
        m_viewport.width = (float)width;
        m_viewport.height = (float)height;
        m_viewport.znear = (float)0.0f;
        m_viewport.zfar = (float)1.0f;

        m_encoder->setViewport(m_viewport);
        applyScissorState();
    }
}

void CommandBufferMt::enableScissor(int32_t x, int32_t y, int32_t width, int32_t height) {
    CommandBuffer::enableScissor(x, y, width, height);
    refreshRenderEncoder();
    if(m_encoder) {
        ScissorRect rect = m_scissorStack.top();
        if(RenderTargetMt *target = static_cast<RenderTargetMt *>(m_target)) {
            const int32_t targetWidth = target->width();
            const int32_t targetHeight = target->height();
            if(targetWidth > 0 && targetHeight > 0) {
                rect.x = std::max<int32_t>(0, std::min<int32_t>(rect.x, targetWidth));
                rect.y = std::max<int32_t>(0, std::min<int32_t>(rect.y, targetHeight));
                rect.width = std::min<int32_t>(std::max<int32_t>(0, rect.width),
                                               targetWidth - rect.x);
                rect.height = std::min<int32_t>(std::max<int32_t>(0, rect.height),
                                                targetHeight - rect.y);
            }
        }
        m_encoder->setScissorRect({(uint32_t)rect.x, (uint32_t)rect.y, (uint32_t)rect.width, (uint32_t)rect.height});
    }
}

void CommandBufferMt::disableScissor() {
    CommandBuffer::disableScissor();
    applyScissorState();
}

void CommandBufferMt::applyScissorState() {
    refreshRenderEncoder();
    if(m_encoder) {
        if(m_scissorStack.empty()) {
            m_encoder->setScissorRect({(uint32_t)m_viewport.originX, (uint32_t)m_viewport.originY,
                                       (uint32_t)m_viewport.width, (uint32_t)m_viewport.height});
        } else {
            ScissorRect rect = m_scissorStack.top(); // Get previous
            if(RenderTargetMt *target = static_cast<RenderTargetMt *>(m_target)) {
                const int32_t targetWidth = target->width();
                const int32_t targetHeight = target->height();
                if(targetWidth > 0 && targetHeight > 0) {
                    rect.x = std::max<int32_t>(0, std::min<int32_t>(rect.x, targetWidth));
                    rect.y = std::max<int32_t>(0, std::min<int32_t>(rect.y, targetHeight));
                    rect.width = std::min<int32_t>(std::max<int32_t>(0, rect.width),
                                                   targetWidth - rect.x);
                    rect.height = std::min<int32_t>(std::max<int32_t>(0, rect.height),
                                                    targetHeight - rect.y);
                }
            }
            m_encoder->setScissorRect({(uint32_t)rect.x, (uint32_t)rect.y, (uint32_t)rect.width, (uint32_t)rect.height});
        }
    }
}

void CommandBufferMt::flipResult() {
    m_global.params.w = 1.0f;
}
