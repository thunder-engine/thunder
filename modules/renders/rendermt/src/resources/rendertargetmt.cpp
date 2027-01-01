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
#include "resources/rendertargetmt.h"

#include "resources/texturemt.h"

#include "commandbuffermt.h"
#include <algorithm>

RenderTargetMt::RenderTargetMt() :
        m_descriptor(nullptr),
        m_native(false),
        m_cachedWidth(0),
        m_cachedHeight(0),
        m_currentLevel(0) {

}

RenderTargetMt::~RenderTargetMt() {
    if(m_descriptor && !m_native) {
        m_descriptor->release();
        m_descriptor = nullptr;
    }
}

uint32_t RenderTargetMt::setColorAttachment(uint32_t index, Texture *texture) {
    const uint32_t result = RenderTarget::setColorAttachment(index, texture);
    m_native = false;
    switchState(ToBeUpdated);
    return result;
}

void RenderTargetMt::setDepthAttachment(Texture *texture) {
    RenderTarget::setDepthAttachment(texture);
    m_native = false;
    switchState(ToBeUpdated);
}

void RenderTargetMt::resize(int32_t width, int32_t height) {
    RenderTarget::resize(width, height);
    m_native = false;
    m_cachedWidth = width;
    m_cachedHeight = height;
    if(m_descriptor && !m_native) {
        m_descriptor->release();
        m_descriptor = nullptr;
    }
    switchState(ToBeUpdated);
}

MTL::RenderPassDescriptor *RenderTargetMt::nativeHandle() {
    if(!m_native) {
        const int32_t attachmentWidth = width();
        const int32_t attachmentHeight = height();
        if(m_descriptor && (m_cachedWidth != attachmentWidth ||
                            m_cachedHeight != attachmentHeight)) {
            m_descriptor->release();
            m_descriptor = nullptr;
            m_cachedWidth = 0;
            m_cachedHeight = 0;
            switchState(ToBeUpdated);
        }
    }

    switch(state()) {
        case ToBeUpdated: {
            if(m_descriptor != nullptr) {
                m_descriptor->release();
                m_descriptor = nullptr;
            }

            TextureMt *depth = static_cast<TextureMt *>(depthAttachment());
            if(colorAttachmentCount() > 0 || depth) {
                m_descriptor = MTL::RenderPassDescriptor::alloc()->init();
            }

            if(m_descriptor) {
                m_cachedWidth = width();
                m_cachedHeight = height();
                for(uint32_t i = 0; i < colorAttachmentCount(); i++) {
                    TextureMt *color = static_cast<TextureMt *>(colorAttachment(i));
                    if(color) {
                        MTL::Texture *handle = color->nativeHandle();
                        if(!handle) {
                            continue;
                        }

                        MTL::RenderPassColorAttachmentDescriptor *desc = MTL::RenderPassColorAttachmentDescriptor::alloc()->init();
                        desc->setLevel(m_currentLevel);
                        desc->setTexture(handle);
                        desc->setClearColor(MTL::ClearColor(0.0, 0.0, 0.0, 0.0));
                        desc->setLoadAction((flags() & ClearColor) ? MTL::LoadActionClear : MTL::LoadActionLoad);
                        desc->setStoreAction(MTL::StoreActionStore);

                        m_descriptor->colorAttachments()->setObject(desc, i);
                    }
                }

                TextureMt *depth = static_cast<TextureMt *>(depthAttachment());
                if(depth) {
                    MTL::Texture *handle = depth->nativeHandle();
                    if(handle) {
                        MTL::RenderPassDepthAttachmentDescriptor *desc =
                                MTL::RenderPassDepthAttachmentDescriptor::alloc()->init();
                        desc->setLevel(m_currentLevel);
                        desc->setTexture(handle);
                        desc->setLoadAction((flags() & ClearDepth)
                                            ? MTL::LoadActionClear : MTL::LoadActionLoad);
                        desc->setStoreAction(MTL::StoreActionStore);

                        m_descriptor->setDepthAttachment(desc);
                        m_descriptor->setDefaultRasterSampleCount(1);
                        m_descriptor->setRenderTargetWidth(depth->width());
                        m_descriptor->setRenderTargetHeight(depth->height());
                    }
                }
                setState(Ready);
            }
        } break;
        case Unloading: {
            if(m_descriptor != nullptr && !m_native) {
                m_descriptor->release();
                m_descriptor = nullptr;
            }
            if(m_native) {
                m_descriptor = nullptr;
            }

            setState(ToBeDeleted);
            return nullptr;
        }
        default: break;
    }

    return m_descriptor;
}

void RenderTargetMt::setNativeHandle(MTL::RenderPassDescriptor *descriptor) {
    if(m_descriptor != descriptor) {
        if(m_descriptor && !m_native) {
            m_descriptor->release();
        }
        m_descriptor = descriptor;
        m_native = true;
        m_cachedWidth = width();
        m_cachedHeight = height();

        setState(Ready);
    }
}

void RenderTargetMt::setLevel(uint32_t level) {
    m_currentLevel = level;
    if(m_descriptor) {
        if(colorAttachmentCount() > 0) {
            MTL::RenderPassColorAttachmentDescriptor *color =
                    m_descriptor->colorAttachments()->object(0);
            if(color) {
                color->setLevel(m_currentLevel);
            }
        }
        if(RenderTargetMt::depthAttachment()) {
            MTL::RenderPassDepthAttachmentDescriptor *depth =
                    m_descriptor->depthAttachment();
            if(depth) {
                depth->setLevel(m_currentLevel);
            }
        }
    }
}

bool RenderTargetMt::isNative() const {
    return m_native;
}

int32_t RenderTargetMt::width() const {
    if(TextureMt *color = static_cast<TextureMt *>(colorAttachment(0))) {
        return color->width();
    }
    if(TextureMt *depth = static_cast<TextureMt *>(depthAttachment())) {
        return depth->width();
    }
    return 0;
}

int32_t RenderTargetMt::height() const {
    if(TextureMt *color = static_cast<TextureMt *>(colorAttachment(0))) {
        return color->height();
    }
    if(TextureMt *depth = static_cast<TextureMt *>(depthAttachment())) {
        return depth->height();
    }
    return 0;
}

MTL::Buffer *RenderTargetMt::globalBuffer(size_t currentFrame) {
    size_t index = currentFrame;
    if(flags() & Atlas) {
        index += tileIndex() * WrapperMt::framesInFlight();
    }
    return m_global[index];
}

void RenderTargetMt::updateGlobalMemory(size_t currentFrame, const Global &global) {
    size_t swapChainCount = WrapperMt::framesInFlight();
    size_t index = currentFrame;
    if(flags() & Atlas) {
        index += tileIndex() * swapChainCount;
        swapChainCount *= 32;
    }

    if(m_global.empty()) {
        m_global.resize(swapChainCount);
        for(size_t i = 0; i < swapChainCount; i++) {
            m_global[i] = WrapperMt::device()->newBuffer(sizeof(Global), MTL::ResourceStorageModeShared);
        }
    }
    uint8_t *ptr = reinterpret_cast<uint8_t *>(m_global[index]->contents());
    if(ptr) {
        memcpy(ptr, &global, sizeof(Global));
    }
}
