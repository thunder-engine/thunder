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

#include "../includes/window.h"

#include <GLFW/glfw3.h>
#include <systems/rendersystem.h>

#define GLFW_EXPOSE_NATIVE_COCOA
#include <GLFW/glfw3native.h>

#define NS_PRIVATE_IMPLEMENTATION
#define MTL_PRIVATE_IMPLEMENTATION
#define MTK_PRIVATE_IMPLEMENTATION
#include <Metal/Metal.hpp>
#include <MetalKit/MetalKit.hpp>

void Window::setupMetalView() {
    NS::AutoreleasePool *pool = NS::AutoreleasePool::alloc()->init();
    
    NS::View *nsView = static_cast<NS::View *>(glfwGetCocoaView(m_handle));
    if(nsView) {
        // Get the Metal device using C++ API
        MTL::Device *device = MTL::CreateSystemDefaultDevice();
        if(device) {
            // Create an MTK::View with the same frame as the NSView
            NS::Rect frame = nsView->frame();
            MTK::View *metalView = MTK::View::alloc()->init(frame, device);
            if(metalView) {
                // Set the Metal view as the window handle for RenderSystem
                RenderSystem::setWindowHandle(metalView);
            }
        }
    }
    
    pool->release();
}
