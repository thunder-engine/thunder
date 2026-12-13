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
#ifndef SETTINGS_H
#define SETTINGS_H

#include <cstdint>

#include <QString>
#include <QVariant>

#include <editor.h>
#include <variant.h>

class EDITOR_EXPORT Settings {
public:
    struct WindowGeometry {
        int32_t x = 0;
        int32_t y = 0;
        int32_t width = 0;
        int32_t height = 0;
        bool maximized = false;
        bool fullScreen = false;
    };

    static QVariant qtValue(const QString &key);
    static QVariant qtValue(const QString &key, const QVariant &defaultValue);
    static void setQtValue(const QString &key, const QVariant &value);
    /*! Reads and writes JSON state in a file named after the project GUID. */
    static Variant projectValue(const QString &projectId);
    static void setProjectValue(const QString &projectId, const Variant &value);
    static void setQtWindowGeometry(const QString &key, const WindowGeometry &geometry);
    /*! Reads portable geometry or adapts a QWidget::saveGeometry value. */
    static bool qtWindowGeometry(const QString &key, WindowGeometry &geometry);
};

#endif // SETTINGS_H
