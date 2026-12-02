/*
    This file is part of Thunder Next.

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

#import <AppKit/AppKit.h>

#include <os/nativedragdrop.h>

namespace {
    NSString * const kInternalDragType = @"com.thunder-engine.internal-drag";
    id gMouseEventMonitor = nil;
    NativeDragDrop *gPendingDragOwner = nullptr;

    NSDragOperation appKitOperation(NativeDragOperation operation) {
        return operation == NativeDragCopyOperation ? NSDragOperationCopy : NSDragOperationMove;
    }

}

@interface ThunderNativeDragView : NSView <NSDraggingSource, NSDraggingDestination> {
@public
    NativeDragDrop *owner;
}
@end

@implementation ThunderNativeDragView

- (NSView *)hitTest:(NSPoint)point {
    static_cast<void>(point);
    return owner && owner->active() ? self : nil;
}

- (NSDragOperation)draggingEntered:(id<NSDraggingInfo>)sender {
    NSPoint point = [self convertPoint:[sender draggingLocation] fromView:nil];
    bool accepted = owner && owner->dispatch(static_cast<int32_t>(point.x),
                                             static_cast<int32_t>(point.y), NativeDragMove);
    return accepted ? appKitOperation(owner->operation()) : NSDragOperationNone;
}

- (NSDragOperation)draggingUpdated:(id<NSDraggingInfo>)sender {
    NSPoint point = [self convertPoint:[sender draggingLocation] fromView:nil];
    bool accepted = owner && owner->dispatch(static_cast<int32_t>(point.x),
                                             static_cast<int32_t>(point.y), NativeDragMove);
    return accepted ? appKitOperation(owner->operation()) : NSDragOperationNone;
}

- (void)draggingExited:(id<NSDraggingInfo>)sender {
    static_cast<void>(sender);
    if(owner) {
        owner->dispatch(-1, -1, NativeDragLeave);
    }
}

- (BOOL)prepareForDragOperation:(id<NSDraggingInfo>)sender {
    static_cast<void>(sender);
    return owner && owner->active();
}

- (BOOL)performDragOperation:(id<NSDraggingInfo>)sender {
    NSPoint point = [self convertPoint:[sender draggingLocation] fromView:nil];
    bool accepted = owner && owner->dispatch(static_cast<int32_t>(point.x),
                                             static_cast<int32_t>(point.y), NativeDragDropEvent);
    return accepted ? YES : NO;
}

- (NSDragOperation)draggingSession:(NSDraggingSession *)session
    sourceOperationMaskForDraggingContext:(NSDraggingContext)context {
    static_cast<void>(session);
    static_cast<void>(context);
    return owner && owner->active() ? appKitOperation(owner->operation()) : NSDragOperationNone;
}

- (void)draggingSession:(NSDraggingSession *)session endedAtPoint:(NSPoint)screenPoint
              operation:(NSDragOperation)operation {
    static_cast<void>(session);
    static_cast<void>(screenPoint);
    if(owner) {
        static_cast<void>(operation);
        owner->finish();
    }
}

@end

NativeDragDrop::NativeDragDrop() :
        m_window(0),
        m_display(nullptr),
        m_width(0),
        m_height(0),
        m_dropTarget(nullptr),
        m_callback(nullptr),
        m_context(nullptr),
        m_operation(NativeDragMoveOperation),
        m_active(false),
        m_sessionStarted(false),
        m_sessionFailed(false),
        m_oleInitialized(false),
        m_dropAccepted(false) {
}

NativeDragDrop::~NativeDragDrop() {
    setNativeWindow(0);
}

bool NativeDragDrop::setNativeWindow(std::uintptr_t window, void *) {
    if(window == 0) {
        if(gPendingDragOwner == this) {
            gPendingDragOwner = nullptr;
            finish();
        }
        if(m_dropTarget) {
            ThunderNativeDragView *view = static_cast<ThunderNativeDragView *>(m_dropTarget);
            view->owner = nullptr;
            [view removeFromSuperview];
            [view release];
            m_dropTarget = nullptr;
        }
        if(gMouseEventMonitor) {
            [NSEvent removeMonitor:gMouseEventMonitor];
            [gMouseEventMonitor release];
            gMouseEventMonitor = nil;
        }
        m_window = 0;
        return true;
    }
    if(m_window != 0) {
        return m_window == window;
    }

    NSWindow *nativeWindow = reinterpret_cast<NSWindow *>(window);
    NSView *contentView = [nativeWindow contentView];
    if(!nativeWindow || !contentView) {
        return false;
    }

    ThunderNativeDragView *view = [[ThunderNativeDragView alloc] initWithFrame:[contentView bounds]];
    if(!view) {
        return false;
    }
    view->owner = this;
    [view setAutoresizingMask:NSViewWidthSizable | NSViewHeightSizable];
    [view registerForDraggedTypes:@[kInternalDragType]];
    [contentView addSubview:view positioned:NSWindowAbove relativeTo:nil];

    id eventMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:
                       NSEventMaskLeftMouseDragged | NSEventMaskLeftMouseUp | NSEventMaskRightMouseDown
                                                            handler:^NSEvent *(NSEvent *event) {
        if(gPendingDragOwner && gPendingDragOwner->active()) {
            if([event type] == NSEventTypeRightMouseDown) {
                gPendingDragOwner->finish();
            } else if([event type] == NSEventTypeLeftMouseUp) {
                if(!gPendingDragOwner->sessionStarted()) {
                    gPendingDragOwner->finish();
                }
            } else {
                gPendingDragOwner->beginNativeSession(event);
            }
        }
        return event;
    }];
    if(!eventMonitor) {
        [view removeFromSuperview];
        [view release];
        return false;
    }
    gMouseEventMonitor = [eventMonitor retain];
    m_window = window;
    m_dropTarget = view;
    return true;
}

void NativeDragDrop::beginNativeSession(void *nativeEvent) {
    if(!m_active || m_sessionStarted || m_sessionFailed || !nativeEvent) {
        return;
    }

    NSEvent *event = static_cast<NSEvent *>(nativeEvent);
    NSWindow *nativeWindow = reinterpret_cast<NSWindow *>(m_window);
    ThunderNativeDragView *view = static_cast<ThunderNativeDragView *>(m_dropTarget);
    if(!nativeWindow || !view || [event windowNumber] != [nativeWindow windowNumber]) {
        return;
    }

    NSPasteboardItem *pasteboardItem = [[NSPasteboardItem alloc] init];
    [pasteboardItem setString:@"internal" forType:kInternalDragType];
    NSDraggingItem *draggingItem = [[NSDraggingItem alloc] initWithPasteboardWriter:pasteboardItem];
    NSPoint location = [event locationInWindow];
    NSImage *image = [[NSImage alloc] initWithSize:NSMakeSize(1.0, 1.0)];
    [image lockFocus];
    [[NSColor clearColor] set];
    NSRectFillUsingOperation(NSMakeRect(0.0, 0.0, 1.0, 1.0), NSCompositingOperationCopy);
    [image unlockFocus];
    [draggingItem setDraggingFrame:NSMakeRect(location.x, location.y, 1.0, 1.0) contents:image];
    NSDraggingSession *session = [view beginDraggingSessionWithItems:@[draggingItem]
                                                               event:event source:view];
    [image release];
    [draggingItem release];
    [pasteboardItem release];
    if(!session) {
        m_sessionFailed = true;
        finish();
        return;
    }
    m_sessionStarted = true;
}

NativeDragResult NativeDragDrop::start(int32_t width, int32_t height,
                                       NativeDragCallback callback, void *context,
                                       NativeDragOperation operation) {
    NSWindow *nativeWindow = reinterpret_cast<NSWindow *>(m_window);
    ThunderNativeDragView *view = static_cast<ThunderNativeDragView *>(m_dropTarget);
    if(!nativeWindow || !view || !callback || m_active || width <= 0 || height <= 0) {
        return NativeDragNotStarted;
    }

    m_width = width;
    m_height = height;
    m_callback = callback;
    m_context = context;
    m_operation = operation;
    m_active = true;
    m_sessionStarted = false;
    m_sessionFailed = false;
    m_dropAccepted = false;
    gPendingDragOwner = this;

    while(m_active && !m_sessionStarted && !m_sessionFailed) {
        @autoreleasepool {
            NSDate *deadline = [NSDate dateWithTimeIntervalSinceNow:0.01];
            [[NSRunLoop currentRunLoop] runMode:NSEventTrackingRunLoopMode beforeDate:deadline];
        }
    }
    while(m_active) {
        @autoreleasepool {
            NSDate *deadline = [NSDate dateWithTimeIntervalSinceNow:0.01];
            [[NSRunLoop currentRunLoop] runMode:NSEventTrackingRunLoopMode beforeDate:deadline];
        }
    }

    if(gPendingDragOwner == this) {
        gPendingDragOwner = nullptr;
    }
    const NativeDragResult result = m_sessionFailed ? NativeDragNotStarted :
                                    (m_dropAccepted ? NativeDragDropped : NativeDragCancelled);
    m_active = false;
    m_callback = nullptr;
    m_context = nullptr;
    m_dropAccepted = false;
    return result;
}
