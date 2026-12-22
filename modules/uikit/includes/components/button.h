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
#ifndef BUTTON_H
#define BUTTON_H

#include <abstractbutton.h>

#include <font.h>

class UIKIT_EXPORT Button : public AbstractButton {
    A_OBJECT(Button, AbstractButton, UI)

    A_PROPERTIES(
        A_PROPERTY(TString, text, Button::text, Button::setText),
        A_PROPERTYEX(Font *, font, Button::font, Button::setFont, "editor=Asset"),
        A_PROPERTYEX(int, fontSize, Button::fontSize, Button::setFontSize, "css=font-size"),
        A_PROPERTYEX(Vector4, textColor, Button::textColor, Button::setTextColor, "editor=Color, css=color"),
        A_PROPERTYEX(Vector2, iconSize, Button::iconSize, Button::setIconSize, "css=icon-size"),
        A_PROPERTYEX(int, alignment, Button::alignment, Button::setAlignment, "editor=Alignment, css=text-align")
    )
    A_NOMETHODS()
    A_NOENUMS()

public:
    Button();
    ~Button();

    TString text() const;
    void setText(const TString &text);

    Font *font() const;
    void setFont(Font *font);

    int fontSize() const;
    void setFontSize(int size);

    Vector4 textColor() const;
    void setTextColor(const Vector4 &color);

    Vector2 iconSize() const;
    void setIconSize(const Vector2 &size);

    int alignment() const;
    void setAlignment(int alignment);

    void setIconRotation(float angle);

    float contentWidth() const;
    void setTextOffset(const Vector2 &offset);

    void draw() override;

protected:
    void applyStyle() override;

    void composeComponent() override;
    void iconChanged() override;

    static void fontUpdated(int state, void *ptr);
    static void materialUpdated(int state, void *ptr);

protected:
    TString m_text;

    Vector4 m_textColor;
    Vector2 m_iconSize;
    Vector2 m_textOffset;

    Font *m_font;

    Mesh *m_iconMesh;
    Mesh *m_textMesh;

    MaterialInstance *m_fontMaterial;
    MaterialInstance *m_iconMaterial;

    int32_t m_fontSize;

    float m_rotation;

    bool m_translated;
    bool m_dirtyIcon;
    bool m_dirtyText;
    int m_alignment;

};

#endif // BUTTON_H
