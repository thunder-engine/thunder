#ifndef SPRITETOOL_H
#define SPRITETOOL_H

#include <array>
#include <map>

#include <editor/editortool.h>
#include <input.h>

#include "textureconverter.h"

class SpriteControllerInterface;
class Sprite;
class Frame;
class Widget;

class SpriteTool : public EditorTool {
public:
    explicit SpriteTool(SpriteControllerInterface *controller);
    ~SpriteTool() override;

    void setSettings(TextureImportSettings *settings);
    void setUIKitView(Widget *view);
    void setUIKitTransform(float scale, const Vector2 &offset);
    void refreshUIKitOverlay();
    void updateUIKit(Widget *view, const Vector2 &viewPosition, const Vector2 &point,
                     const Vector2 &clamped, float scale, float contentScale,
                     bool nearImage, bool insideImage);
    void resetUIKitCursor();
    bool isCreatingUIKit() const { return m_uiCreating; }

protected:
    void update(bool pivot, bool local, bool snap) override;

    void beginControl() override;
    void cancelControl() override;

    TString icon() const override;
    TString image() const override;
    TString name() const override;

    TString component() const override;

protected:
    uint8_t hitRect(const Vector2 &point, const Vector2 &minimum, const Vector2 &maximum,
                    float tolerance, bool allowInterior) const;
    Sprite *selectedSprite() const;
    void selectedHandle(const Vector2 &point, float tolerance, float contentScale,
                        float scale, uint8_t &axes, bool &border) const;
    Input::CursorShape cursorForAxes(uint8_t axes) const;
    TString elementAt(const Vector2 &point) const;
    void updateSprite(Sprite *sprite, uint8_t axes, bool useBorder,
                      const Vector3 &point, Vector3 &savedPoint);
    void beginUIKitControl(const Vector2 &point, uint8_t axes, bool useBorder,
                           bool insideImage);
    void finishUIKitControl();
    void cancelUIKitControl();
    void updateUIKitDraft(const Vector2 &point);
    Frame *createUIKitFrame(const TString &name, const Vector4 &color);
    Frame *createUIKitHandle(const TString &name, const Vector4 &color);
    Vector2 spriteMinimum(const Sprite *sprite) const;
    Vector2 spriteMaximum(const Sprite *sprite) const;
    void setFrameRect(Frame *frame, const Vector2 &minimum, const Vector2 &maximum);
    void setHandlePosition(Frame *frame, const Vector2 &point);
    void hideSliceControls();
    void refreshSliceControls(Sprite *sprite, const Vector2 &minimum, const Vector2 &maximum);
    void clearUIKitOverlay();

    VariantMap m_savedElements;

    SpriteControllerInterface *m_controller;

    TextureImportSettings *m_settings;

    AABBox m_savedBox;

    AABBox m_box;

    Vector3 m_startPoint;
    Vector3 m_savedPoint;
    Vector3 m_currentPoint;

    uint8_t m_borderAxes;

    bool m_useBorder;

    Sprite *m_uiSprite;
    VariantMap m_uiSavedProperties;
    Vector2 m_uiDraftMinimum;
    Vector2 m_uiDraftMaximum;
    bool m_uiCreating;
    Widget *m_uiCursorOwner;
    bool m_uiCursorActive;
    Widget *m_uiParent;
    Frame *m_uiDraftFrame;
    std::array<Frame *, 4> m_uiBorderFrames;
    std::array<Frame *, 4> m_uiCornerHandles;
    std::array<Frame *, 8> m_uiBorderHandles;
    std::map<TString, Frame *> m_uiElementFrames;
    float m_uiScale;
    Vector2 m_uiOffset;
};

#endif // SPRITETOOL_H
