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
#define GLFW_EXPOSE_NATIVE_COCOA
#include <GLFW/glfw3native.h>
#include <AppKit/AppKit.h>
#include <Metal/Metal.h>
#include <MetalKit/MetalKit.h>

#include <systems/rendersystem.h>

void Window::setupMetalView() {
    @autoreleasepool {
        NSView *nsView = (__bridge NSView *)glfwGetCocoaView(m_handle);
        if(nsView) {
            id<MTLDevice> device = MTLCreateSystemDefaultDevice();
            if(device) {
                NSArray<NSView *> *subviews = [nsView.subviews copy];
                for(NSView *subview in subviews) {
                    if([subview isKindOfClass:[MTKView class]]) {
                        [subview removeFromSuperview];
                    }
                }
#if !__has_feature(objc_arc)
                [subviews release];
#endif

                MTKView *metalView = [[MTKView alloc] initWithFrame:nsView.bounds
                                                              device:device];
                metalView.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
                metalView.paused = YES;
                metalView.enableSetNeedsDisplay = NO;
                metalView.presentsWithTransaction = NO;
                metalView.framebufferOnly = NO;
                metalView.colorPixelFormat = MTLPixelFormatBGRA8Unorm;
                metalView.delegate = nil;

                [nsView addSubview:metalView];
#if !__has_feature(objc_arc)
                [metalView release];
#endif

                RenderSystem::setWindowHandle((__bridge void *)metalView);
            }
        }
    }
}
