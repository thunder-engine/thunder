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
#include "toolwindowmanager.h"

#include "toolwindowmanagerarea.h"

#include <actor.h>
#include <components/frame.h>
#include <layout.h>
#include <engine.h>
#include <input.h>
#include <log.h>
#include <timer.h>

#include <editor.h>
#include <editor/editorsettings.h>

#include <algorithm>
#include <set>

namespace {
    const TString kToolWindowState("ToolWindowState");
    const TString kRoot("root");
    const TString kType("type");
    const TString kArea("area");
    const TString kSplitter("splitter");
    const TString kItems("items");
    const TString kSizes("sizes");
    const TString kOrientation("orientation");
    const TString kObjectNames("objectNames");
    const TString kCustomData("customData");
    const float kMinimumToolWindowAreaSize = 300.0f;
    const float kDropSplitShare = 1.0f / 3.0f;
    const float kDropSensetiveZone = 32.0f;
}

ToolWindowManager::ToolWindowManager() :
        m_primaryToolWindow(nullptr),
        m_lastUsedArea(nullptr),
        m_dropArea(nullptr),
        m_draggedToolWindow(nullptr),
        m_dropPreview(nullptr),
        m_previewArea(nullptr),
        m_dropAtManagerEdge(false),
        m_previewAtManagerEdge(false),
        m_dragStartPosition(0.0f),
        m_previewOriginalBounds(0.0f),
        m_previewOriginalPadding(0.0f),
        m_previewOriginalManagerPadding(0.0f),
        m_dragManagerBounds(0.0f),
        m_dropReference(ReferenceAddTo),
        m_previewReference(ReferenceAddTo),
        m_previewAnimationStartTime(0.0f),
        m_rootLayout(nullptr),
        m_areaCounter(0),
        m_splitterCounter(0),
        m_tabsClosable(true),
        m_dragging(false) {
}

ToolWindowManager::~ToolWindowManager() {
    if(m_dragging) {
        Input::mouseSetDragCursorEnabled(false);
    }
    clearDropPreview();
}

void ToolWindowManager::composeComponent() {
    Widget::composeComponent();

    Frame *preview = Widget::createWidget<Frame>("dropPreview", this);
    if(preview) {
        preview->setAnchors(Vector2(0.0f), Vector2(0.0f));
        preview->setPivot(Vector2(0.0f, 1.0f));
        preview->setBorder(Vector4(2.0f));
        preview->setBorderColor(Vector4(0.2f, 0.65f, 1.0f, 0.9f));
        preview->setBackgroundColor(Vector4(0.2f, 0.65f, 1.0f, 0.25f));
        preview->setVisible(false);
        setSubWidget(preview);
        m_dropPreview = preview;
    } else {
        aWarning() << "Unable to create tool window drop preview";
    }

    m_rootLayout = this->layout();
    if(!m_rootLayout) {
        m_rootLayout = new Layout;
        m_rootLayout->setOrientation(Widget::Vertical);
        this->setLayout(m_rootLayout);
    }
    if(m_dropPreview) {
        m_rootLayout->removeWidget(m_dropPreview);
    }
}

void ToolWindowManager::draw() {
    Widget::draw();
    if(m_dropPreview && m_dropPreview->isVisible()) {
        m_dropPreview->draw();
    }
}

void ToolWindowManager::update(const Vector2 &position) {
    if(Input::isMouseButtonUp(Input::MOUSE_LEFT)) {
        if(m_dragging) {
            finishToolWindowDrag(position);
            Input::mouseSetDragCursorEnabled(false);
        }
        m_draggedToolWindow = nullptr;
        m_dropArea = nullptr;
        m_dropAtManagerEdge = false;
        m_dragAreaBounds.clear();
        m_dragging = false;
        clearDropPreview();
        Input::mouseSetCursor(Input::CURSOR_ARROW);
    } else if(Input::isMouseButtonDown(Input::MOUSE_LEFT)) {
        m_draggedToolWindow = nullptr;
        m_dragging = false;
        m_dropArea = nullptr;
        m_dropAtManagerEdge = false;
        m_dragAreaBounds.clear();
        clearDropPreview();

        for(ToolWindowManagerArea *area : m_areas) {
            if(Widget *toolWindow = area->toolWindowAt(position)) {
                m_draggedToolWindow = toolWindow;
                m_dragStartPosition = position;
                break;
            }
        }
    } else if(m_draggedToolWindow && Input::isMouseButton(Input::MOUSE_LEFT)) {
        const float dx = position.x - m_dragStartPosition.x;
        const float dy = position.y - m_dragStartPosition.y;
        if(!m_dragging && (dx * dx + dy * dy) >= 36.0f) {
            m_dragging = true;
            Input::mouseSetDragCursorEnabled(true, NativeDragMoveOperation);
            m_dragAreaBounds.clear();
            m_dragManagerBounds = clipRegion();
            m_dragAreaBounds.reserve(m_areas.size());
            for(ToolWindowManagerArea *area : m_areas) {
                m_dragAreaBounds.push_back(area->clipRegion());
            }
            const NativeDragResult result = Input::startNativeDragDrop(
                        nativeDragCallback, this, NativeDragMoveOperation);
            if(result != NativeDragNotStarted && result != NativeDragPending) {
                Input::mouseSetDragCursorEnabled(false);
                if(m_dragging) {
                    m_draggedToolWindow = nullptr;
                    m_dragging = false;
                    m_dropArea = nullptr;
                    m_dropAtManagerEdge = false;
                    m_dragAreaBounds.clear();
                    clearDropPreview();
                }
            }
        }
        if(m_dragging) {
            updateDropTarget(position);
        }
    }

    Widget::update(position);
}

bool ToolWindowManager::nativeDragCallback(void *context, int32_t x, int32_t y, NativeDragEvent event) {
    ToolWindowManager *manager = static_cast<ToolWindowManager *>(context);
    if(!manager) {
        return false;
    }

    if(event == NativeDragCancel) {
        Widget::clearMouseButtonPressed(Input::MOUSE_LEFT);
        manager->m_draggedToolWindow = nullptr;
        manager->m_dragging = false;
        manager->m_dropArea = nullptr;
        manager->m_dropAtManagerEdge = false;
        manager->m_dragAreaBounds.clear();
        manager->clearDropPreview();
        return false;
    }

    if(event == NativeDragLeave) {
        manager->m_dropArea = nullptr;
        manager->m_dropAtManagerEdge = false;
        manager->clearDropPreview();
        return false;
    }

    const Vector2 position(static_cast<float>(x), static_cast<float>(y));
    manager->updateDropTarget(position);
    if(event != NativeDragDropEvent) {
        return manager->m_dropArea != nullptr || manager->m_dropAtManagerEdge;
    }

    const bool accepted = manager->m_dropArea != nullptr || manager->m_dropAtManagerEdge;
    manager->finishToolWindowDrag(position);
    Widget::clearMouseButtonPressed(Input::MOUSE_LEFT);
    manager->m_draggedToolWindow = nullptr;
    manager->m_dragging = false;
    manager->m_dropArea = nullptr;
    manager->m_dropAtManagerEdge = false;
    manager->m_dragAreaBounds.clear();
    return accepted;
}

void ToolWindowManager::updateDropTarget(const Vector2 &position) {
    m_dropArea = nullptr;
    m_dropAtManagerEdge = false;
    const float managerEdgeDistance = kDropSensetiveZone * worldScale();
    if(m_dragManagerBounds.z > 0.0f && m_dragManagerBounds.w > 0.0f &&
       position.x >= m_dragManagerBounds.x &&
       position.x < m_dragManagerBounds.x + m_dragManagerBounds.z &&
       position.y >= m_dragManagerBounds.y &&
       position.y < m_dragManagerBounds.y + m_dragManagerBounds.w) {
        const float leftDistance = position.x - m_dragManagerBounds.x;
        const float rightDistance = m_dragManagerBounds.x + m_dragManagerBounds.z - position.x;
        const float bottomDistance = position.y - m_dragManagerBounds.y;
        const float topDistance = m_dragManagerBounds.y + m_dragManagerBounds.w - position.y;
        const float nearestDistance = MIN(MIN(leftDistance, rightDistance),
                                          MIN(bottomDistance, topDistance));
        if(nearestDistance <= managerEdgeDistance) {
            if(nearestDistance == leftDistance) {
                m_dropReference = ReferenceLeftOf;
                Input::mouseSetCursor(Input::CURSOR_HORSIZE);
            } else if(nearestDistance == rightDistance) {
                m_dropReference = ReferenceRightOf;
                Input::mouseSetCursor(Input::CURSOR_HORSIZE);
            } else if(nearestDistance == bottomDistance) {
                m_dropReference = ReferenceBottomOf;
                Input::mouseSetCursor(Input::CURSOR_VERSIZE);
            } else {
                m_dropReference = ReferenceTopOf;
                Input::mouseSetCursor(Input::CURSOR_VERSIZE);
            }
            m_dropAtManagerEdge = true;
            if(m_dropPreview) {
                if(!m_previewAtManagerEdge || m_previewReference != m_dropReference ||
                   m_previewArea) {
                    clearDropPreview();
                }
                if(!m_previewAtManagerEdge || m_previewReference != m_dropReference) {
                    m_previewAtManagerEdge = true;
                    m_previewOriginalBounds = m_dragManagerBounds;
                    m_previewOriginalManagerPadding = padding();
                    m_previewReference = m_dropReference;
                    m_previewAnimationStartTime = Timer::time();
                }

                const float duration = 0.18f;
                const float time = MIN(1.0f, MAX(0.0f,
                    (Timer::time() - m_previewAnimationStartTime) / duration));
                const float progress = time * time * (3.0f - 2.0f * time);
                Vector4 previewBounds(m_previewOriginalBounds);
                Vector4 previewPadding(m_previewOriginalManagerPadding);
                const float scale = worldScale();
                if(scale > 0.0f) {
                    const float horizontalExtent = kMinimumToolWindowAreaSize * scale * progress;
                    const float verticalExtent = kMinimumToolWindowAreaSize * scale * progress;
                    if(m_dropReference == ReferenceLeftOf) {
                        previewBounds.z = horizontalExtent;
                        previewPadding.w += horizontalExtent / scale;
                    } else if(m_dropReference == ReferenceRightOf) {
                        previewBounds.x += previewBounds.z - horizontalExtent;
                        previewBounds.z = horizontalExtent;
                        previewPadding.y += horizontalExtent / scale;
                    } else if(m_dropReference == ReferenceBottomOf) {
                        previewBounds.w = verticalExtent;
                        previewPadding.x += verticalExtent / scale;
                    } else {
                        previewBounds.y += previewBounds.w - verticalExtent;
                        previewBounds.w = verticalExtent;
                        previewPadding.z += verticalExtent / scale;
                    }
                    setPadding(previewPadding);
                    Vector2 localPosition = mapFromGlobal(previewBounds.x,
                                                           previewBounds.y + previewBounds.w);
                    localPosition.x /= scale;
                    localPosition.y /= scale;
                    m_dropPreview->setPosition(Vector3(localPosition, 0.0f));
                    m_dropPreview->setSize(Vector2(previewBounds.z / scale,
                                                    previewBounds.w / scale));
                    m_dropPreview->setVisible(true);
                }
            }
            return;
        }
    }

    for(size_t i = 0; i < m_areas.size(); ++i) {
        ToolWindowManagerArea *area = m_areas[i];
        const Vector4 bounds = m_dragAreaBounds.size() == m_areas.size() ?
            m_dragAreaBounds[i] : area->clipRegion();
        if(position.x < bounds.x || position.x >= bounds.x + bounds.z ||
           position.y < bounds.y || position.y >= bounds.y + bounds.w ||
           bounds.z <= 0.0f || bounds.w <= 0.0f) {
            continue;
        }

        const float edgeDistance = kDropSensetiveZone * worldScale();
        m_dropArea = area;
        if(position.x - bounds.x < edgeDistance) {
            m_dropReference = ReferenceLeftOf;
            Input::mouseSetCursor(Input::CURSOR_HORSIZE);
        } else if(bounds.x + bounds.z - position.x <= edgeDistance) {
            m_dropReference = ReferenceRightOf;
            Input::mouseSetCursor(Input::CURSOR_HORSIZE);
        } else if(position.y - bounds.y < edgeDistance) {
            m_dropReference = ReferenceBottomOf;
            Input::mouseSetCursor(Input::CURSOR_VERSIZE);
        } else if(bounds.y + bounds.w - position.y <= edgeDistance) {
            m_dropReference = ReferenceTopOf;
            Input::mouseSetCursor(Input::CURSOR_VERSIZE);
        } else {
            m_dropReference = ReferenceAddTo;
            Input::mouseSetCursor(Input::CURSOR_HAND);
        }

        if(m_dropPreview) {
            if(m_previewArea != area || m_previewAtManagerEdge ||
               m_previewReference != m_dropReference) {
                if(m_previewArea || m_previewAtManagerEdge) {
                    clearDropPreview();
                }
                m_previewAtManagerEdge = false;
                m_previewArea = area;
                m_previewOriginalBounds = bounds;
                m_previewOriginalPadding = area->padding();
                m_previewReference = m_dropReference;
                m_previewAnimationStartTime = Timer::time();
            }

            const bool split = m_dropReference != ReferenceAddTo;
            const float duration = 0.18f;
            const float time = split ?
                MIN(1.0f, MAX(0.0f, (Timer::time() - m_previewAnimationStartTime) / duration)) : 1.0f;
            const float progress = time * time * (3.0f - 2.0f * time);

            Vector4 previewBounds(m_previewOriginalBounds);
            const float scale = worldScale();
            if(scale > 0.0f) {
                if(split) {
                    Vector4 padding(m_previewOriginalPadding);
                    const float horizontalExtent = MAX(kMinimumToolWindowAreaSize * scale,
                        m_previewOriginalBounds.z * kDropSplitShare) * progress;
                    const float verticalExtent = MAX(kMinimumToolWindowAreaSize * scale,
                        m_previewOriginalBounds.w * kDropSplitShare) * progress;
                    if(m_dropReference == ReferenceLeftOf) {
                        previewBounds.z = horizontalExtent;
                        padding.w += horizontalExtent / scale;
                    } else if(m_dropReference == ReferenceRightOf) {
                        previewBounds.x += previewBounds.z - horizontalExtent;
                        previewBounds.z = horizontalExtent;
                        padding.y += horizontalExtent / scale;
                    } else if(m_dropReference == ReferenceBottomOf) {
                        previewBounds.w = verticalExtent;
                        padding.x += verticalExtent / scale;
                    } else if(m_dropReference == ReferenceTopOf) {
                        previewBounds.y += previewBounds.w - verticalExtent;
                        previewBounds.w = verticalExtent;
                        padding.z += verticalExtent / scale;
                    }
                    area->setPadding(padding);
                }
                Vector2 localPosition = mapFromGlobal(previewBounds.x,
                                                       previewBounds.y + previewBounds.w);
                localPosition.x /= scale;
                localPosition.y /= scale;
                m_dropPreview->setPosition(Vector3(localPosition, 0.0f));
                m_dropPreview->setSize(Vector2(previewBounds.z / scale,
                                                previewBounds.w / scale));
                m_dropPreview->setVisible(true);
            }
        }
        return;
    }
    clearDropPreview();
    Input::mouseSetCursor(Input::CURSOR_ARROW);
}

void ToolWindowManager::finishToolWindowDrag(const Vector2 &position) {
    updateDropTarget(position);
    ToolWindowManagerArea *dropArea = m_dropArea;
    const ReferenceType dropReference = m_dropReference;
    const bool dropAtManagerEdge = m_dropAtManagerEdge;
    clearDropPreview();
    if(!m_draggedToolWindow || (!dropArea && !dropAtManagerEdge) ||
       (areaFor(m_draggedToolWindow) == dropArea &&
        dropReference == ReferenceAddTo && !dropAtManagerEdge)) {
        return;
    }
    if(dropAtManagerEdge) {
        moveToolWindowToEdge(m_draggedToolWindow, dropReference);
    } else {
        moveToolWindow(m_draggedToolWindow, dropReference, dropArea);
    }
    if(ToolWindowManagerArea *area = areaFor(m_draggedToolWindow)) {
        area->activateToolWindow(m_draggedToolWindow);
    }
}

void ToolWindowManager::clearDropPreview() {
    if(m_previewArea) {
        m_previewArea->setPadding(m_previewOriginalPadding);
    }
    if(m_previewAtManagerEdge) {
        setPadding(m_previewOriginalManagerPadding);
    }
    m_previewArea = nullptr;
    m_previewAtManagerEdge = false;
    if(m_dropPreview) {
        m_dropPreview->setVisible(false);
    }
}

void ToolWindowManager::setPrimaryToolWindow(Widget *toolWindow) {
    if(toolWindow && std::find(m_toolWindows.begin(), m_toolWindows.end(), toolWindow) == m_toolWindows.end()) {
        aWarning() << "Cannot set an unmanaged tool window as primary";
        return;
    }
    if(m_primaryToolWindow != toolWindow) {
        m_primaryToolWindow = toolWindow;
        updateSplitterPolicies();
    }
}

Widget *ToolWindowManager::primaryToolWindow() const {
    return m_primaryToolWindow;
}

void ToolWindowManager::activateToolWindow(Widget *toolWindow) {
    if(ToolWindowManagerArea *area = areaFor(toolWindow)) {
        area->activateToolWindow(toolWindow);
    }
}

void ToolWindowManager::addToolWindow(Widget *toolWindow, AreaType area) {
    addToolWindows(std::vector<Widget *>{toolWindow}, area);
}

void ToolWindowManager::addToolWindow(Widget *toolWindow, ReferenceType reference,
                                       ToolWindowManagerArea *area) {
    addToolWindows(std::vector<Widget *>{toolWindow}, reference, area);
}

void ToolWindowManager::addToolWindows(const std::vector<Widget *> &toolWindows, AreaType area) {
    if(area < LastUsedArea || area > NoArea) {
        aWarning() << "Invalid tool window area type";
        return;
    }
    if(area == NewFloatingArea) {
        aWarning() << "TODO: Native floating tool windows require Engine multi-window support";
        return;
    }

    std::vector<Widget *> added;
    for(Widget *toolWindow : toolWindows) {
        if(!toolWindow) {
            aWarning() << "Cannot add a null or uncomposed tool window";
            continue;
        }
        if(std::find(m_toolWindows.begin(), m_toolWindows.end(), toolWindow) != m_toolWindows.end()) {
            aWarning() << "Tool window has already been added";
            continue;
        }
        m_toolWindows.push_back(toolWindow);
        added.push_back(toolWindow);
    }

    if(!added.empty()) {
        if(!m_primaryToolWindow) {
            m_primaryToolWindow = added.front();
        }
        moveToolWindows(added, area);
    }
}

void ToolWindowManager::addToolWindows(const std::vector<Widget *> &toolWindows,
                                        ReferenceType reference,
                                        ToolWindowManagerArea *area) {
    if(reference < ReferenceAddTo || reference > ReferenceBottomOf ||
       std::find(m_areas.begin(), m_areas.end(), area) == m_areas.end()) {
        aWarning() << "Invalid tool window area reference";
        return;
    }

    std::vector<Widget *> added;
    for(Widget *toolWindow : toolWindows) {
        if(!toolWindow) {
            aWarning() << "Cannot add a null or uncomposed tool window";
            continue;
        }
        if(std::find(m_toolWindows.begin(), m_toolWindows.end(), toolWindow) != m_toolWindows.end()) {
            aWarning() << "Tool window has already been added";
            continue;
        }
        m_toolWindows.push_back(toolWindow);
        added.push_back(toolWindow);
    }

    if(!added.empty()) {
        moveToolWindows(added, reference, area);
    }
}

void ToolWindowManager::moveToolWindow(Widget *toolWindow, AreaType area) {
    moveToolWindows(std::vector<Widget *>{toolWindow}, area);
}

void ToolWindowManager::moveToolWindow(Widget *toolWindow, ReferenceType reference,
                                        ToolWindowManagerArea *area) {
    moveToolWindows(std::vector<Widget *>{toolWindow}, reference, area);
}

void ToolWindowManager::moveToolWindows(const std::vector<Widget *> &toolWindows, AreaType area) {
    if(area < LastUsedArea || area > NoArea) {
        aWarning() << "Invalid tool window area type";
        return;
    }
    if(area == NewFloatingArea) {
        aWarning() << "TODO: Native floating tool windows require Engine multi-window support";
        return;
    }

    for(Widget *toolWindow : toolWindows) {
        if(std::find(m_toolWindows.begin(), m_toolWindows.end(), toolWindow) == m_toolWindows.end()) {
            aWarning() << "Cannot move a tool window that is not managed";
            return;
        }
    }

    if(area == EmptySpaceArea) {
        for(ToolWindowManagerArea *existing : m_areas) {
            for(Widget *current : existing->toolWindows()) {
                if(std::find(toolWindows.begin(), toolWindows.end(), current) == toolWindows.end()) {
                    aWarning() << "EmptySpaceArea is only available when the manager has no other panels";
                    return;
                }
            }
        }
    }

    for(Widget *toolWindow : toolWindows) {
        if(ToolWindowManagerArea *areaForWindow = areaFor(toolWindow)) {
            areaForWindow->removeToolWindow(toolWindow);
        }
    }

    if(area == NoArea) {
        parkToolWindows(toolWindows);
        simplifyLayout();
        for(Widget *toolWindow : toolWindows) {
            toolWindowVisibilityChanged(toolWindow);
        }
        return;
    }

    ToolWindowManagerArea *target = nullptr;
    if(area == LastUsedArea) {
        if(std::find(m_areas.begin(), m_areas.end(), m_lastUsedArea) != m_areas.end()) {
            target = m_lastUsedArea;
        } else if(!m_areas.empty()) {
            target = m_areas.front();
        } else {
            target = createAndSetupArea();
            if(target && m_rootLayout) {
                m_rootLayout->addWidget(target);
            }
        }
    } else if(area == EmptySpaceArea) {
        if(!m_areas.empty()) {
            target = m_areas.front();
        } else {
            target = createAndSetupArea();
            if(target && m_rootLayout) {
                m_rootLayout->addWidget(target);
            }
        }
    }

    if(!target) {
        aWarning() << "Unable to find or create a tool window area";
        parkToolWindows(toolWindows);
        simplifyLayout();
        return;
    }

    target->addToolWindows(toolWindows);
    m_lastUsedArea = target;
    simplifyLayout();
    updateSplitterPolicies();

    for(Widget *toolWindow : toolWindows) {
        toolWindowVisibilityChanged(toolWindow);
    }
}

void ToolWindowManager::moveToolWindows(const std::vector<Widget *> &toolWindows,
                                        ReferenceType reference,
                                        ToolWindowManagerArea *area) {
    if(reference < ReferenceAddTo || reference > ReferenceBottomOf ||
       std::find(m_areas.begin(), m_areas.end(), area) == m_areas.end()) {
        aWarning() << "Invalid tool window area reference";
        return;
    }

    for(Widget *toolWindow : toolWindows) {
        if(std::find(m_toolWindows.begin(), m_toolWindows.end(), toolWindow) == m_toolWindows.end()) {
            aWarning() << "Cannot move a tool window that is not managed";
            return;
        }
    }

    const Vector2 targetSize(area->size());
    for(Widget *toolWindow : toolWindows) {
        if(ToolWindowManagerArea *areaForWindow = areaFor(toolWindow)) {
            areaForWindow->removeToolWindow(toolWindow);
        }
    }

    ToolWindowManagerArea *added = nullptr;
    if(reference == ReferenceAddTo) {
        area->addToolWindows(toolWindows);
        m_lastUsedArea = area;
    } else {
        added = createAndSetupArea();
        if(!added) {
            parkToolWindows(toolWindows);
            simplifyLayout();
            return;
        }
        if(!splitArea(area, added, reference)) {
            parkToolWindows(toolWindows);
            simplifyLayout();
            return;
        }
        added->addToolWindows(toolWindows);
        m_lastUsedArea = added;
    }

    simplifyLayout();
    updateSplitterPolicies();
    if(reference != ReferenceAddTo &&
       std::find(m_areas.begin(), m_areas.end(), area) != m_areas.end()) {
        setInitialSplitSize(area, added,
                            reference == ReferenceLeftOf || reference == ReferenceRightOf ?
                                Widget::Horizontal : Widget::Vertical, targetSize);
    }
    for(Widget *toolWindow : toolWindows) {
        toolWindowVisibilityChanged(toolWindow);
    }
}

void ToolWindowManager::moveToolWindowToEdge(Widget *toolWindow, ReferenceType reference) {
    if(!toolWindow || reference == ReferenceAddTo ||
       std::find(m_toolWindows.begin(), m_toolWindows.end(), toolWindow) == m_toolWindows.end()) {
        aWarning() << "Cannot dock an unmanaged tool window at the manager edge";
        return;
    }

    if(ToolWindowManagerArea *source = areaFor(toolWindow)) {
        source->removeToolWindow(toolWindow);
    }
    simplifyLayout();

    ToolWindowManagerArea *added = createAndSetupArea();
    if(!added) {
        parkToolWindows({toolWindow});
        simplifyLayout();
        return;
    }

    Widget *root = rootWidget();
    if(root) {
        if(!splitRoot(added, reference)) {
            parkToolWindows({toolWindow});
            simplifyLayout();
            return;
        }

        Vector2 areaSize(size());
        if(reference == ReferenceLeftOf || reference == ReferenceRightOf) {
            areaSize.x = kMinimumToolWindowAreaSize;
        } else {
            areaSize.y = kMinimumToolWindowAreaSize;
        }
        added->setSize(areaSize);
    } else if(m_rootLayout) {
        m_rootLayout->addWidget(added);
    } else {
        aWarning() << "Unable to dock a tool window without a root layout";
        parkToolWindows({toolWindow});
        simplifyLayout();
        return;
    }

    added->addToolWindows({toolWindow});
    m_lastUsedArea = added;
    simplifyLayout();
    updateSplitterPolicies();
    if(areaFor(m_primaryToolWindow) == added) {
        Splitter *splitter = dynamic_cast<Splitter *>(added->parentWidget());
        if(splitter) {
            Vector2 rootSize(root->size());
            const float edgeSize = kMinimumToolWindowAreaSize;
            const Vector2 splitterSize(splitter->size());
            const float remainingExtent = MAX(kMinimumToolWindowAreaSize,
                (reference == ReferenceLeftOf || reference == ReferenceRightOf ?
                    splitterSize.x : splitterSize.y) -
                edgeSize - splitter->handleWidth());
            if(reference == ReferenceLeftOf || reference == ReferenceRightOf) {
                rootSize.x = remainingExtent;
            } else {
                rootSize.y = remainingExtent;
            }
            root->setSize(rootSize);
            Vector2 addedSize(added->size());
            if(reference == ReferenceLeftOf || reference == ReferenceRightOf) {
                addedSize.x = edgeSize;
            } else {
                addedSize.y = edgeSize;
            }
            added->setSize(addedSize);
        }
    }
    toolWindowVisibilityChanged(toolWindow);
}

ToolWindowManagerArea *ToolWindowManager::areaFor(Widget *toolWindow) const {
    if(!toolWindow) {
        return nullptr;
    }
    for(ToolWindowManagerArea *area : m_areas) {
        const std::vector<Widget *> windows = area->toolWindows();
        if(std::find(windows.begin(), windows.end(), toolWindow) != windows.end()) {
            return area;
        }
    }
    return nullptr;
}

void ToolWindowManager::removeToolWindow(Widget *toolWindow) {
    auto it = std::find(m_toolWindows.begin(), m_toolWindows.end(), toolWindow);
    if(it == m_toolWindows.end()) {
        return;
    }
    moveToolWindow(toolWindow, NoArea);
    if(toolWindow) {
        if(m_rootLayout) {
            m_rootLayout->removeWidget(toolWindow);
        }
        toolWindow->setParent(nullptr);
        toolWindow->setEnabled(true);
        toolWindow->setVisible(true);
    }
    m_toolWindows.erase(std::remove(m_toolWindows.begin(), m_toolWindows.end(), toolWindow),
                        m_toolWindows.end());
    if(m_primaryToolWindow == toolWindow) {
        m_primaryToolWindow = nullptr;
        for(ToolWindowManagerArea *area : m_areas) {
            std::vector<Widget *> windows = area->toolWindows();
            if(!windows.empty()) {
                m_primaryToolWindow = windows.front();
                break;
            }
        }
        updateSplitterPolicies();
    }
}

std::vector<Widget *> ToolWindowManager::toolWindows() const {
    return m_toolWindows;
}

void ToolWindowManager::hideToolWindow(Widget *toolWindow) {
    if(std::find(m_toolWindows.begin(), m_toolWindows.end(), toolWindow) != m_toolWindows.end()) {
        moveToolWindow(toolWindow, NoArea);
    }
}

bool ToolWindowManager::saveState() const {
    if(!m_rootLayout || m_rootLayout->count() == 0) {
        return false;
    }
    if(m_rootLayout->count() != 1) {
        aWarning() << "Cannot save tool window state while the layout has multiple roots";
        return false;
    }

    std::set<TString> names;
    for(Widget *toolWindow : m_toolWindows) {
        if(!toolWindow) {
            aWarning() << "Cannot save state with an uncomposed tool window";
            return false;
        }
        const TString name = toolWindow->name();
        if(name.isEmpty() || !names.insert(name).second) {
            aWarning() << "Tool window actor names must be unique and non-empty to save state";
            return false;
        }
    }

    Variant state = saveWidgetState(rootWidget());
    if(state.isValid()) {
        Editor::settings()->setValue(kToolWindowState, state);
    }

    return true;
}

bool ToolWindowManager::restoreState() {
    Variant data = Editor::settings()->value(kToolWindowState);

    if(!data.isValid()) {
        return false;
    }

    const VariantMap state = data.toMap();
    auto typeIt = state.find(kType);
    if(typeIt == state.end() ||
       (typeIt->second.toString() != kArea && typeIt->second.toString() != kSplitter)) {
        return false;
    }

    moveToolWindows(m_toolWindows, NoArea);
    Widget *root = restoreWidgetState(state);
    if(!root) {
        simplifyLayout();
        return false;
    }
    m_rootLayout->addWidget(root);

    for(Widget *toolWindow : m_toolWindows) {
        //areaFor(toolWindow);
        toolWindowVisibilityChanged(toolWindow);
    }
    updateSplitterPolicies();
    return true;
}

bool ToolWindowManager::tabsClosable() const {
    return m_tabsClosable;
}

void ToolWindowManager::setTabsClosable(bool enabled) {
    if(m_tabsClosable == enabled) {
        return;
    }
    m_tabsClosable = enabled;
    for(ToolWindowManagerArea *area : m_areas) {
        area->setTabsClosable(enabled);
    }
}

void ToolWindowManager::toolWindowVisibilityChanged(Widget *toolWindow) {
    emitSignal(_SIGNAL(toolWindowVisibilityChanged(Widget *)), Variant::fromValue(toolWindow));
}

void ToolWindowManager::currentToolWindowChanged(Widget *toolWindow) {
    emitSignal(_SIGNAL(currentToolWindowChanged(Widget *)), Variant::fromValue(toolWindow));
}

void ToolWindowManager::onCurrentToolWindowChanged(Widget *toolWindow) {
    currentToolWindowChanged(toolWindow);
}

Splitter *ToolWindowManager::createSplitter() {
    Splitter *splitter = Widget::createWidget<Splitter>(
                TString("toolWindowSplitter_%1").arg(TString::number(static_cast<int>(++m_splitterCounter))), this);
    return splitter;
}

ToolWindowManagerArea *ToolWindowManager::createArea() {
    ToolWindowManagerArea *area = Widget::createWidget<ToolWindowManagerArea>(
                TString("toolWindowArea_%1").arg(TString::number(static_cast<int>(++m_areaCounter))), this);
    return area;
}

ToolWindowManagerArea *ToolWindowManager::createAndSetupArea() {
    ToolWindowManagerArea *area = createArea();
    if(!area) {
        aError() << "Unable to create tool window area";
        return nullptr;
    }
    area->setHorizontalPolicy(Widget::Expanding);
    area->setVerticalPolicy(Widget::Expanding);
    area->setMinimumSize(Vector2(kMinimumToolWindowAreaSize));
    area->setManager(this);
    m_areas.push_back(area);
    connect(area, _SIGNAL(currentToolWindowChanged(Widget *)),
            this, _SLOT(onCurrentToolWindowChanged(Widget *)));
    return area;
}

Splitter *ToolWindowManager::createAndSetupSplitter() {
    Splitter *splitter = createSplitter();
    if(!splitter) {
        aError() << "Unable to create tool window splitter";
        return nullptr;
    }
    splitter->setHorizontalPolicy(Widget::Expanding);
    splitter->setVerticalPolicy(Widget::Expanding);
    splitter->setMinimumSize(Vector2(kMinimumToolWindowAreaSize));
    splitter->setHandleWidth(6);
    splitter->setBackgroundColor(Vector4(0.26f, 0.26f, 0.26f, 1.0f));
    m_splitters.push_back(splitter);
    return splitter;
}

Widget *ToolWindowManager::rootWidget() const {
    if(!m_rootLayout || m_rootLayout->count() == 0) {
        return nullptr;
    }
    return m_rootLayout->widgetAt(0);
}

bool ToolWindowManager::splitArea(ToolWindowManagerArea *target,
                                   ToolWindowManagerArea *added,
                                   ReferenceType reference) {
    Widget *parent = target->parentWidget();
    if(!parent) {
        aWarning() << "Cannot split a detached tool window area";
        return false;
    }
    Layout *parentLayout = parent->layout();
    if(!parentLayout) {
        aWarning() << "Tool window area parent has no layout";
        return false;
    }

    const bool horizontal = reference == ReferenceLeftOf || reference == ReferenceRightOf;
    const bool before = reference == ReferenceLeftOf || reference == ReferenceTopOf;
    const int orientation = horizontal ? Widget::Horizontal : Widget::Vertical;
    Splitter *parentSplitter = dynamic_cast<Splitter *>(parent);
    const int targetIndex = parentLayout->indexOf(target);
    if(targetIndex < 0) {
        aWarning() << "Tool window area is missing from its parent layout";
        return false;
    }

    if(parentSplitter && parentSplitter->orentation() == orientation) {
        parentSplitter->insertWidget(before ? targetIndex : targetIndex + 1, added);
        updateSplitterPolicies();
        return true;
    }

    Splitter *splitter = createAndSetupSplitter();
    if(!splitter) {
        return false;
    }
    splitter->setOrientation(orientation);

    target->setParent(nullptr);
    splitter->setParent(parent);
    parentLayout->insertWidget(targetIndex, splitter);

    if(before) {
        splitter->insertWidget(0, added);
        splitter->insertWidget(1, target);
    } else {
        splitter->insertWidget(0, target);
        splitter->insertWidget(1, added);
    }
    updateSplitterPolicies();
    return true;
}

bool ToolWindowManager::splitRoot(Widget *added, ReferenceType reference) {
    Widget *root = rootWidget();
    if(!root || !added || !m_rootLayout) {
        aWarning() << "Cannot split an empty tool window manager root";
        return false;
    }

    const int rootIndex = m_rootLayout->indexOf(root);
    if(rootIndex < 0) {
        aWarning() << "Tool window manager root is missing from its layout";
        return false;
    }

    Splitter *splitter = createAndSetupSplitter();
    if(!splitter) {
        return false;
    }
    const bool horizontal = reference == ReferenceLeftOf || reference == ReferenceRightOf;
    const bool before = reference == ReferenceLeftOf || reference == ReferenceTopOf;
    splitter->setOrientation(horizontal ? Widget::Horizontal : Widget::Vertical);

    root->setParent(nullptr);
    splitter->setParent(this);
    m_rootLayout->insertWidget(rootIndex, splitter);
    if(before) {
        splitter->insertWidget(0, added);
        splitter->insertWidget(1, root);
    } else {
        splitter->insertWidget(0, root);
        splitter->insertWidget(1, added);
    }
    updateSplitterPolicies();
    return true;
}

void ToolWindowManager::setInitialSplitSize(ToolWindowManagerArea *target,
                                             ToolWindowManagerArea *added,
                                             int orientation,
                                             const Vector2 &targetSize) {
    if(!target || !added) {
        return;
    }
    Vector2 size(targetSize);
    if(Widget *parent = target->parentWidget()) {
        if(size.x <= 0.0f) {
            size.x = parent->size().x;
        }
        if(size.y <= 0.0f) {
            size.y = parent->size().y;
        }
    }
    if(orientation == Widget::Horizontal) {
        size.x = kMinimumToolWindowAreaSize;
    } else {
        size.y = size.y > 0.0f ?
            MAX(kMinimumToolWindowAreaSize, size.y * kDropSplitShare) :
            kMinimumToolWindowAreaSize;
    }
    added->setSize(size);

    if(areaFor(m_primaryToolWindow) == added) {
        Splitter *splitter = dynamic_cast<Splitter *>(added->parentWidget());
        if(splitter) {
            Vector2 fixedSize(targetSize);
            const float handleWidth = static_cast<float>(splitter->handleWidth());
            if(orientation == Widget::Horizontal) {
                fixedSize.x = MAX(kMinimumToolWindowAreaSize,
                    targetSize.x - size.x - handleWidth);
            } else {
                fixedSize.y = MAX(kMinimumToolWindowAreaSize,
                    targetSize.y - size.y - handleWidth);
            }
            target->setSize(fixedSize);
        }
    }
}

void ToolWindowManager::updateSplitterPolicies() {
    ToolWindowManagerArea *primaryArea = areaFor(m_primaryToolWindow);
    const auto containsPrimary = [primaryArea](Widget *widget, const auto &self) -> bool {
        if(!widget || !primaryArea) {
            return false;
        }
        if(widget == primaryArea) {
            return true;
        }
        Splitter *splitter = dynamic_cast<Splitter *>(widget);
        if(!splitter) {
            return false;
        }
        for(int i = 0; i < splitter->count(); ++i) {
            if(self(splitter->widget(i), self)) {
                return true;
            }
        }
        return false;
    };

    for(Splitter *splitter : m_splitters) {
        if(!splitter) {
            continue;
        }
        const bool horizontal = splitter->orentation() == Widget::Horizontal;
        int expandingIndex = 0;
        for(int i = 0; i < splitter->count(); ++i) {
            if(containsPrimary(splitter->widget(i), containsPrimary)) {
                expandingIndex = i;
                break;
            }
        }
        for(int i = 0; i < splitter->count(); ++i) {
            Widget *child = splitter->widget(i);
            if(!child) {
                continue;
            }
            if(horizontal) {
                child->setHorizontalPolicy(i == expandingIndex ? Widget::Expanding : Widget::Fixed);
                child->setVerticalPolicy(Widget::Expanding);
            } else {
                child->setVerticalPolicy(i == expandingIndex ? Widget::Expanding : Widget::Fixed);
                child->setHorizontalPolicy(Widget::Expanding);
            }
        }
    }
}

void ToolWindowManager::parkToolWindows(const std::vector<Widget *> &toolWindows) {
    for(Widget *toolWindow : toolWindows) {
        if(toolWindow) {
            toolWindow->setParent(this);
            if(m_rootLayout) {
                m_rootLayout->removeWidget(toolWindow);
            }
            toolWindow->setEnabled(false);
            toolWindow->setVisible(false);
        }
    }
}

void ToolWindowManager::simplifyLayout() {
    for(size_t i = 0; i < m_areas.size();) {
        ToolWindowManagerArea *area = m_areas[i];
        if(!area->toolWindows().empty()) {
            ++i;
            continue;
        }

        if(m_lastUsedArea == area) {
            m_lastUsedArea = nullptr;
        }
        Widget *parent = area->parentWidget();
        Layout *parentLayout = parent ? parent->layout() : nullptr;
        if(parentLayout) {
            parentLayout->removeWidget(area);
        }
        if(area) {
            area->setParent(nullptr);
            area->deleteLater();
        }
        m_areas.erase(m_areas.begin() + i);
    }

    bool changed = true;
    while(changed) {
        changed = false;
        for(size_t i = 0; i < m_splitters.size(); ++i) {
            Splitter *splitter = m_splitters[i];
            const int count = splitter->count();
            if(count > 1) {
                continue;
            }

            Widget *parent = splitter->parentWidget();
            Layout *parentLayout = parent ? parent->layout() : nullptr;
            const int index = parentLayout ? parentLayout->indexOf(splitter) : -1;
            if(!parentLayout || index < 0) {
                continue;
            }

            if(count == 1) {
                Widget *child = splitter->widget(0);
                if(child) {
                    parentLayout->insertWidget(index, child);
                }
                updateSplitterPolicies();
            }
            parentLayout->removeWidget(splitter);
            if(splitter) {
                splitter->setParent(nullptr);
                splitter->deleteLater();
            }
            m_splitters.erase(m_splitters.begin() + i);
            changed = true;
            break;
        }
    }
}

VariantMap ToolWindowManager::saveWidgetState(Widget *widget) const {
    VariantMap result;
    if(ToolWindowManagerArea *area = dynamic_cast<ToolWindowManagerArea *>(widget)) {
        result[kType] = Variant(kArea);
        VariantList names;
        for(Widget *toolWindow : area->toolWindows()) {
            if(toolWindow) {
                names.push_back(toolWindow->name());
            }
        }
        result[kObjectNames] = Variant(names);
        result[kCustomData] = area->saveState();
        return result;
    }

    if(Splitter *splitter = dynamic_cast<Splitter *>(widget)) {
        result[kType] = Variant(kSplitter);
        result[kOrientation] = Variant(splitter->orentation());
        VariantList items;
        VariantList sizes;
        for(int i = 0; i < splitter->count(); ++i) {
            Widget *child = splitter->widget(i);
            if(!child) {
                continue;
            }
            items.push_back(saveWidgetState(child));
            sizes.push_back(child->size());
        }
        result[kItems] = Variant(items);
        result[kSizes] = Variant(sizes);
        return result;
    }

    aWarning() << "Cannot serialize an unknown tool window layout widget";
    return result;
}

Widget *ToolWindowManager::restoreWidgetState(const VariantMap &data) {
    auto typeIt = data.find(kType);
    if(typeIt == data.end()) {
        aWarning() << "Tool window layout node has no type";
        return nullptr;
    }

    if(typeIt->second.toString() == kArea) {
        return restoreAreaState(data);
    }

    if(typeIt->second.toString() != kSplitter) {
        aWarning() << "Unknown tool window layout node type";
        return nullptr;
    }

    auto itemsIt = data.find(kItems);
    if(itemsIt == data.end() || itemsIt->second.toList().empty()) {
        aWarning() << "Invalid empty splitter in saved tool window state";
        return nullptr;
    }

    auto orientationIt = data.find(kOrientation);
    int orientation = Widget::Horizontal;
    if(orientationIt != data.end()) {
        orientation = orientationIt->second.toInt();
        if(orientation != Widget::Horizontal && orientation != Widget::Vertical) {
            aWarning() << "Invalid splitter orientation in saved tool window state";
            return nullptr;
        }
    }

    Splitter *splitter = createAndSetupSplitter();
    if(!splitter) {
        return nullptr;
    }
    splitter->setOrientation(orientation);

    const VariantList items = itemsIt->second.toList();
    auto sizesIt = data.find(kSizes);
    const VariantList sizes = sizesIt != data.end() ? sizesIt->second.toList() : VariantList();
    auto sizeIt = sizes.begin();
    for(const Variant &item : items) {
        Widget *child = restoreWidgetState(item.toMap());
        if(child) {
            splitter->insertWidget(-1, child);
            if(sizeIt != sizes.end()) {
                child->setSize(sizeIt->toVector2());
            }
        }
        if(sizeIt != sizes.end()) {
            ++sizeIt;
        }
    }
    if(splitter->count() == 0) {
        if(splitter) {
            splitter->deleteLater();
        }
        m_splitters.erase(std::remove(m_splitters.begin(), m_splitters.end(), splitter),
                          m_splitters.end());
        return nullptr;
    }
    return splitter;
}

ToolWindowManagerArea *ToolWindowManager::restoreAreaState(const VariantMap &data) {
    auto namesIt = data.find(kObjectNames);
    if(namesIt == data.end()) {
        aWarning() << "Tool window area has no tool window names";
        return nullptr;
    }

    std::vector<Widget *> windows;
    for(const Variant &nameValue : namesIt->second.toList()) {
        const TString name = nameValue.toString();
        auto it = std::find_if(m_toolWindows.begin(), m_toolWindows.end(),
                               [&name](Widget *window) {
            return window && window && window->name() == name;
        });
        if(it == m_toolWindows.end()) {
            aWarning() << "Tool window not found while restoring state:" << name;
            continue;
        }
        windows.push_back(*it);
    }
    if(windows.empty()) {
        return nullptr;
    }

    ToolWindowManagerArea *area = createAndSetupArea();
    if(!area) {
        return nullptr;
    }
    area->addToolWindows(windows);
    auto stateIt = data.find(kCustomData);
    if(stateIt != data.end()) {
        area->restoreState(stateIt->second);
    }
    m_lastUsedArea = area;
    return area;
}
