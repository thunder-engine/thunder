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
#ifndef LINEEDIT_H
#define LINEEDIT_H

#include <frame.h>

#include <font.h>

class Label;
class Sprite;

class UIKIT_EXPORT LineEdit : public Frame {
    A_OBJECT(LineEdit, Frame, UI)

    A_PROPERTIES(
        A_PROPERTY(TString, text, LineEdit::text, LineEdit::setText),
        A_PROPERTYEX(int, alignment, LineEdit::alignment, LineEdit::setAlignment, "editor=Alignment, css=text-align"),
        A_PROPERTY(TString, placeholderText, LineEdit::placeholderText, LineEdit::setPlaceholderText),
        A_PROPERTY(bool, selectAllOnFocus, LineEdit::selectAllOnFocus, LineEdit::setSelectAllOnFocus),
        A_PROPERTYEX(Font *, font, LineEdit::font, LineEdit::setFont, "editor=Asset"),
        A_PROPERTYEX(Vector4, textColor, LineEdit::textColor, LineEdit::setTextColor, "editor=Color"),
        A_PROPERTYEX(Vector2, iconSize, LineEdit::iconSize, LineEdit::setIconSize, "css=icon-size")
    )
    A_METHODS(
        A_SIGNAL(LineEdit::focusIn),
        A_SIGNAL(LineEdit::focusOut),
        A_SIGNAL(LineEdit::editingFinished),
        A_SIGNAL(LineEdit::editingCanceled)
    )
    A_NOENUMS()

public:
    LineEdit();
    ~LineEdit();

    TString text() const;
    void setText(const TString &text);
    int alignment() const;
    void setAlignment(int alignment);
    void selectAll();

    bool selectAllOnFocus() const;
    void setSelectAllOnFocus(bool enable);

    TString placeholderText() const;
    void setPlaceholderText(const TString &text);

    Font *font() const;
    void setFont(Font *font);

    Vector4 textColor() const;
    void setTextColor(const Vector4 &color);

    Vector2 iconSize() const;
    void setIconSize(const Vector2 &size);

public: // signals
    void focusIn();
    void focusOut();

    void editingFinished();
    void editingCanceled();

protected:
    void applyStyle() override;
    void iconChanged() override;
    void update(const Vector2 &pos) override;
    bool onMouseDown(int x, int y) override;
    bool onMouseUp(int x, int y) override;
    void onTextInput(const TString &text) override;

    void boundChanged(const Vector2 &size) override;
    void composeComponent() override;

    void recalcCursor(bool ensureCursorVisible = true);

    static void fontUpdated(int state, void *ptr);
    static void materialUpdated(int state, void *ptr);

    float cursorAt(int position) const;

private:
    bool hasSelection() const;
    int32_t cursorPositionAt(float x) const;
    void setCursorPosition(int32_t position, bool selecting);
    void replaceText(const std::u32string &text, int32_t cursorPosition);
    float textOffset() const;
    float horizontalAlignmentOffset() const;

    void draw() override;

private:
    TString m_text;
    TString m_placeholderText;

    Vector4 m_textColor;
    Vector4 m_selectionColor;

    Matrix4 m_cursorTransform;

    MaterialInstance *m_cursorMaterial;
    MaterialInstance *m_selectionMaterial;
    MaterialInstance *m_fontMaterial;
    MaterialInstance *m_iconMaterial;

    Font *m_font;

    Mesh *m_textMesh;
    Mesh *m_iconMesh;

    Vector2 m_iconSize;

    int32_t m_cursorPosition;
    int32_t m_selectionAnchor;
    int32_t m_fontSize;
    int m_alignment;

    float m_textScroll;
    float m_cursorBlinkRate;
    float m_cursorBlinkCurrent;
    float m_cursorRepeatHold;

    bool m_hovered;
    bool m_focused;
    bool m_cursorVisible;
    bool m_mouseSelecting;
    bool m_selectAllOnFocus;

    bool m_textDirty;
    bool m_dirtyIcon;

};

#endif // LINEEDIT_H
