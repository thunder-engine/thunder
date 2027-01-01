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
#include <objc/runtime.h>

#include <systems/rendersystem.h>

@interface ThunderMTKViewDelegate : NSObject <MTKViewDelegate>
@property(nonatomic, assign) BOOL drawing;
@property(nonatomic, assign) void *windowPointer;
@end

@implementation ThunderMTKViewDelegate

@synthesize drawing = _drawing;
@synthesize windowPointer = _windowPointer;

- (void)mtkView:(MTKView *)view drawableSizeWillChange:(CGSize)size {
    (void)view;
    (void)size;
}

- (void)drawInMTKView:(MTKView *)view {
    (void)view;
    if(self.drawing) {
        return;
    }
    self.drawing = YES;
    if(self.windowPointer) {
        static_cast<Window *>(self.windowPointer)->renderMetalFrame();
    }
    self.drawing = NO;
}

@end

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
                metalView.paused = NO;
                metalView.enableSetNeedsDisplay = NO;
                metalView.presentsWithTransaction = NO;
                metalView.framebufferOnly = NO;
                metalView.colorPixelFormat = MTLPixelFormatBGRA8Unorm;
                metalView.preferredFramesPerSecond = 60;
                ThunderMTKViewDelegate *delegate =
                        [[ThunderMTKViewDelegate alloc] init];
                delegate.windowPointer = this;
                metalView.delegate = delegate;
                static char delegateKey;
                objc_setAssociatedObject(metalView, &delegateKey, delegate,
                                         OBJC_ASSOCIATION_RETAIN_NONATOMIC);

                [nsView addSubview:metalView];
#if !__has_feature(objc_arc)
                [metalView release];
#endif

                RenderSystem::setWindowHandle((__bridge void *)metalView);
            }
        }
    }
}
