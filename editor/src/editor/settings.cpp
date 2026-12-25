#include "settings.h"

#include <QByteArray>
#include <QDataStream>
#include <QGuiApplication>
#include <QIODevice>
#include <QMetaType>
#include <QRect>
#include <QSettings>
#include <QScreen>
#include <QStringList>

#include <file.h>
#include <json.h>
#include <log.h>
#include <standardpaths.h>
#include <url.h>

#define EDITOR_NAME "WorldEditor"

namespace {
    const TString gType("type");
    const TString gValue("value");

    TString settingsDirectoryPath() {
        const TString directory = StandardPaths::appendOrganizationAndApp(
                    StandardPaths::writableLocation(StandardPaths::ConfigLocation),
                    COMPANY_NAME,
                    EDITOR_NAME);
        return directory;
    }

    TString settingsFilePath() {
        return settingsDirectoryPath() + "/settings.json";
    }

    TString projectSettingsFilePath(const TString &projectId) {
        if(projectId.isEmpty()) {
            return TString();
        }
        return settingsDirectoryPath() + "/" + projectId + ".json";
    }

    QString toQString(const TString &value) {
        return QString::fromUtf8(value.data(), value.length());
    }

    TString toTString(const QString &value) {
        QByteArray utf8 = value.toUtf8();
        return TString(std::string(utf8.constData(), utf8.size()));
    }

    TString escapeJsonText(const TString &value) {
        static const char hex[] = "0123456789abcdef";
        TString result;
        for(char character : value.toStdString()) {
            const uint8_t c = static_cast<uint8_t>(character);
            if(c == '"' || c == '\\' || c < 0x20) {
                result += "\\u00";
                result += hex[c >> 4];
                result += hex[c & 0x0F];
            } else {
                result += character;
            }
        }
        return result;
    }

    TString decodeJsonText(const TString &value) {
        const QString source = toQString(value);
        QString result;
        for(int i = 0; i < source.size(); ++i) {
            const QChar character = source.at(i);
            if(character != '\\' || i + 1 >= source.size()) {
                result += character;
                continue;
            }

            if(source.at(i + 1) == 'u' && i + 5 < source.size()) {
                bool ok = false;
                const ushort codepoint = source.mid(i + 2, 4).toUShort(&ok, 16);
                if(ok && (codepoint < 0xD800 || codepoint > 0xDFFF)) {
                    result += QChar(codepoint);
                    i += 5;
                    continue;
                }
            }
            result += character;
        }
        return toTString(result);
    }

    Variant transformJsonStrings(const Variant &source, bool encode) {
        if(source.type() == MetaType::STRING) {
            return encode ? Variant(escapeJsonText(source.toString())) :
                            Variant(decodeJsonText(source.toString()));
        }
        if(source.type() == MetaType::VARIANTLIST) {
            VariantList list;
            for(const Variant &entry : source.toList()) {
                list.push_back(transformJsonStrings(entry, encode));
            }
            return list;
        }
        if(source.type() == MetaType::VARIANTMAP) {
            VariantMap map;
            for(const auto &entry : source.toMap()) {
                const TString key = encode ? escapeJsonText(entry.first) :
                                             decodeJsonText(entry.first);
                map[key] = transformJsonStrings(entry.second, encode);
            }
            return map;
        }
        return source;
    }

    bool encodeValue(const QVariant &value, Variant &encoded) {
        TString type;
        Variant payload;

        switch(value.typeId()) {
            case QMetaType::QByteArray: {
                type = "byteArray";
                const QByteArray bytes = value.toByteArray();
                ByteArray data;
                data.reserve(bytes.size());
                for(char byte : bytes) {
                    data.push_back(static_cast<uint8_t>(byte));
                }
                payload = TString::fromByteArray(data);
            } break;
            case QMetaType::QString:
                type = "string";
                payload = toTString(value.toString());
                break;
            case QMetaType::QStringList: {
                type = "stringList";
                VariantList list;
                for(const QString &entry : value.toStringList()) {
                    list.push_back(toTString(entry));
                }
                payload = list;
            } break;
            case QMetaType::Bool:
                type = "bool";
                payload = value.toBool();
                break;
            case QMetaType::Int:
                type = "int";
                payload = value.toInt();
                break;
            case QMetaType::UInt:
                type = "uint";
                payload = toTString(QString::number(value.toUInt()));
                break;
            case QMetaType::LongLong:
                type = "longLong";
                payload = TString::number(value.toLongLong());
                break;
            case QMetaType::ULongLong:
                type = "ulongLong";
                payload = toTString(QString::number(value.toULongLong()));
                break;
            case QMetaType::Double:
                type = "double";
                payload = toTString(QString::number(value.toDouble(), 'g', 17));
                break;
            case QMetaType::QVariantList: {
                type = "list";
                VariantList list;
                for(const QVariant &entry : value.toList()) {
                    Variant item;
                    if(!encodeValue(entry, item)) {
                        return false;
                    }
                    list.push_back(item);
                }
                payload = list;
            } break;
            case QMetaType::QVariantMap: {
                type = "map";
                VariantMap map;
                const QVariantMap source = value.toMap();
                for(auto it = source.cbegin(); it != source.cend(); ++it) {
                    Variant item;
                    if(!encodeValue(it.value(), item)) {
                        return false;
                    }
                    map[toTString(it.key())] = item;
                }
                payload = map;
            } break;
            default:
                return false;
        }

        VariantMap result;
        result[gType] = type;
        result[gValue] = payload;
        encoded = result;
        return true;
    }

    bool decodeValue(const Variant &encoded, QVariant &value) {
        const VariantMap object = encoded.toMap();
        auto type = object.find(gType);
        auto payload = object.find(gValue);
        if(type == object.end() || payload == object.end()) {
            return false;
        }

        const TString typeName = type->second.toString();
        if(typeName == "byteArray") {
            ByteArray data = payload->second.toString().toByteArray();
            QByteArray bytes;
            bytes.reserve(data.size());
            for(uint8_t byte : data) {
                bytes.push_back(static_cast<char>(byte));
            }
            value = bytes;
        } else if(typeName == "string") {
            value = toQString(payload->second.toString());
        } else if(typeName == "stringList") {
            QStringList list;
            for(const Variant &entry : payload->second.toList()) {
                list.push_back(toQString(entry.toString()));
            }
            value = list;
        } else if(typeName == "bool") {
            value = payload->second.toBool();
        } else if(typeName == "int") {
            value = payload->second.toInt();
        } else if(typeName == "uint") {
            bool ok = false;
            const uint result = toQString(payload->second.toString()).toUInt(&ok);
            if(!ok) {
                return false;
            }
            value = result;
        } else if(typeName == "longLong") {
            bool ok = false;
            const qlonglong result = toQString(payload->second.toString()).toLongLong(&ok);
            if(!ok) {
                return false;
            }
            value = result;
        } else if(typeName == "ulongLong") {
            bool ok = false;
            const qulonglong result = toQString(payload->second.toString()).toULongLong(&ok);
            if(!ok) {
                return false;
            }
            value = result;
        } else if(typeName == "double") {
            bool ok = false;
            const double result = toQString(payload->second.toString()).toDouble(&ok);
            if(!ok) {
                return false;
            }
            value = result;
        } else if(typeName == "list") {
            QVariantList list;
            for(const Variant &entry : payload->second.toList()) {
                QVariant item;
                if(!decodeValue(entry, item)) {
                    return false;
                }
                list.push_back(item);
            }
            value = list;
        } else if(typeName == "map") {
            QVariantMap map;
            for(const auto &entry : payload->second.toMap()) {
                QVariant item;
                if(!decodeValue(entry.second, item)) {
                    return false;
                }
                map[toQString(entry.first)] = item;
            }
            value = map;
        } else {
            return false;
        }

        return true;
    }

    bool encodeNextValue(const Variant &source, Variant &encoded) {
        TString type;
        Variant payload;

        switch(source.type()) {
            case MetaType::INVALID:
                return false;
            case MetaType::BOOLEAN:
                type = "bool";
                payload = source.toBool();
                break;
            case MetaType::INTEGER:
                type = "int";
                payload = source.toInt();
                break;
            case MetaType::FLOAT: {
                type = "double";
                payload = toTString(QString::number(source.toFloat(), 'g', 9));
            } break;
            case MetaType::STRING:
                type = "string";
                payload = source.toString();
                break;
            case MetaType::VARIANTLIST: {
                type = "list";
                VariantList list;
                for(const Variant &entry : source.toList()) {
                    Variant item;
                    if(!encodeNextValue(entry, item)) {
                        return false;
                    }
                    list.push_back(item);
                }
                payload = list;
            } break;
            case MetaType::VARIANTMAP: {
                type = "map";
                VariantMap map;
                for(const auto &entry : source.toMap()) {
                    Variant item;
                    if(!encodeNextValue(entry.second, item)) {
                        return false;
                    }
                    map[entry.first] = item;
                }
                payload = map;
            } break;
            case MetaType::BYTEARRAY:
                type = "byteArray";
                payload = TString::fromByteArray(source.toByteArray());
                break;
            default:
                return false;
        }

        VariantMap result;
        result[gType] = type;
        result[gValue] = payload;
        encoded = result;
        return true;
    }

    bool decodeNextValue(const Variant &encoded, Variant &value) {
        const VariantMap object = encoded.toMap();
        auto type = object.find(gType);
        auto payload = object.find(gValue);
        if(type == object.end() || payload == object.end()) {
            return false;
        }

        const TString typeName = type->second.toString();
        if(typeName == "byteArray") {
            value = payload->second.toString().toByteArray();
        } else if(typeName == "string") {
            value = payload->second.toString();
        } else if(typeName == "stringList") {
            VariantList list;
            for(const Variant &entry : payload->second.toList()) {
                list.push_back(Variant(entry.toString()));
            }
            value = list;
        } else if(typeName == "bool") {
            value = payload->second.toBool();
        } else if(typeName == "int" || typeName == "uint" ||
                  typeName == "longLong" || typeName == "ulongLong") {
            value = payload->second.toInt();
        } else if(typeName == "double") {
            value = payload->second.toString().toFloat();
        } else if(typeName == "list") {
            VariantList list;
            for(const Variant &entry : payload->second.toList()) {
                Variant item;
                if(!decodeNextValue(entry, item)) {
                    return false;
                }
                list.push_back(item);
            }
            value = list;
        } else if(typeName == "map") {
            VariantMap map;
            for(const auto &entry : payload->second.toMap()) {
                Variant item;
                if(!decodeNextValue(entry.second, item)) {
                    return false;
                }
                map[entry.first] = item;
            }
            value = map;
        } else if(typeName == "windowGeometry") {
            value = payload->second;
        } else {
            return false;
        }
        return true;
    }

    enum class SettingsFileState {
        Missing,
        Loaded,
        Error
    };

    SettingsFileState readSettingsFile(VariantMap &settings) {
        const TString path = settingsFilePath();
        if(!File::exists(path)) {
            settings.clear();
            return SettingsFileState::Missing;
        }

        File file(path);
        if(!file.open(File::Read)) {
            aWarning() << "Unable to read settings file:" << path.toStdString();
            return SettingsFileState::Error;
        }

        const Variant parsed = Json::load(TString(file.readAll()));
        if(parsed.type() != MetaType::VARIANTMAP) {
            aWarning() << "Unable to parse settings file:" << path.toStdString();
            return SettingsFileState::Error;
        }
        settings = transformJsonStrings(parsed, false).toMap();
        return SettingsFileState::Loaded;
    }

    bool writeJsonFile(const TString &path, const Variant &value, const char *description) {
        if(!value.isValid()) {
            aWarning() << "Unable to serialize invalid" << description << "data.";
            return false;
        }
        const TString directory = Url(path).absoluteDir();
        if(!File::isDir(directory) && !File::mkPath(directory)) {
            aWarning() << "Unable to create" << description << "directory:" << directory.toStdString();
            return false;
        }

        File file(path);
        if(!file.open(File::Write)) {
            aWarning() << "Unable to write" << description << "file:" << path.toStdString();
            return false;
        }
        const Variant encoded = transformJsonStrings(value, true);
        const TString serialized = Json::save(encoded, 0);
        if(file.write(serialized) != serialized.length()) {
            aWarning() << "Unable to save" << description << "file:" << path.toStdString();
            return false;
        }
        return true;
    }

    bool writeSettingsFile(const VariantMap &settings) {
        return writeJsonFile(settingsFilePath(), Variant(settings), "settings");
    }

    bool writeProjectSettingsFile(const TString &projectId, const Variant &value) {
        const TString path = projectSettingsFilePath(projectId);
        if(path.isEmpty()) {
            aWarning() << "Unable to save project settings for invalid project ID:"
                       << projectId.toStdString();
            return false;
        }
        return writeJsonFile(path, value, "project settings");
    }

    Variant readProjectSettingsFile(const TString &path, bool &exists) {
        exists = File::exists(path);
        if(!exists) {
            return Variant();
        }
        File file(path);
        if(!file.open(File::Read)) {
            aWarning() << "Unable to read project settings file:" << path.toStdString();
            return Variant();
        }
        const Variant parsed = Json::load(TString(file.readAll()));
        const Variant value = transformJsonStrings(parsed, false);
        if(value.type() != MetaType::VARIANTLIST && value.type() != MetaType::VARIANTMAP) {
            aWarning() << "Unable to parse project settings file:" << path.toStdString();
            return Variant();
        }
        return value;
    }

    bool decodeQtWindowGeometry(const QByteArray &data, Settings::WindowGeometry &geometry) {
        if(data.size() < static_cast<int>(sizeof(quint32))) {
            return false;
        }

        QDataStream stream(data);
        stream.setVersion(QDataStream::Qt_4_0);

        quint32 magic = 0;
        quint16 majorVersion = 0;
        quint16 minorVersion = 0;
        stream >> magic >> majorVersion >> minorVersion;
        if(magic != 0x1D9D0CB || majorVersion < 1 || majorVersion > 3) {
            return false;
        }
        A_UNUSED(minorVersion);

        QRect frameGeometry;
        QRect normalGeometry;
        qint32 screenNumber = -1;
        quint8 maximized = 0;
        quint8 fullScreen = 0;
        qint32 screenWidth = 0;
        QRect savedGeometry;

        stream >> frameGeometry
               >> normalGeometry
               >> screenNumber
               >> maximized
               >> fullScreen;
        if(majorVersion > 1) {
            stream >> screenWidth;
        }
        if(majorVersion > 2) {
            stream >> savedGeometry;
        }
        if(stream.status() != QDataStream::Ok) {
            return false;
        }

        QRect restoredGeometry = (maximized || fullScreen || majorVersion <= 2) ?
                    normalGeometry : savedGeometry;
        if(!restoredGeometry.isValid() && frameGeometry.isValid()) {
            restoredGeometry = frameGeometry;
        }
        if(!restoredGeometry.isValid()) {
            return false;
        }

        geometry.x = restoredGeometry.x();
        geometry.y = restoredGeometry.y();
        geometry.width = restoredGeometry.width();
        geometry.height = restoredGeometry.height();
        geometry.maximized = maximized != 0;
        geometry.fullScreen = fullScreen != 0;
        return true;
    }

    Variant encodeWindowGeometryRecord(const Settings::WindowGeometry &geometry) {
        VariantMap data;
        data["x"] = geometry.x;
        data["y"] = geometry.y;
        data["width"] = geometry.width;
        data["height"] = geometry.height;
        data["maximized"] = geometry.maximized;
        data["fullScreen"] = geometry.fullScreen;

        VariantMap record;
        record[gType] = "windowGeometry";
        record[gValue] = data;
        return record;
    }

    bool decodeWindowGeometryRecord(const Variant &record, Settings::WindowGeometry &geometry) {
        const VariantMap object = record.toMap();
        auto type = object.find(gType);
        auto payload = object.find(gValue);
        if(type == object.end() || type->second.toString() != "windowGeometry" ||
           payload == object.end() || payload->second.type() != MetaType::VARIANTMAP) {
            return false;
        }

        const VariantMap data = payload->second.toMap();
        auto x = data.find("x");
        auto y = data.find("y");
        auto width = data.find("width");
        auto height = data.find("height");
        auto maximized = data.find("maximized");
        auto fullScreen = data.find("fullScreen");
        if(x == data.end() || x->second.type() != MetaType::INTEGER ||
           y == data.end() || y->second.type() != MetaType::INTEGER ||
           width == data.end() || width->second.type() != MetaType::INTEGER ||
           height == data.end() || height->second.type() != MetaType::INTEGER ||
           maximized == data.end() || maximized->second.type() != MetaType::BOOLEAN ||
           fullScreen == data.end() || fullScreen->second.type() != MetaType::BOOLEAN) {
            return false;
        }

        geometry.x = x->second.toInt();
        geometry.y = y->second.toInt();
        geometry.width = width->second.toInt();
        geometry.height = height->second.toInt();
        geometry.maximized = maximized->second.toBool();
        geometry.fullScreen = fullScreen->second.toBool();
        return geometry.width > 0 && geometry.height > 0;
    }

    QByteArray encodeQtWindowGeometry(const Settings::WindowGeometry &geometry) {
        QByteArray data;
        QDataStream stream(&data, QIODevice::WriteOnly);
        stream.setVersion(QDataStream::Qt_4_0);

        const quint32 magic = 0x1D9D0CB;
        const quint16 majorVersion = 3;
        const quint16 minorVersion = 0;
        const QRect rect(geometry.x, geometry.y, geometry.width, geometry.height);
        const qint32 screenNumber = 0;
        const quint8 maximized = geometry.maximized ? 1 : 0;
        const quint8 fullScreen = geometry.fullScreen ? 1 : 0;
        const QScreen *primaryScreen = QGuiApplication::instance() ?
                    QGuiApplication::primaryScreen() : nullptr;
        const qint32 screenWidth = primaryScreen ? primaryScreen->geometry().width() : 0;

        stream << magic
               << majorVersion
               << minorVersion
               << rect
               << rect
               << screenNumber
               << maximized
               << fullScreen
               << screenWidth
               << rect;
        return stream.status() == QDataStream::Ok ? data : QByteArray();
    }

    bool encodeSettingValue(const QString &key, const QVariant &value, Variant &encoded) {
        if(key == "main.geometry" && value.typeId() == QMetaType::QByteArray) {
            Settings::WindowGeometry geometry;
            if(decodeQtWindowGeometry(value.toByteArray(), geometry)) {
                encoded = encodeWindowGeometryRecord(geometry);
                return true;
            }
        }
        return encodeValue(value, encoded);
    }

    bool migrateQSettings(VariantMap &settings) {
        QSettings legacy(COMPANY_NAME, EDITOR_NAME);
        for(const QString &key : legacy.allKeys()) {
            const QVariant value = legacy.value(key);
            const TString projectId = toTString(key);
            const TString projectPath = projectSettingsFilePath(projectId);
            if(!projectPath.isEmpty() && value.typeId() == QMetaType::QString) {
                const Variant projectData = Json::load(toTString(value.toString()));
                if(projectData.type() == MetaType::VARIANTLIST ||
                   projectData.type() == MetaType::VARIANTMAP) {
                    if(!File::exists(projectPath) &&
                       !writeProjectSettingsFile(projectId, projectData)) {
                        return false;
                    }
                    continue;
                }
            }

            Variant encoded;
            if(!encodeSettingValue(key, value, encoded)) {
                aWarning() << "Unsupported legacy setting value type for key:" << key.toStdString();
                return false;
            }
            settings[toTString(key)] = encoded;
        }

        if(legacy.status() != QSettings::NoError) {
            aWarning() << "Unable to read legacy QSettings values.";
            return false;
        }
        return writeSettingsFile(settings);
    }

    void removeStoredProjectValue(const TString &projectId) {
        VariantMap settings;
        if(readSettingsFile(settings) != SettingsFileState::Loaded) {
            return;
        }
        if(settings.erase(projectId) > 0) {
            writeSettingsFile(settings);
        }
    }
}

QVariant Settings::qtValue(const QString &key, const QVariant &defaultValue) {
    VariantMap data;
    SettingsFileState fileState = readSettingsFile(data);
    if(fileState == SettingsFileState::Missing) {
        if(!migrateQSettings(data)) {
            QSettings legacy(COMPANY_NAME, EDITOR_NAME);
            const QVariant value = legacy.value(key);
            if(legacy.status() != QSettings::NoError) {
                aWarning() << "Unable to read legacy QSettings value:" << key.toStdString();
            }
            return value.isValid() ? value : defaultValue;
        }
    } else if(fileState == SettingsFileState::Error) {
        return defaultValue;
    }

    auto it = data.find(toTString(key));
    if(it != data.end()) {
        const VariantMap encoded = it->second.toMap();
        auto type = encoded.find(gType);
        if(type != encoded.end() && type->second.toString() == "deleted") {
            return defaultValue;
        }

        WindowGeometry geometry;
        if(decodeWindowGeometryRecord(it->second, geometry)) {
            const QByteArray qtGeometry = encodeQtWindowGeometry(geometry);
            if(!qtGeometry.isEmpty()) {
                return qtGeometry;
            }
            aWarning() << "Unable to encode Qt window geometry setting:" << key.toStdString();
            return defaultValue;
        }

        QVariant value;
        if(decodeValue(it->second, value)) {
            return value.isValid() ? value : defaultValue;
        }
        aWarning() << "Unable to decode setting:" << key.toStdString();
    }

    return defaultValue;
}

void Settings::setQtValue(const QString &key, const QVariant &value) {
    VariantMap data;
    const SettingsFileState fileState = readSettingsFile(data);
    if(fileState == SettingsFileState::Error) {
        return;
    }
    if(fileState == SettingsFileState::Missing && !migrateQSettings(data)) {
        return;
    }

    const TString settingKey = toTString(key);
    if(!value.isValid()) {
        VariantMap encoded;
        encoded[gType] = "deleted";
        data[settingKey] = encoded;
    } else {
        Variant encoded;
        if(!encodeSettingValue(key, value, encoded)) {
            aWarning() << "Unsupported setting value type for key:" << key.toStdString();
            return;
        }
        data[settingKey] = encoded;
    }
    writeSettingsFile(data);
}

Variant Settings::value(const TString &key, const Variant &defaultValue) {
    VariantMap data;
    const SettingsFileState fileState = readSettingsFile(data);
    if(fileState == SettingsFileState::Missing) {
        if(!migrateQSettings(data)) {
            return defaultValue;
        }
    } else if(fileState == SettingsFileState::Error) {
        return defaultValue;
    }

    auto it = data.find(key);
    if(it != data.end()) {
        const VariantMap encoded = it->second.toMap();
        auto type = encoded.find(gType);
        if(type != encoded.end() && type->second.toString() == "deleted") {
            return defaultValue;
        }

        Variant value;
        if(decodeNextValue(it->second, value)) {
            return value;
        }
        aWarning() << "Unable to decode setting:" << key.toStdString();
    }

    return defaultValue;
}

void Settings::setValue(const TString &key, const Variant &value) {
    VariantMap data;
    const SettingsFileState fileState = readSettingsFile(data);
    if(fileState == SettingsFileState::Error) {
        return;
    }
    if(fileState == SettingsFileState::Missing && !migrateQSettings(data)) {
        return;
    }

    if(!value.isValid()) {
        VariantMap encoded;
        encoded[gType] = "deleted";
        data[key] = encoded;
    } else {
        Variant encoded;
        if(!encodeNextValue(value, encoded)) {
            aWarning() << "Unsupported Next setting value type for key:" << key.toStdString();
            return;
        }
        data[key] = encoded;
    }
    writeSettingsFile(data);
}

void Settings::setWindowGeometry(const TString &key, const WindowGeometry &geometry) {
    if(geometry.width <= 0 || geometry.height <= 0) {
        aWarning() << "Unable to save invalid window geometry for key:" << key.toStdString();
        return;
    }

    VariantMap data;
    const SettingsFileState fileState = readSettingsFile(data);
    if(fileState == SettingsFileState::Error) {
        return;
    }
    if(fileState == SettingsFileState::Missing && !migrateQSettings(data)) {
        return;
    }

    data[key] = encodeWindowGeometryRecord(geometry);
    writeSettingsFile(data);
}

bool Settings::windowGeometry(const TString &key, WindowGeometry &geometry) {
    VariantMap data;
    const SettingsFileState fileState = readSettingsFile(data);
    if(fileState == SettingsFileState::Missing) {
        migrateQSettings(data);
    }
    if(fileState == SettingsFileState::Error) {
        return false;
    }

    auto it = data.find(key);
    if(it != data.end() && decodeWindowGeometryRecord(it->second, geometry)) {
        return true;
    }

    const QVariant value = qtValue(toQString(key), QVariant());
    if(value.typeId() != QMetaType::QByteArray) {
        return false;
    }
    if(!decodeQtWindowGeometry(value.toByteArray(), geometry)) {
        aWarning() << "Unable to decode Qt window geometry setting:" << key.toStdString();
        return false;
    }
    setWindowGeometry(key, geometry);
    return true;
}

Variant Settings::projectValue(const TString &projectId) {
    const TString path = projectSettingsFilePath(projectId);
    if(path.isEmpty()) {
        aWarning() << "Unable to read project settings for invalid project ID:"
                   << projectId.toStdString();
        return Variant();
    }

    bool exists = false;
    Variant value = readProjectSettingsFile(path, exists);
    if(exists) {
        return value;
    }

    QVariant legacyValue = qtValue(toQString(projectId), QVariant());
    value = readProjectSettingsFile(path, exists);
    if(exists) {
        return value;
    }
    if(legacyValue.typeId() != QMetaType::QString) {
        QSettings legacy(COMPANY_NAME, EDITOR_NAME);
        legacyValue = legacy.value(toQString(projectId));
        if(legacy.status() != QSettings::NoError) {
            aWarning() << "Unable to read legacy project settings for ID:"
                       << projectId.toStdString();
        }
    }
    if(legacyValue.typeId() != QMetaType::QString) {
        return Variant();
    }

    value = Json::load(toTString(legacyValue.toString()));
    if(value.type() != MetaType::VARIANTLIST && value.type() != MetaType::VARIANTMAP) {
        aWarning() << "Unable to parse legacy project settings for ID:"
                   << projectId.toStdString();
        return Variant();
    }
    if(writeProjectSettingsFile(projectId, value)) {
        removeStoredProjectValue(projectId);
    }
    return value;
}

void Settings::setProjectValue(const TString &projectId, const Variant &value) {
    if(value.type() != MetaType::VARIANTLIST && value.type() != MetaType::VARIANTMAP) {
        aWarning() << "Unable to save project settings with unsupported JSON type for ID:"
                   << projectId.toStdString();
        return;
    }
    if(writeProjectSettingsFile(projectId, value)) {
        removeStoredProjectValue(projectId);
    }
}
