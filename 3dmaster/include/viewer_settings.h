#pragma once
#include <QDir>
#include <QFileInfo>
#include <QSettings>
#include <QStandardPaths>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

namespace viewer_settings {
struct Preferences {
    QString file;
    QString language = QStringLiteral("auto");
    int preset = 0;
    QString error;
};

inline QString packagedIni() {
#ifdef Q_OS_WIN
    HMODULE module = nullptr;
    if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&packagedIni), &module)) {
        wchar_t path[32768];
        const DWORD n = GetModuleFileNameW(module, path, 32768);
        if (n && n < 32768)
            return QFileInfo(QString::fromWCharArray(path, int(n))).dir().filePath("3dmaster.ini");
    }
#endif
    return {};
}

inline int readPreset(const QVariant& value) {
    bool ok = false;
    const int preset = value.toInt(&ok);
    return ok && preset >= 0 && preset <= 2 ? preset : 0;
}

// Only the named settings are migrated, never the package itself. QSettings
// treats [General] as the root group; also accept the old explicit group.
inline Preferences resolve(const QString& file, const QString& oldAppIni, const QString& package) {
    Preferences prefs;
    prefs.file = file;
    const bool migrated = QFileInfo::exists(file);
    const QString source = migrated ? file :
        (QFileInfo::exists(package) ? package : oldAppIni); // original precedence
    if (!source.isEmpty() && QFileInfo::exists(source)) {
        QSettings ini(source, QSettings::IniFormat);
        prefs.preset = readPreset(ini.value("Navigation/Preset", 0));
        prefs.language = ini.value("General/Language", ini.value("Language", "auto")).toString();
        if (ini.status() != QSettings::NoError)
            prefs.error = QStringLiteral("Cannot read settings: ") + source;
    }
    if (!migrated && prefs.error.isEmpty()) {
        if (file.isEmpty() || !QDir().mkpath(QFileInfo(file).absolutePath())) {
            prefs.error = QStringLiteral("Cannot create user settings directory: ") + file;
        } else {
            QSettings ini(file, QSettings::IniFormat);
            ini.setValue("Navigation/Preset", prefs.preset);
            ini.setValue("Language", prefs.language);
            ini.sync();
            if (ini.status() != QSettings::NoError)
                prefs.error = QStringLiteral("Cannot initialize user settings: ") + file;
        }
    }
    return prefs;
}

inline Preferences resolve() {
    const QString base = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
    const QString previous = QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation);
    return resolve(base.isEmpty() ? QString() : QDir(base).filePath("3dmaster/seer/3dmaster.ini"),
                   previous.isEmpty() ? QString() : QDir(previous).filePath("3dmaster.ini"), packagedIni());
}

inline bool savePreset(const QString& file, int preset) {
    if (file.isEmpty() || preset < 0 || preset > 2) return false;
    QSettings ini(file, QSettings::IniFormat);
    ini.setValue("Navigation/Preset", preset);
    ini.sync();
    return ini.status() == QSettings::NoError;
}
} // namespace viewer_settings
