#include "settings.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMetaType>
#include <QSaveFile>
#include <QSettings>
#include <QStringList>

#include <json.h>
#include <log.h>
#include <standardpaths.h>

namespace {
    const TString gType("type");
    const TString gValue("value");

    TString settingsFilePath() {
        TString directory = StandardPaths::appendOrganizationAndApp(
                    StandardPaths::writableLocation(StandardPaths::ConfigLocation),
                    COMPANY_NAME,
                    EDITOR_NAME);
        return directory + "/settings.json";
    }

    QString toQString(const TString &value) {
        return QString::fromUtf8(value.data(), value.length());
    }

    TString toTString(const QString &value) {
        QByteArray utf8 = value.toUtf8();
        return TString(std::string(utf8.constData(), utf8.size()));
    }

    TString encodeText(const TString &value) {
        const std::string &utf8 = value.toStdString();
        const ByteArray bytes(utf8.begin(), utf8.end());
        return TString::fromByteArray(bytes);
    }

    TString decodeText(const TString &value) {
        return TString(value.toByteArray());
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
                payload = encodeText(toTString(value.toString()));
                break;
            case QMetaType::QStringList: {
                type = "stringList";
                VariantList list;
                for(const QString &entry : value.toStringList()) {
                    list.push_back(encodeText(toTString(entry)));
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
                    map[encodeText(toTString(it.key()))] = item;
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
            value = toQString(decodeText(payload->second.toString()));
        } else if(typeName == "stringList") {
            QStringList list;
            for(const Variant &entry : payload->second.toList()) {
                list.push_back(toQString(decodeText(entry.toString())));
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
                map[toQString(decodeText(entry.first))] = item;
            }
            value = map;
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
        const QString path = QString::fromUtf8(settingsFilePath().data());
        QFile file(path);
        if(!file.exists()) {
            settings.clear();
            return SettingsFileState::Missing;
        }
        if(!file.open(QIODevice::ReadOnly)) {
            aWarning() << "Unable to read settings file:" << path.toStdString();
            return SettingsFileState::Error;
        }

        const Variant data = Json::load(TString(file.readAll().toStdString()));
        if(data.type() != MetaType::VARIANTMAP) {
            aWarning() << "Unable to parse settings file:" << path.toStdString();
            return SettingsFileState::Error;
        }
        settings = data.toMap();
        VariantMap decodedSettings;
        for(const auto &entry : settings) {
            decodedSettings[decodeText(entry.first)] = entry.second;
        }
        settings = decodedSettings;
        return SettingsFileState::Loaded;
    }

    bool writeSettingsFile(const VariantMap &settings) {
        const QString path = QString::fromUtf8(settingsFilePath().data());
        const QString directory = QFileInfo(path).absolutePath();
        if(!QDir().mkpath(directory)) {
            aWarning() << "Unable to create settings directory:" << directory.toStdString();
            return false;
        }

        QSaveFile file(path);
        if(!file.open(QIODevice::WriteOnly)) {
            aWarning() << "Unable to write settings file:" << path.toStdString();
            return false;
        }
        VariantMap encodedSettings;
        for(const auto &entry : settings) {
            encodedSettings[encodeText(entry.first)] = entry.second;
        }
        const TString serialized = Json::save(Variant(encodedSettings), 0);
        const QByteArray data(serialized.data(), serialized.length());
        if(file.write(data) != data.size() || !file.commit()) {
            aWarning() << "Unable to save settings file:" << path.toStdString();
            return false;
        }
        return true;
    }

    bool migrateQSettings(VariantMap &settings) {
        QSettings legacy(COMPANY_NAME, EDITOR_NAME);
        for(const QString &key : legacy.allKeys()) {
            Variant encoded;
            if(!encodeValue(legacy.value(key), encoded)) {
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
}

QVariant Settings::qtValue(const QString &key) {
    VariantMap data;
    SettingsFileState fileState = readSettingsFile(data);
    if(fileState == SettingsFileState::Missing) {
        if(!migrateQSettings(data)) {
            QSettings legacy(COMPANY_NAME, EDITOR_NAME);
            const QVariant value = legacy.value(key);
            if(legacy.status() != QSettings::NoError) {
                aWarning() << "Unable to read legacy QSettings value:" << key.toStdString();
            }
            return value;
        }
    } else if(fileState == SettingsFileState::Error) {
        return QVariant();
    }

    auto it = data.find(toTString(key));
    if(it != data.end()) {
        const VariantMap encoded = it->second.toMap();
        auto type = encoded.find(gType);
        if(type != encoded.end() && type->second.toString() == "deleted") {
            return QVariant();
        }

        QVariant value;
        if(decodeValue(it->second, value)) {
            return value;
        }
        aWarning() << "Unable to decode setting:" << key.toStdString();
    }

    return QVariant();
}

QVariant Settings::qtValue(const QString &key, const QVariant &defaultValue) {
    const QVariant value = qtValue(key);
    return value.isValid() ? value : defaultValue;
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
        if(!encodeValue(value, encoded)) {
            aWarning() << "Unsupported setting value type for key:" << key.toStdString();
            return;
        }
        data[settingKey] = encoded;
    }
    writeSettingsFile(data);
}
