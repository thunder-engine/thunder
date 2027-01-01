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
#include <AppKit/AppKit.h>
#include <Metal/Metal.h>
#include <MetalKit/MetalKit.h>

void Window::setupMetalView() {
    @autoreleasepool {
        NSView *nsView = (NSView *)glfwGetCocoaView(m_handle);
        if(nsView) {
            // Get the Metal device
            id<MTLDevice> device = MTLCreateSystemDefaultDevice();
            if(device) {
                // Create an MTKView with the same frame as the NSView
                NSRect frame = [nsView frame];
                MTKView *metalView = [[MTKView alloc] initWithFrame:frame device:device];
                if(metalView) {
                    // Disable automatic rendering - we'll control the render loop manually
                    metalView.enableSetNeedsDisplay = YES;
                    metalView.paused = YES;
                    
                    // Set the Metal view as the window handle for RenderSystem
                    RenderSystem::setWindowHandle((__bridge void *)metalView);
                }
            }
        }
    }
}
