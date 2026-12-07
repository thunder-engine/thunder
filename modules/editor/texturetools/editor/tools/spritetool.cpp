#include "spritetool.h"

#include <algorithm>
#include <array>
#include <cmath>

#include <components/canvas.h>
#include <components/frame.h>
#include <components/widget.h>
#include <editor/undostack.h>
#include <gizmos.h>
#include <input.h>

#include <material.h>

#include <actor.h>
#include <transform.h>
#include <camera.h>
#include <resource.h>
#include <sprite.h>
#include <spriterender.h>
#include <systems/resourcesystem.h>

#include <viewport/handles.h>

#include "../spritecontrollerinterface.h"
#include "../actions/selectsprite.h"
#include "../actions/updatesprite.h"
#include "../actions/createsprite.h"
#include "../actions/destroysprite.h"

SpriteTool::SpriteTool(SpriteControllerInterface *controller) :
        m_controller(controller),
        m_settings(nullptr),
        m_borderAxes(0),
        m_useBorder(false),
        m_uiSprite(nullptr),
        m_uiDraftMinimum(0.0f),
        m_uiDraftMaximum(0.0f),
        m_uiCreating(false),
        m_uiCursorOwner(nullptr),
        m_uiCursorActive(false),
        m_uiParent(nullptr),
        m_uiDraftFrame(nullptr),
        m_uiBorderFrames(),
        m_uiCornerHandles(),
        m_uiBorderHandles(),
        m_uiScale(0.0f),
        m_uiOffset(0.0f) {

}

SpriteTool::~SpriteTool() {
    resetUIKitCursor();
    clearUIKitOverlay();
}

void SpriteTool::setSettings(TextureImportSettings *settings) {
    m_settings = settings;
    refreshUIKitOverlay();
}

void SpriteTool::setUIKitView(Widget *view) {
    if(m_uiParent == view) {
        return;
    }

    resetUIKitCursor();
    clearUIKitOverlay();
    if(!view) {
        return;
    }

    m_uiParent = view;
    m_uiDraftFrame = createUIKitFrame("SpriteDraft", Vector4(0.0f, 1.0f, 0.0f, 1.0f));
    m_uiDraftFrame->setVisible(false);

    for(Frame *&frame : m_uiBorderFrames) {
        frame = createUIKitFrame("SpriteBorder", Vector4(0.0f, 1.0f, 0.0f, 1.0f));
        frame->setBorder(Vector4(0.0f));
        frame->setBackgroundColor(Vector4(0.0f, 1.0f, 0.0f, 1.0f));
        frame->setVisible(false);
    }
    for(Frame *&frame : m_uiCornerHandles) {
        frame = createUIKitHandle("SpriteCornerHandle", Vector4(0.0f, 0.0f, 1.0f, 1.0f));
    }
    for(Frame *&frame : m_uiBorderHandles) {
        frame = createUIKitHandle("SpriteBorderHandle", Vector4(0.0f, 1.0f, 0.0f, 1.0f));
    }
    refreshUIKitOverlay();
}

void SpriteTool::setUIKitTransform(float scale, const Vector2 &offset) {
    m_uiScale = scale;
    m_uiOffset = offset;
    refreshUIKitOverlay();
}

void SpriteTool::refreshUIKitOverlay() {
    if(!m_uiParent) {
        return;
    }

    for(auto it = m_uiElementFrames.begin(); it != m_uiElementFrames.end();) {
        if(!m_settings || m_settings->elements().find(it->first) == m_settings->elements().end()) {
            delete it->second;
            it = m_uiElementFrames.erase(it);
        } else {
            ++it;
        }
    }

    if(!m_settings || m_uiScale <= 0.0f) {
        for(auto &entry : m_uiElementFrames) {
            entry.second->setVisible(false);
        }
        m_uiDraftFrame->setVisible(false);
        hideSliceControls();
        for(Frame *frame : m_uiCornerHandles) {
            frame->setVisible(false);
        }
        return;
    }

    for(const auto &entry : m_settings->elements()) {
        auto it = m_uiElementFrames.find(entry.first);
        if(it == m_uiElementFrames.end()) {
            Frame *frame = createUIKitFrame(entry.first, Vector4(0.2f, 0.5f, 1.0f, 1.0f));
            it = m_uiElementFrames.emplace(entry.first, frame).first;
        }
        Frame *frame = it->second;
        const bool selected = m_controller->isSelected(entry.first);
        frame->setBorderColor(selected ? Vector4(0.0f, 0.0f, 1.0f, 1.0f) :
                                         Vector4(1.0f, 0.0f, 0.0f, 1.0f));
        setFrameRect(frame, spriteMinimum(entry.second), spriteMaximum(entry.second));
        frame->setVisible(true);
    }

    Sprite *sprite = m_settings->element(m_controller->selectedElement());
    if(sprite) {
        const Vector2 minimum = spriteMinimum(sprite);
        const Vector2 maximum = spriteMaximum(sprite);
        const std::array<Vector2, 4> corners = {
            Vector2(minimum.x, minimum.y),
            Vector2(minimum.x, maximum.y),
            Vector2(maximum.x, minimum.y),
            Vector2(maximum.x, maximum.y)
        };
        for(size_t i = 0; i < m_uiCornerHandles.size(); ++i) {
            setHandlePosition(m_uiCornerHandles[i], corners[i]);
            m_uiCornerHandles[i]->setVisible(true);
        }

        if(sprite->mode() == Sprite::Sliced) {
            refreshSliceControls(sprite, minimum, maximum);
        } else {
            hideSliceControls();
        }
    } else {
        hideSliceControls();
        for(Frame *frame : m_uiCornerHandles) {
            frame->setVisible(false);
        }
    }

    if(m_uiCreating) {
        setFrameRect(m_uiDraftFrame, m_uiDraftMinimum, m_uiDraftMaximum);
        m_uiDraftFrame->setVisible(true);
    } else {
        m_uiDraftFrame->setVisible(false);
    }
}

Frame *SpriteTool::createUIKitFrame(const TString &name, const Vector4 &color) {
    Frame *frame = new Frame;
    frame->setName(name);
    frame->setParent(m_uiParent);
    frame->setBackgroundColor(Vector4(0.0f));
    frame->setBorderColor(color);
    frame->setBorder(Vector4(1.0f));
    return frame;
}

Frame *SpriteTool::createUIKitHandle(const TString &name, const Vector4 &color) {
    Frame *frame = createUIKitFrame(name, color);
    frame->setBorder(Vector4(0.0f));
    frame->setBackgroundColor(color);
    frame->setSize(Vector2(8.0f));
    return frame;
}

Vector2 SpriteTool::spriteMinimum(const Sprite *sprite) const {
    const Vector4 bounds(sprite->bounds());
    return Vector2(bounds.x, m_controller->height() - bounds.w);
}

Vector2 SpriteTool::spriteMaximum(const Sprite *sprite) const {
    const Vector4 bounds(sprite->bounds());
    return Vector2(bounds.z, m_controller->height() - bounds.y);
}

void SpriteTool::setFrameRect(Frame *frame, const Vector2 &minimum, const Vector2 &maximum) {
    const Vector2 frameSize(std::max(1.0f, (maximum.x - minimum.x) * m_uiScale),
                            std::max(1.0f, (maximum.y - minimum.y) * m_uiScale));
    frame->setSize(frameSize);
    frame->setPosition(Vector3(m_uiOffset.x +
                               ((minimum.x + maximum.x) * 0.5f - m_controller->width() * 0.5f) * m_uiScale,
                               m_uiOffset.y +
                               ((minimum.y + maximum.y) * 0.5f - m_controller->height() * 0.5f) * m_uiScale,
                               0.0f));
}

void SpriteTool::setHandlePosition(Frame *frame, const Vector2 &point) {
    const float contentScale = m_uiParent->canvas() ? m_uiParent->canvas()->contentScale() : 1.0f;
    const float handleSize = 8.0f / std::max(contentScale, EPSILON);
    frame->setSize(Vector2(handleSize));
    frame->setPosition(Vector3(m_uiOffset.x +
                               (point.x - m_controller->width() * 0.5f) * m_uiScale,
                               m_uiOffset.y +
                               (point.y - m_controller->height() * 0.5f) * m_uiScale,
                               0.0f));
    frame->raise();
}

void SpriteTool::hideSliceControls() {
    for(Frame *frame : m_uiBorderFrames) {
        frame->setVisible(false);
    }
    for(Frame *frame : m_uiBorderHandles) {
        frame->setVisible(false);
    }
}

void SpriteTool::refreshSliceControls(Sprite *sprite, const Vector2 &minimum,
                                      const Vector2 &maximum) {
    const Vector4 border(sprite->border());
    const float halfPixel = 0.5f / m_uiScale;
    const std::array<Vector2, 4> lineMinimum = {
        Vector2(minimum.x, minimum.y + border.y - halfPixel),
        Vector2(minimum.x, maximum.y - border.w - halfPixel),
        Vector2(minimum.x + border.x - halfPixel, minimum.y),
        Vector2(maximum.x - border.z - halfPixel, minimum.y)
    };
    const std::array<Vector2, 4> lineMaximum = {
        Vector2(maximum.x, minimum.y + border.y + halfPixel),
        Vector2(maximum.x, maximum.y - border.w + halfPixel),
        Vector2(minimum.x + border.x + halfPixel, maximum.y),
        Vector2(maximum.x - border.z + halfPixel, maximum.y)
    };
    for(size_t i = 0; i < m_uiBorderFrames.size(); ++i) {
        setFrameRect(m_uiBorderFrames[i], lineMinimum[i], lineMaximum[i]);
        m_uiBorderFrames[i]->setVisible(true);
    }

    const Vector2 innerMinimum(minimum.x + border.x, minimum.y + border.y);
    const Vector2 innerMaximum(maximum.x - border.z, maximum.y - border.w);
    const float centerX = (innerMinimum.x + innerMaximum.x) * 0.5f;
    const float centerY = (innerMinimum.y + innerMaximum.y) * 0.5f;
    const std::array<Vector2, 8> handles = {
        Vector2(innerMinimum.x, innerMinimum.y),
        Vector2(innerMinimum.x, innerMaximum.y),
        Vector2(innerMaximum.x, innerMinimum.y),
        Vector2(innerMaximum.x, innerMaximum.y),
        Vector2(centerX, innerMinimum.y),
        Vector2(centerX, innerMaximum.y),
        Vector2(innerMinimum.x, centerY),
        Vector2(innerMaximum.x, centerY)
    };
    for(size_t i = 0; i < m_uiBorderHandles.size(); ++i) {
        setHandlePosition(m_uiBorderHandles[i], handles[i]);
        m_uiBorderHandles[i]->setVisible(true);
    }
}

void SpriteTool::clearUIKitOverlay() {
    for(auto &entry : m_uiElementFrames) {
        delete entry.second;
    }
    m_uiElementFrames.clear();
    delete m_uiDraftFrame;
    m_uiDraftFrame = nullptr;
    for(Frame *&frame : m_uiBorderFrames) {
        delete frame;
        frame = nullptr;
    }
    for(Frame *&frame : m_uiCornerHandles) {
        delete frame;
        frame = nullptr;
    }
    for(Frame *&frame : m_uiBorderHandles) {
        delete frame;
        frame = nullptr;
    }
    m_uiParent = nullptr;
}

uint8_t SpriteTool::hitRect(const Vector2 &point, const Vector2 &minimum,
                            const Vector2 &maximum, float tolerance,
                            bool allowInterior) const {
    if(point.x < minimum.x - tolerance || point.x > maximum.x + tolerance ||
       point.y < minimum.y - tolerance || point.y > maximum.y + tolerance) {
        return 0;
    }

    uint8_t axes = 0;
    if(point.x <= minimum.x + tolerance && point.y >= minimum.y - tolerance &&
       point.y <= maximum.y + tolerance) {
        axes |= Handles::LEFT;
    }
    if(point.x >= maximum.x - tolerance && point.y >= minimum.y - tolerance &&
       point.y <= maximum.y + tolerance) {
        axes |= Handles::RIGHT;
    }
    if(point.y <= minimum.y + tolerance && point.x >= minimum.x - tolerance &&
       point.x <= maximum.x + tolerance) {
        axes |= Handles::BOTTOM;
    }
    if(point.y >= maximum.y - tolerance && point.x >= minimum.x - tolerance &&
       point.x <= maximum.x + tolerance) {
        axes |= Handles::TOP;
    }
    if(axes == 0 && allowInterior && point.x >= minimum.x && point.x <= maximum.x &&
       point.y >= minimum.y && point.y <= maximum.y) {
        axes = Handles::LEFT | Handles::RIGHT | Handles::BOTTOM | Handles::TOP;
    }
    return axes;
}

Sprite *SpriteTool::selectedSprite() const {
    return m_settings ? m_settings->element(m_controller->selectedElement()) : nullptr;
}

void SpriteTool::selectedHandle(const Vector2 &point, float tolerance, float contentScale,
                                float scale, uint8_t &axes, bool &border) const {
    axes = 0;
    border = false;
    Sprite *sprite = selectedSprite();
    if(!sprite) {
        return;
    }

    const uint32_t height = m_controller->height();
    const Vector4 bounds(sprite->bounds());
    const Vector2 minimum(bounds.x, height - bounds.w);
    const Vector2 maximum(bounds.z, height - bounds.y);
    const uint8_t outerAxes = hitRect(point, minimum, maximum, tolerance, false);

    if(sprite->mode() == Sprite::Sliced) {
        const Vector4 slice(sprite->border());
        const Vector2 innerMinimum(minimum.x + slice.x, minimum.y + slice.y);
        const Vector2 innerMaximum(maximum.x - slice.z, maximum.y - slice.w);
        const float centerX = (innerMinimum.x + innerMaximum.x) * 0.5f;
        const float centerY = (innerMinimum.y + innerMaximum.y) * 0.5f;
        const std::array<Vector2, 8> handles = {
            Vector2(innerMinimum.x, innerMinimum.y),
            Vector2(innerMinimum.x, innerMaximum.y),
            Vector2(innerMaximum.x, innerMinimum.y),
            Vector2(innerMaximum.x, innerMaximum.y),
            Vector2(centerX, innerMinimum.y),
            Vector2(centerX, innerMaximum.y),
            Vector2(innerMinimum.x, centerY),
            Vector2(innerMaximum.x, centerY)
        };
        const std::array<uint8_t, 8> handleAxes = {
            static_cast<uint8_t>(Handles::LEFT | Handles::BOTTOM),
            static_cast<uint8_t>(Handles::LEFT | Handles::TOP),
            static_cast<uint8_t>(Handles::RIGHT | Handles::BOTTOM),
            static_cast<uint8_t>(Handles::RIGHT | Handles::TOP),
            Handles::BOTTOM,
            Handles::TOP,
            Handles::LEFT,
            Handles::RIGHT
        };

        const float markerTolerance = std::min(tolerance, 4.0f /
                                               (std::max(contentScale, EPSILON) *
                                                std::max(scale, EPSILON)));
        float closestDistance = markerTolerance * markerTolerance;
        for(size_t i = 0; i < handles.size(); ++i) {
            const Vector2 delta(point - handles[i]);
            const float distance = delta.x * delta.x + delta.y * delta.y;
            if(std::abs(delta.x) <= markerTolerance && std::abs(delta.y) <= markerTolerance &&
               distance <= closestDistance) {
                closestDistance = distance;
                axes = handleAxes[i];
            }
        }
        if(axes != 0) {
            border = true;
            return;
        }

        if((slice.x <= EPSILON && (outerAxes & Handles::LEFT)) ||
           (slice.z <= EPSILON && (outerAxes & Handles::RIGHT)) ||
           (slice.y <= EPSILON && (outerAxes & Handles::BOTTOM)) ||
           (slice.w <= EPSILON && (outerAxes & Handles::TOP))) {
            axes = outerAxes;
            return;
        }
    }

    axes = hitRect(point, minimum, maximum, tolerance, true);
}

Input::CursorShape SpriteTool::cursorForAxes(uint8_t axes) const {
    const uint8_t allAxes = Handles::LEFT | Handles::RIGHT | Handles::BOTTOM | Handles::TOP;
    if(axes == allAxes) {
        return Input::CURSOR_ALLSIZE;
    }
    if(axes == (Handles::TOP | Handles::RIGHT) ||
       axes == (Handles::BOTTOM | Handles::LEFT)) {
        return Input::CURSOR_BDIAGSIZE;
    }
    if(axes == (Handles::TOP | Handles::LEFT) ||
       axes == (Handles::BOTTOM | Handles::RIGHT)) {
        return Input::CURSOR_FDIAGSIZE;
    }
    if(axes == (Handles::TOP | Handles::BOTTOM)) {
        return Input::CURSOR_VERSIZE;
    }
    if(axes == (Handles::LEFT | Handles::RIGHT)) {
        return Input::CURSOR_HORSIZE;
    }
    if(axes == Handles::TOP || axes == Handles::BOTTOM) {
        return Input::CURSOR_VERSIZE;
    }
    if(axes == Handles::LEFT || axes == Handles::RIGHT) {
        return Input::CURSOR_HORSIZE;
    }
    return Input::CURSOR_ARROW;
}

TString SpriteTool::elementAt(const Vector2 &point) const {
    if(!m_settings) {
        return TString();
    }
    const uint32_t height = m_controller->height();
    for(const auto &entry : m_settings->elements()) {
        const Vector4 bounds(entry.second->bounds());
        const Vector2 minimum(bounds.x, height - bounds.w);
        const Vector2 maximum(bounds.z, height - bounds.y);
        if(point.x >= minimum.x && point.x <= maximum.x &&
           point.y >= minimum.y && point.y <= maximum.y) {
            return entry.first;
        }
    }
    return TString();
}

void SpriteTool::updateSprite(Sprite *sprite, uint8_t axes, bool useBorder,
                              const Vector3 &point, Vector3 &savedPoint) {
    if(!sprite) {
        return;
    }

    const uint32_t height = m_controller->height();
    const Vector4 bounds(sprite->bounds());
    Vector2 minimum(bounds.x, height - bounds.w);
    Vector2 maximum(bounds.z, height - bounds.y);
    const Vector4 border(sprite->border());
    Vector2 borderMinimum(border.x, border.y);
    Vector2 borderMaximum(border.z, border.w);
    const Vector2 delta(point.x - savedPoint.x, point.y - savedPoint.y);

    if(useBorder) {
        minimum = borderMinimum;
        maximum = borderMaximum;
    }

    const uint8_t allAxes = Handles::LEFT | Handles::RIGHT | Handles::BOTTOM | Handles::TOP;
    if(axes == allAxes) {
        minimum += delta;
        maximum += delta;
    } else if(axes == (Handles::TOP | Handles::RIGHT)) {
        maximum += useBorder ? -delta : delta;
    } else if(axes == (Handles::TOP | Handles::LEFT)) {
        minimum.x += delta.x;
        maximum.y += useBorder ? -delta.y : delta.y;
    } else if(axes == (Handles::BOTTOM | Handles::RIGHT)) {
        maximum.x += useBorder ? -delta.x : delta.x;
        minimum.y += delta.y;
    } else if(axes == (Handles::BOTTOM | Handles::LEFT)) {
        minimum += delta;
    } else if(axes == Handles::TOP) {
        maximum.y += useBorder ? -delta.y : delta.y;
    } else if(axes == Handles::BOTTOM) {
        minimum.y += delta.y;
    } else if(axes == Handles::LEFT) {
        minimum.x += delta.x;
    } else if(axes == Handles::RIGHT) {
        maximum.x += useBorder ? -delta.x : delta.x;
    }

    if(useBorder) {
        const Vector2 size(bounds.z - bounds.x, bounds.w - bounds.y);
        borderMinimum.x = CLAMP(minimum.x, 0.0f, size.x);
        borderMinimum.y = CLAMP(minimum.y, 0.0f, size.y - maximum.y);
        borderMaximum.x = CLAMP(maximum.x, 0.0f, size.x - minimum.x);
        borderMaximum.y = CLAMP(maximum.y, 0.0f, size.y);
        sprite->setBorder(Vector4(borderMinimum, borderMaximum));
    } else {
        minimum.x = MAX(minimum.x, 0.0f);
        minimum.y = MAX(minimum.y, 0.0f);
        maximum.x = MIN(maximum.x, m_controller->width());
        maximum.y = MIN(maximum.y, height);
        sprite->setBounds(Vector4(minimum.x, height - maximum.y,
                                  maximum.x, height - minimum.y));
    }

    m_controller->updated();
    savedPoint = point;
}

void SpriteTool::beginUIKitControl(const Vector2 &point, uint8_t axes, bool useBorder,
                                   bool insideImage) {
    const TString selectedBefore = m_controller->selectedElement();
    if(axes != 0 && !selectedBefore.isEmpty()) {
        m_uiSprite = selectedSprite();
        if(!m_uiSprite) {
            return;
        }
        m_uiSavedProperties = ResourceSystem::saveResourceProperties(m_uiSprite);
        m_savedPoint = Vector3(point, 0.0f);
        m_borderAxes = axes;
        m_useBorder = useBorder;
        m_controller->setDrag(true);
        return;
    }

    const TString key = insideImage ? elementAt(point) : TString();
    if(UndoStack *undo = m_controller->undoRedo()) {
        undo->push(new SelectSprite(key, m_controller));
    } else {
        m_controller->selectElement(key);
    }
    if(insideImage && key.isEmpty() && selectedBefore.isEmpty()) {
        m_uiCreating = true;
        m_startPoint = Vector3(point, 0.0f);
        updateUIKitDraft(point);
    }
}

void SpriteTool::finishUIKitControl() {
    if(m_uiSprite && !m_uiSavedProperties.empty()) {
        VariantMap updatedProperties = ResourceSystem::saveResourceProperties(m_uiSprite);
        if(UndoStack *undo = m_controller->undoRedo()) {
            ResourceSystem::loadResourceProperties(m_uiSprite, m_uiSavedProperties);
            undo->push(new UpdateSprite(updatedProperties, m_controller));
        }
    }
    m_controller->setDrag(false);
    m_uiSprite = nullptr;
    m_uiSavedProperties.clear();
    m_useBorder = false;
    m_borderAxes = 0;
}

void SpriteTool::cancelUIKitControl() {
    if(m_uiSprite && !m_uiSavedProperties.empty()) {
        ResourceSystem::loadResourceProperties(m_uiSprite, m_uiSavedProperties);
        m_controller->updated();
    }
    m_controller->setDrag(false);
    m_uiSprite = nullptr;
    m_uiSavedProperties.clear();
    m_useBorder = false;
    m_borderAxes = 0;
}

void SpriteTool::updateUIKitDraft(const Vector2 &point) {
    m_uiDraftMinimum = Vector2(std::min(m_startPoint.x, point.x),
                               std::min(m_startPoint.y, point.y));
    m_uiDraftMaximum = Vector2(std::max(m_startPoint.x, point.x),
                               std::max(m_startPoint.y, point.y));
    refreshUIKitOverlay();
}

void SpriteTool::resetUIKitCursor() {
    if(!m_uiCursorActive) {
        return;
    }
    if(m_uiCursorOwner) {
        if(Canvas *uiCanvas = m_uiCursorOwner->canvas()) {
            uiCanvas->restoreCursorOverride(m_uiCursorOwner);
        } else {
            Input::mouseSetCursor(Input::CURSOR_ARROW);
        }
    } else {
        Input::mouseSetCursor(Input::CURSOR_ARROW);
    }
    m_uiCursorOwner = nullptr;
    m_uiCursorActive = false;
}

void SpriteTool::updateUIKit(Widget *view, const Vector2 &viewPosition,
                             const Vector2 &point, const Vector2 &clamped,
                             float scale, float contentScale,
                             bool nearImage, bool insideImage) {
    if(!view) {
        resetUIKitCursor();
        return;
    }

    const bool active = m_controller->isDrag() || m_uiCreating;
    if(!active && !view->isHovered(viewPosition)) {
        resetUIKitCursor();
        return;
    }

    m_currentPoint = Vector3(clamped, 0.0f);
    uint8_t axes = 0;
    bool border = false;
    if(nearImage) {
        selectedHandle(point, 6.0f / scale, contentScale, scale, axes, border);
    }

    const Input::CursorShape cursor = cursorForAxes(axes);
    if(m_uiCursorOwner != view) {
        resetUIKitCursor();
        m_uiCursorOwner = view;
    }
    if(Canvas *uiCanvas = view->canvas()) {
        uiCanvas->setCursorOverride(view, cursor);
    } else {
        Input::mouseSetCursor(cursor);
    }
    m_uiCursorActive = true;

    if(Input::isMouseButtonDown(Input::MOUSE_LEFT) && !m_controller->isDrag() &&
       !m_uiCreating) {
        beginUIKitControl(clamped, axes, border, insideImage);
    }

    if(m_controller->isDrag()) {
        if(Input::isMouseButton(Input::MOUSE_LEFT)) {
            updateSprite(m_uiSprite, m_borderAxes, m_useBorder, m_currentPoint, m_savedPoint);
        } else if(Input::isMouseButtonUp(Input::MOUSE_LEFT)) {
            finishUIKitControl();
        }
    } else if(m_uiCreating) {
        if(Input::isMouseButton(Input::MOUSE_LEFT)) {
            updateUIKitDraft(clamped);
        } else if(Input::isMouseButtonUp(Input::MOUSE_LEFT)) {
            updateUIKitDraft(clamped);
            if(m_uiDraftMaximum.x > m_uiDraftMinimum.x &&
               m_uiDraftMaximum.y > m_uiDraftMinimum.y) {
                const Vector2 minimum(m_uiDraftMinimum.x,
                                      m_controller->height() - m_uiDraftMaximum.y);
                const Vector2 maximum(m_uiDraftMaximum.x,
                                      m_controller->height() - m_uiDraftMinimum.y);
                if(UndoStack *undo = m_controller->undoRedo()) {
                    undo->push(new CreateSprite(minimum, maximum, m_controller));
                }
            }
            m_uiCreating = false;
            refreshUIKitOverlay();
        }
    }

    if(Input::isMouseButtonDown(Input::MOUSE_RIGHT) && m_controller->isDrag()) {
        cancelUIKitControl();
    }
    if(Input::isKeyDown(Input::KEY_DELETE) && !m_controller->selectedElement().isEmpty()) {
        if(UndoStack *undo = m_controller->undoRedo()) {
            undo->push(new DestroySprite(m_controller));
        }
    }
}

void SpriteTool::beginControl() {
    m_savedPoint = m_currentPoint;

    m_savedElements.clear();
    for(auto &it : m_settings->elements()) {
        m_savedElements[it.first] = ResourceSystem::saveResourceProperties(it.second);
    }

    m_useBorder =
            (m_borderAxes == (Handles::LEFT | Handles::TOP)) ||
            (m_borderAxes == (Handles::LEFT | Handles::BOTTOM)) ||
            (m_borderAxes == (Handles::RIGHT | Handles::TOP)) ||
            (m_borderAxes == (Handles::RIGHT | Handles::BOTTOM)) ||
            m_borderAxes == Handles::LEFT || m_borderAxes == Handles::RIGHT ||
            m_borderAxes == Handles::TOP || m_borderAxes == Handles::BOTTOM;
}

void SpriteTool::cancelControl() {
    for(auto &it : m_settings->elements()) {
        auto &saved = m_savedElements[it.first];

        ResourceSystem::loadResourceProperties(it.second, saved.toMap());
    }
}

void SpriteTool::update(bool pivot, bool local, bool snap) {
    bool isDrag = m_controller->isDrag();
    Input::CursorShape shape = Input::CURSOR_ARROW;

    const uint32_t height = static_cast<float>(m_controller->height());

    m_currentPoint = m_controller->world();

    VariantMap elementData;

    TString selected(m_controller->selectedElement());
    for(auto &it : m_settings->elements()) {
        Sprite *ed = it.second;
        Vector4 bounds(ed->bounds());
        Vector4 border(ed->border());

        Vector2 min(bounds.x, bounds.y);
        Vector2 max(bounds.z, bounds.w);
        Vector2 edmin(min);
        Vector2 edmax(max);
        Vector2 edborderMin(border.x, border.y);
        Vector2 edborderMax(border.z, border.w);

        edmin.y = height - max.y;
        edmax.y = height - min.y;

        AABBox rect;
        rect.setBox(Vector3(edmin, 0.0f), Vector3(edmax, 0.0f));

        if(m_controller->isSelected(it.first)) {
            Vector3 tl0(edmin.x, edmax.y - edborderMax.y, 0.0f);
            Vector3 tr0(edmax.x, edmax.y - edborderMax.y, 0.0f);
            Vector3 bl0(edmin.x, edmin.y + edborderMin.y, 0.0f);
            Vector3 br0(edmax.x, edmin.y + edborderMin.y, 0.0f);

            Vector3 tl1(edmin.x + edborderMin.x, edmax.y, 0.0f);
            Vector3 tr1(edmax.x - edborderMax.x, edmax.y, 0.0f);
            Vector3 bl1(edmin.x + edborderMin.x, edmin.y, 0.0f);
            Vector3 br1(edmax.x - edborderMax.x, edmin.y, 0.0f);

            Gizmos::drawLines({tr0, tl0, br0, bl0, tr1, br1, tl1, bl1}, {0,1,2,3,4,5,6,7}, Handles::s_yColor);

            AABBox sub;
            sub.setBox(Vector3(edmin.x + edborderMin.x, edmin.y + edborderMin.y, 0.0f),
                       Vector3(edmax.x - edborderMax.x, edmax.y - edborderMax.y, 0.0f));

            int axis;

            if(!isDrag) {
                m_borderAxes = 0;
            }

            Handles::s_Color = Handles::s_yColor;
            Handles::rectTool(sub.center, sub.extent * 2.0f, axis, true, isDrag);

            if(!isDrag) {
                m_borderAxes = Handles::s_Axes;
            }

            Handles::s_Color = Handles::s_zColor;
            m_currentPoint = Handles::rectTool(rect.center, rect.extent * 2.0f, axis, false, isDrag);
            Handles::s_Color = Handles::s_Normal;

            uint8_t axes = Handles::s_Axes;
            if(m_useBorder) {
                axes = m_borderAxes;
            }

            if(isDrag) {
                updateSprite(ed, axes, m_useBorder, m_currentPoint, m_savedPoint);
            }

            const uint8_t allAxes = Handles::TOP | Handles::BOTTOM | Handles::LEFT | Handles::RIGHT;
            if(axes == allAxes) {
                if(m_borderAxes != 0 && m_borderAxes != allAxes) {
                    axes = m_borderAxes;
                }
            }
            shape = cursorForAxes(axes);

            elementData = ResourceSystem::saveResourceProperties(ed);
        } else {
            Gizmos::drawWireRectangle(rect.center, Vector2(rect.extent.x * 2.0f, rect.extent.y * 2.0f), Handles::s_xColor);
        }
    }

    if(Input::isMouseButtonDown(Input::MOUSE_LEFT)) {
        m_currentPoint = m_startPoint = m_controller->world();

        if(Handles::s_Axes == 0) {
            TString key;

            Vector3 world = m_controller->world();
            for(auto &it : m_settings->elements()) {
                Sprite *ed = it.second;
                Vector4 bounds(ed->bounds());

                float yMin = height - bounds.w;
                float yMax = height - bounds.y;
                if(bounds.x < world.x && bounds.z > world.x &&
                    yMin < world.y && yMax > world.y) {
                    key = it.first;
                    break;
                }
            }

            m_controller->undoRedo()->push(new SelectSprite(key, m_controller));
        } else if(!isDrag) {
            m_controller->setDrag(true);
        }
    }

    if(Input::isMouseButtonUp(Input::MOUSE_LEFT)) {
        if(isDrag && !selected.isEmpty()) {
            cancelControl();
            m_controller->undoRedo()->push(new UpdateSprite(elementData, m_controller));
        }

        m_useBorder = false;
        m_controller->setDrag(false);

        if(selected.isEmpty() && m_currentPoint != m_startPoint) {
            uint32_t xmin = MIN(m_startPoint.x, m_currentPoint.x);
            uint32_t xmax = MAX(m_startPoint.x, m_currentPoint.x);
            uint32_t ymin = height - MAX(m_startPoint.y, m_currentPoint.y);
            uint32_t ymax = height - MIN(m_startPoint.y, m_currentPoint.y);

            m_controller->undoRedo()->push(new CreateSprite(Vector2(xmin, ymin), Vector2(xmax, ymax), m_controller));
            m_startPoint = m_currentPoint;
        }
    }

    if(selected.isEmpty() && Input::isMouseButton(Input::MOUSE_LEFT) && m_currentPoint != m_startPoint) {
        AABBox bb;
        bb.setBox(m_startPoint, m_currentPoint);
        Gizmos::drawWireRectangle(bb.center, Vector2(bb.extent.x * 2.0f, bb.extent.y * 2.0f), Handles::s_yColor);
    }

    if(isDrag && Input::isMouseButtonDown(Input::MOUSE_RIGHT)) {
        cancelControl();
        m_useBorder = false;
        m_controller->setDrag(false);
    }

    if(!selected.isEmpty() && Input::isKeyDown(Input::KEY_DELETE)) {
        m_controller->undoRedo()->push(new DestroySprite(m_controller));
    }

    Input::mouseSetCursor(shape);
}

TString SpriteTool::icon() const {
    return ".editor/composer.png/Transform";
}

TString SpriteTool::image() const {
    return ":/Images/editor/Transform.png";
}

TString SpriteTool::name() const {
    return "Resize";
}

TString SpriteTool::component() const {
    return SpriteRender::metaClass()->name();
}
