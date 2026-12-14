#ifndef ANIMATIONTRACKVIEW_H
#define ANIMATIONTRACKVIEW_H

#include <image.h>

#include <animationcurve.h>
#include <resources/mesh.h>
#include <resources/animationclip.h>

#include <functional>
#include <vector>

class Canvas;
class MaterialInstance;
class AnimationController;
class AnimationEdit;
class AnimationRuler;

class AnimationTrackView : public Image {
public:
    enum { TrackHeight = 18 };

public:
    explicit AnimationTrackView(AnimationEdit *editor);
    ~AnimationTrackView() override;

    void setModel(AnimationController *model);
    void setSelection(int row, int key);
    void setTrackOrder(const std::vector<int> &rows);
    void resetTimeOffset();
    float pixelsPerSecond() const;
    float timeOffset() const;
    float timeOriginOffset() const;
    void setTimeOriginOffset(float offset);
    void setTimeState(float pixelsPerSecond, float timeOffset);
    void setRuler(AnimationRuler *ruler);
    void setTimeStateChangedCallback(std::function<void()> callback);
    void setHorizontalScrollCallback(std::function<void(int)> callback);
    float contentWidth(float minimumWidth) const;
    void setContentWidthChangedCallback(std::function<void()> callback);
    void refresh();

    void draw() override;
    bool onMouseDown(int x, int y) override;
    bool onMouseMove(int x, int y) override;
    bool onMouseUp(int x, int y) override;
    bool onMouseWheel(int delta, bool horizontal) override;

protected:
    void boundChanged(const Vector2 &size) override;

private:
    float timeAt(float x) const;
    float timeToX(float time) const;
    int trackAtVisualRow(int row) const;
    void notifyTimeStateChanged();
    void appendInstance(ByteArray &buffer, float x, float y, float width, float height,
                        const Vector4 &color);
    void appendRect(ByteArray &buffer, float x, float y, float width, float height,
                    const Vector4 &color);
    void appendKey(float x, float y, const Vector4 &color);
    void updateInstanceTransform(ByteArray &buffer, Matrix4 &appliedTransform,
                                 uint32_t &appliedHash, bool &isApplied,
                                 const Matrix4 &currentTransform, uint32_t currentHash);
    void drawInstances(Canvas *canvas, Mesh *mesh, ByteArray &buffer);

private:
    AnimationEdit *m_editor;
    AnimationController *m_model;
    AnimationRuler *m_ruler;
    AnimationClip *m_dragClip;
    Mesh *m_keyMesh;
    MaterialInstance *m_frameMaterial;
    ByteArray m_rectInstances;
    ByteArray m_keyInstances;
    Matrix4 m_rectTransform;
    Matrix4 m_keyTransform;
    uint32_t m_instanceStride;
    uint32_t m_rectTransformHash;
    uint32_t m_keyTransformHash;

    int m_selectedRow;
    int m_selectedKey;
    float m_pixelsPerSecond;
    float m_timeOffset;
    float m_timeOriginOffset;
    float m_mouseX;
    float m_panLastX;
    float m_dragPosition;
    float m_initialDragPosition;
    int m_dragRow;
    int m_dragKey;
    bool m_draggingKey;
    bool m_panning;
    bool m_rectTransformApplied;
    bool m_keyTransformApplied;
    std::function<void()> m_contentWidthChanged;
    std::function<void()> m_timeStateChanged;
    std::function<void(int)> m_horizontalScroll;
    AnimationTracks m_originalTracks;
    std::vector<int> m_trackOrder;
};

#endif // ANIMATIONTRACKVIEW_H
