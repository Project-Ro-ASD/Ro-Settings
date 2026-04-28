#include "settingsbridge.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QProcessEnvironment>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDBusVariant>
#include <QMap>
#include <QRegularExpression>
#include <QStorageInfo>
#include <QSysInfo>
#include <QStandardPaths>
#include <QThread>
#include <QUrl>

#include <cmath>
#include <pwd.h>
#include <sys/types.h>
#include <unistd.h>

namespace {

struct CommandResult
{
    bool success = false;
    int exitCode = -1;
    QString stdOut;
    QString stdErr;
};

CommandResult runCommand(const QString &command, const QStringList &arguments = {}, int timeoutMs = 800)
{
    if (QStandardPaths::findExecutable(command).isEmpty()) {
        return {};
    }

    QProcess process;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("LC_ALL"), QStringLiteral("C"));
    env.insert(QStringLiteral("LANG"), QStringLiteral("C"));
    process.setProcessEnvironment(env);
    process.start(command, arguments);
    if (!process.waitForStarted(300)) {
        return {};
    }
    if (!process.waitForFinished(timeoutMs)) {
        process.kill();
        process.waitForFinished(200);
        return {};
    }

    CommandResult result;
    result.exitCode = process.exitCode();
    result.stdOut = QString::fromUtf8(process.readAllStandardOutput()).trimmed();
    result.stdErr = QString::fromUtf8(process.readAllStandardError()).trimmed();
    result.success = process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0;
    return result;
}

QString combinedOutput(const CommandResult &result)
{
    if (result.stdOut.isEmpty()) {
        return result.stdErr;
    }
    if (result.stdErr.isEmpty()) {
        return result.stdOut;
    }
    return result.stdOut + QLatin1Char('\n') + result.stdErr;
}

QStringList splitEscapedFields(const QString &line, QChar separator, int maxParts)
{
    QStringList fields;
    QString current;
    bool escaped = false;

    for (const QChar ch : line) {
        if (escaped) {
            current.append(ch);
            escaped = false;
            continue;
        }

        if (ch == QLatin1Char('\\')) {
            escaped = true;
            continue;
        }

        if (ch == separator && (maxParts <= 0 || fields.size() < maxParts - 1)) {
            fields.push_back(current);
            current.clear();
            continue;
        }

        current.append(ch);
    }

    if (escaped) {
        current.append(QLatin1Char('\\'));
    }

    fields.push_back(current);
    return fields;
}

bool containsTextCaseInsensitive(const QString &haystack, const QString &needle)
{
    return haystack.contains(needle, Qt::CaseInsensitive);
}

bool containsAnyCaseInsensitive(const QString &haystack, const QStringList &needles)
{
    for (const QString &needle : needles) {
        if (containsTextCaseInsensitive(haystack, needle)) {
            return true;
        }
    }
    return false;
}

double normalizeRefreshRate(double refreshRate)
{
    double normalized = refreshRate;
    if (normalized > 1000.0) {
        normalized /= 1000.0;
    }
    if (normalized > 1000.0) {
        normalized /= 1000.0;
    }
    return normalized;
}

QString formatRefreshRate(double refreshRate)
{
    const double normalized = normalizeRefreshRate(refreshRate);
    if (normalized <= 0.0) {
        return QStringLiteral("0");
    }

    const double rounded = std::round(normalized);
    if (std::abs(normalized - rounded) < 0.01) {
        return QString::number(static_cast<int>(rounded));
    }

    QString value = QString::number(normalized, 'f', 2);
    while (value.endsWith(QLatin1Char('0'))) {
        value.chop(1);
    }
    if (value.endsWith(QLatin1Char('.'))) {
        value.chop(1);
    }
    return value;
}

QString formatScaleValue(double scale)
{
    QString value = QString::number(scale, 'f', 2);
    while (value.endsWith(QLatin1Char('0'))) {
        value.chop(1);
    }
    if (value.endsWith(QLatin1Char('.'))) {
        value.chop(1);
    }
    if (value.isEmpty()) {
        value = QStringLiteral("1");
    }
    return value;
}

QVariantMap createModeItem(const QString &modeId,
                           const QString &label,
                           const QString &resolution,
                           const QString &refresh,
                           bool current)
{
    return {
        {QStringLiteral("id"), modeId},
        {QStringLiteral("label"), label},
        {QStringLiteral("resolution"), resolution},
        {QStringLiteral("refresh"), refresh},
        {QStringLiteral("current"), current}
    };
}

QString sanitizeModeLabel(QString label)
{
    label = label.trimmed();
    while (!label.isEmpty()) {
        const QChar lastChar = label.at(label.size() - 1);
        if (lastChar == QLatin1Char('*')
            || lastChar == QLatin1Char('!')
            || lastChar == QLatin1Char(',')) {
            label.chop(1);
            continue;
        }
        break;
    }
    return label.trimmed();
}

QString extractResolutionPart(const QString &modeLabel)
{
    const QString label = sanitizeModeLabel(modeLabel);
    const int atIndex = label.indexOf(QLatin1Char('@'));
    if (atIndex <= 0) {
        return QString();
    }
    return label.left(atIndex).trimmed();
}

QString extractRefreshPart(const QString &modeLabel)
{
    const QString label = sanitizeModeLabel(modeLabel);
    const int atIndex = label.indexOf(QLatin1Char('@'));
    if (atIndex <= 0 || atIndex + 1 >= label.size()) {
        return QString();
    }
    return label.mid(atIndex + 1).trimmed();
}

QVariantMap makeDisplayError(const QString &message)
{
    QVariantMap result;
    result.insert(QStringLiteral("success"), false);
    result.insert(QStringLiteral("message"), message);
    return result;
}

QString findExecutable(const QStringList &commands)
{
    for (const QString &command : commands) {
        const QString executable = QStandardPaths::findExecutable(command);
        if (!executable.isEmpty()) {
            return executable;
        }
    }

    return {};
}

QString readCommandOutput(const QString &command, const QStringList &arguments = {}, int timeoutMs = 800)
{
    return runCommand(command, arguments, timeoutMs).stdOut;
}

QString stripEnclosingQuotes(QString value)
{
    value = value.trimmed();
    if (value.size() >= 2) {
        const QChar first = value.front();
        const QChar last = value.back();
        if ((first == QLatin1Char('"') || first == QLatin1Char('\''))
            && first == last) {
            value = value.mid(1, value.size() - 2);
        }
    }
    return value;
}

QVariantMap readOsRelease()
{
    QVariantMap values;

    QFile file(QStringLiteral("/etc/os-release"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return values;
    }

    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
            continue;
        }

        const int separatorIndex = line.indexOf(QLatin1Char('='));
        if (separatorIndex <= 0) {
            continue;
        }

        const QString key = line.left(separatorIndex).trimmed();
        const QString value = stripEnclosingQuotes(line.mid(separatorIndex + 1));
        if (!key.isEmpty()) {
            values.insert(key, value);
        }
    }

    return values;
}

QString formatBytes(quint64 bytes)
{
    static const QStringList units = {
        QStringLiteral("B"),
        QStringLiteral("KB"),
        QStringLiteral("MB"),
        QStringLiteral("GB"),
        QStringLiteral("TB")
    };

    double normalized = static_cast<double>(bytes);
    int unitIndex = 0;
    while (normalized >= 1024.0 && unitIndex < units.size() - 1) {
        normalized /= 1024.0;
        ++unitIndex;
    }

    int decimals = 0;
    if (normalized < 10.0 && unitIndex > 0) {
        decimals = 2;
    } else if (normalized < 100.0 && unitIndex > 0) {
        decimals = 1;
    }

    QString value = QString::number(normalized, 'f', decimals);
    while (value.endsWith(QLatin1Char('0')) && value.contains(QLatin1Char('.'))) {
        value.chop(1);
    }
    if (value.endsWith(QLatin1Char('.'))) {
        value.chop(1);
    }

    return QStringLiteral("%1 %2").arg(value, units.at(unitIndex));
}

quint64 readMemTotalBytes()
{
    QFile file(QStringLiteral("/proc/meminfo"));
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return 0;
    }

    static const QRegularExpression memTotalRegex(
        QStringLiteral(R"(^MemTotal:\s*(\d+)\s*kB$)"),
        QRegularExpression::CaseInsensitiveOption
    );

    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        const QRegularExpressionMatch match = memTotalRegex.match(line);
        if (!match.hasMatch()) {
            continue;
        }

        bool ok = false;
        const quint64 memKb = match.captured(1).toULongLong(&ok);
        if (!ok) {
            return 0;
        }
        return memKb * 1024ULL;
    }

    return 0;
}

QString detectCpuModel()
{
    QFile file(QStringLiteral("/proc/cpuinfo"));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        while (!file.atEnd()) {
            const QString line = QString::fromUtf8(file.readLine()).trimmed();
            if (line.isEmpty()) {
                continue;
            }

            const int separatorIndex = line.indexOf(QLatin1Char(':'));
            if (separatorIndex <= 0) {
                continue;
            }

            const QString key = line.left(separatorIndex).trimmed().toLower();
            if (key == QLatin1String("model name")
                || key == QLatin1String("hardware")
                || key == QLatin1String("processor")) {
                const QString value = line.mid(separatorIndex + 1).trimmed();
                if (!value.isEmpty()) {
                    return value;
                }
            }
        }
    }

    const CommandResult lscpuResult = runCommand(QStringLiteral("lscpu"), {}, 2000);
    if (!lscpuResult.success) {
        return QString();
    }

    const QStringList lines = lscpuResult.stdOut.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        const QString trimmed = line.trimmed();
        if (!trimmed.startsWith(QStringLiteral("Model name:"), Qt::CaseInsensitive)) {
            continue;
        }
        const QString value = trimmed.mid(QStringLiteral("Model name:").size()).trimmed();
        if (!value.isEmpty()) {
            return value;
        }
    }

    return QString();
}

QString detectGpuModel()
{
    const CommandResult lspciResult = runCommand(QStringLiteral("lspci"), {QStringLiteral("-nn")}, 2200);
    if (!lspciResult.success) {
        return QString();
    }

    static const QRegularExpression gpuRegex(
        QStringLiteral(R"(^\s*[0-9A-Fa-f:.]+\s+(?:VGA compatible controller|3D controller|Display controller)(?:\s*\[[^\]]+\])?\s*:\s*(.+)$)")
    );
    static const QRegularExpression revisionRegex(QStringLiteral(R"(\s*\(rev\s+[0-9A-Fa-f]+\)\s*$)"));

    const QStringList lines = lspciResult.stdOut.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString &line : lines) {
        const QRegularExpressionMatch match = gpuRegex.match(line.trimmed());
        if (!match.hasMatch()) {
            continue;
        }

        QString model = match.captured(1).trimmed();
        model.remove(revisionRegex);
        model = model.trimmed();
        if (!model.isEmpty()) {
            return model;
        }
    }

    return QString();
}

QString currentUserName()
{
    const QString envUser = QProcessEnvironment::systemEnvironment().value(QStringLiteral("USER")).trimmed();
    if (!envUser.isEmpty()) {
        return envUser;
    }

    const CommandResult idResult = runCommand(QStringLiteral("id"), {QStringLiteral("-un")}, 800);
    if (idResult.success && !idResult.stdOut.trimmed().isEmpty()) {
        return idResult.stdOut.trimmed();
    }

    return QString();
}

QString currentUserDisplayName()
{
    const passwd *pw = getpwuid(getuid());
    if (!pw || !pw->pw_gecos) {
        return QString();
    }

    QString gecos = QString::fromLocal8Bit(pw->pw_gecos).trimmed();
    const int commaIndex = gecos.indexOf(QLatin1Char(','));
    if (commaIndex >= 0) {
        gecos = gecos.left(commaIndex).trimmed();
    }

    return gecos;
}

QString detectUserAvatarPath(const QString &userName)
{
    QStringList candidates;
    candidates << QDir::homePath() + QStringLiteral("/.face.icon");

    if (!userName.isEmpty()) {
        candidates << QStringLiteral("/var/lib/AccountsService/icons/%1").arg(userName)
                   << QStringLiteral("/usr/share/pixmaps/faces/%1").arg(userName)
                   << QStringLiteral("/usr/share/pixmaps/faces/%1.png").arg(userName);
    }

    for (const QString &candidate : candidates) {
        const QFileInfo info(candidate);
        if (info.exists() && info.isFile()) {
            return info.absoluteFilePath();
        }
    }

    return QString();
}

QVariantMap createReadinessItem(const QString &id,
                               const QString &title,
                               const QStringList &commands,
                               const QString &purpose)
{
    const QString executable = findExecutable(commands);

    return {
        {QStringLiteral("id"), id},
        {QStringLiteral("title"), title},
        {QStringLiteral("purpose"), purpose},
        {QStringLiteral("available"), !executable.isEmpty()},
        {QStringLiteral("command"), executable}
    };
}

int clampPercent(int value)
{
    if (value < 0) {
        return 0;
    }
    if (value > 150) {
        return 150;
    }
    return value;
}

int extractPercentValue(const QString &text, int fallback = 0)
{
    static const QRegularExpression percentRegex(QStringLiteral(R"((\d+)\s*%)"));
    const QRegularExpressionMatch match = percentRegex.match(text);
    if (!match.hasMatch()) {
        return fallback;
    }

    bool ok = false;
    const int parsed = match.captured(1).toInt(&ok);
    return ok ? clampPercent(parsed) : fallback;
}

QString normalizePowerProfileId(const QString &profile)
{
    const QString normalized = profile.trimmed().toLower();
    if (normalized.isEmpty()) {
        return QString();
    }

    if (normalized == QLatin1String("power-saver")
        || normalized == QLatin1String("powersave")
        || normalized == QLatin1String("power_save")
        || normalized == QLatin1String("power save")) {
        return QStringLiteral("power-saver");
    }

    if (normalized == QLatin1String("balanced") || normalized == QLatin1String("balance")) {
        return QStringLiteral("balanced");
    }

    if (normalized == QLatin1String("performance")
        || normalized == QLatin1String("throughput-performance")
        || normalized == QLatin1String("latency-performance")) {
        return QStringLiteral("performance");
    }

    return QString();
}

QString localizedPowerProfileLabel(const QString &profileId)
{
    if (profileId == QLatin1String("power-saver")) {
        return QStringLiteral("Guc Tasarrufu");
    }
    if (profileId == QLatin1String("balanced")) {
        return QStringLiteral("Dengeli");
    }
    if (profileId == QLatin1String("performance")) {
        return QStringLiteral("Performans");
    }
    return profileId;
}

QVariantMap createActionResult(bool success, const QString &message)
{
    QVariantMap result;
    result.insert(QStringLiteral("success"), success);
    result.insert(QStringLiteral("message"), message);
    return result;
}

constexpr auto kKWinService = "org.kde.KWin";
constexpr auto kKWinInputDevicePath = "/org/kde/KWin/InputDevice";
constexpr auto kKWinInputDeviceManagerInterface = "org.kde.KWin.InputDeviceManager";
constexpr auto kDBusPropertiesInterface = "org.freedesktop.DBus.Properties";
constexpr auto kKWinInputDeviceInterface = "org.kde.KWin.InputDevice";

double clampPointerAcceleration(double value)
{
    if (value < -1.0) {
        return -1.0;
    }
    if (value > 1.0) {
        return 1.0;
    }
    return value;
}

QVariantMap createInputActionResult(bool success, const QString &message)
{
    QVariantMap result;
    result.insert(QStringLiteral("success"), success);
    result.insert(QStringLiteral("message"), message);
    return result;
}

bool isKWinServiceAvailable(QString *error)
{
    QDBusConnection connection = QDBusConnection::sessionBus();
    if (!connection.isConnected()) {
        if (error) {
            *error = QStringLiteral("Session D-Bus baglantisi kurulamadi.");
        }
        return false;
    }

    QDBusConnectionInterface *interface = connection.interface();
    if (!interface) {
        if (error) {
            *error = QStringLiteral("Session D-Bus arabirimi bulunamadi.");
        }
        return false;
    }

    QDBusReply<bool> serviceReply = interface->isServiceRegistered(QString::fromLatin1(kKWinService));
    if (!serviceReply.isValid()) {
        if (error) {
            *error = serviceReply.error().message().isEmpty()
                         ? QStringLiteral("KWin servisi sorgulanamadi.")
                         : serviceReply.error().message();
        }
        return false;
    }

    if (!serviceReply.value()) {
        if (error) {
            *error = QStringLiteral("KWin servisi aktif degil.");
        }
        return false;
    }

    return true;
}

QStringList listKWinPointerDevices(QString *error)
{
    QDBusMessage message = QDBusMessage::createMethodCall(
        QString::fromLatin1(kKWinService),
        QString::fromLatin1(kKWinInputDevicePath),
        QString::fromLatin1(kKWinInputDeviceManagerInterface),
        QStringLiteral("ListPointers")
    );

    QDBusReply<QStringList> reply = QDBusConnection::sessionBus().call(message);
    if (!reply.isValid()) {
        if (error) {
            *error = reply.error().message().isEmpty()
                         ? QStringLiteral("KWin cihaz listesi alinamadi.")
                         : reply.error().message();
        }
        return {};
    }

    return reply.value();
}

QVariantMap getKWinInputDeviceProperties(const QString &deviceId, QString *error)
{
    const QString normalizedDeviceId = deviceId.trimmed();
    if (normalizedDeviceId.isEmpty()) {
        if (error) {
            *error = QStringLiteral("Gecersiz cihaz kimligi.");
        }
        return {};
    }

    QDBusMessage message = QDBusMessage::createMethodCall(
        QString::fromLatin1(kKWinService),
        QStringLiteral("%1/%2").arg(QString::fromLatin1(kKWinInputDevicePath), normalizedDeviceId),
        QString::fromLatin1(kDBusPropertiesInterface),
        QStringLiteral("GetAll")
    );
    message << QString::fromLatin1(kKWinInputDeviceInterface);

    QDBusReply<QVariantMap> reply = QDBusConnection::sessionBus().call(message);
    if (!reply.isValid()) {
        if (error) {
            *error = reply.error().message().isEmpty()
                         ? QStringLiteral("KWin cihaz bilgisi alinamadi: %1").arg(normalizedDeviceId)
                         : reply.error().message();
        }
        return {};
    }

    return reply.value();
}

bool setKWinInputDeviceProperty(const QString &deviceId, const QString &propertyName, const QVariant &value, QString *error)
{
    const QString normalizedDeviceId = deviceId.trimmed();
    const QString normalizedProperty = propertyName.trimmed();

    if (normalizedDeviceId.isEmpty() || normalizedProperty.isEmpty()) {
        if (error) {
            *error = QStringLiteral("Cihaz veya ozellik bilgisi gecersiz.");
        }
        return false;
    }

    QDBusMessage message = QDBusMessage::createMethodCall(
        QString::fromLatin1(kKWinService),
        QStringLiteral("%1/%2").arg(QString::fromLatin1(kKWinInputDevicePath), normalizedDeviceId),
        QString::fromLatin1(kDBusPropertiesInterface),
        QStringLiteral("Set")
    );
    message << QString::fromLatin1(kKWinInputDeviceInterface)
            << normalizedProperty
            << QVariant::fromValue(QDBusVariant(value));

    QDBusReply<void> reply = QDBusConnection::sessionBus().call(message);
    if (!reply.isValid()) {
        if (error) {
            *error = reply.error().message().isEmpty()
                         ? QStringLiteral("Ozellik yazimi basarisiz: %1").arg(normalizedProperty)
                         : reply.error().message();
        }
        return false;
    }

    return true;
}

QVariantMap createMouseDeviceItem(const QString &deviceId, const QVariantMap &props)
{
    QVariantMap item;
    item.insert(QStringLiteral("id"), deviceId);
    item.insert(QStringLiteral("name"), props.value(QStringLiteral("name"), deviceId));
    item.insert(QStringLiteral("enabled"), props.value(QStringLiteral("enabled"), true).toBool());
    item.insert(QStringLiteral("touchpad"), props.value(QStringLiteral("touchpad"), false).toBool());
    item.insert(QStringLiteral("supportsPointerAcceleration"),
                props.value(QStringLiteral("supportsPointerAcceleration"), false).toBool());
    item.insert(QStringLiteral("pointerAcceleration"),
                props.value(QStringLiteral("pointerAcceleration"), 0.0).toDouble());
    item.insert(QStringLiteral("supportsPointerAccelerationProfileAdaptive"),
                props.value(QStringLiteral("supportsPointerAccelerationProfileAdaptive"), false).toBool());
    item.insert(QStringLiteral("pointerAccelerationProfileFlat"),
                props.value(QStringLiteral("pointerAccelerationProfileFlat"), false).toBool());
    item.insert(QStringLiteral("pointerAccelerationProfileAdaptive"),
                props.value(QStringLiteral("pointerAccelerationProfileAdaptive"), false).toBool());
    return item;
}

QVariantMap createTouchpadDeviceItem(const QString &deviceId, const QVariantMap &props)
{
    QVariantMap item = createMouseDeviceItem(deviceId, props);
    item.insert(QStringLiteral("supportsDisableEvents"),
                props.value(QStringLiteral("supportsDisableEvents"), false).toBool());
    item.insert(QStringLiteral("supportsTapToClick"), props.contains(QStringLiteral("tapToClick")));
    item.insert(QStringLiteral("tapToClick"), props.value(QStringLiteral("tapToClick"), false).toBool());
    item.insert(QStringLiteral("supportsDisableWhileTyping"),
                props.value(QStringLiteral("supportsDisableWhileTyping"), false).toBool());
    item.insert(QStringLiteral("disableWhileTyping"),
                props.value(QStringLiteral("disableWhileTyping"), false).toBool());
    return item;
}

bool isEnterpriseSecurity(const QString &security)
{
    const QString normalized = security.toUpper();
    return normalized.contains(QStringLiteral("802.1X"))
           || normalized.contains(QStringLiteral("WPA-EAP"))
           || normalized.contains(QStringLiteral("EAP"))
           || normalized.contains(QStringLiteral("ENTERPRISE"));
}

bool isOpenSecurity(const QString &security)
{
    const QString normalized = security.trimmed().toUpper();
    return normalized.isEmpty()
           || normalized == QLatin1String("-")
           || normalized == QLatin1String("--")
           || normalized == QLatin1String("NONE")
           || normalized == QLatin1String("OPEN");
}

} // namespace

SettingsBridge::SettingsBridge(QObject *parent)
    : QObject(parent)
{
}

bool SettingsBridge::openDetailedSettings()
{
    const QStringList commands = {
        QStringLiteral("systemsettings"),
        QStringLiteral("systemsettings6")
    };

    const QString executable = findExecutable(commands);
    if (executable.isEmpty()) {
        return false;
    }

    return QProcess::startDetached(executable, {});
}

QVariantList SettingsBridge::backendReadiness() const
{
    return {
        createReadinessItem(QStringLiteral("network"),
                            QStringLiteral("NetworkManager"),
                            {QStringLiteral("nmcli")},
                            QStringLiteral("Wi-Fi / Ethernet tarama ve baglanti")),
        createReadinessItem(QStringLiteral("bluetooth"),
                            QStringLiteral("BlueZ"),
                            {QStringLiteral("bluetoothctl")},
                            QStringLiteral("Bluetooth tarama, eslestirme ve baglanti")),
        createReadinessItem(QStringLiteral("display"),
                            QStringLiteral("KScreen"),
                            {QStringLiteral("kscreen-doctor")},
                            QStringLiteral("Ekran cozumunurluk, olcek ve Hz degisimleri")),
        createReadinessItem(QStringLiteral("audio"),
                            QStringLiteral("PipeWire / WirePlumber"),
                            {QStringLiteral("wpctl"), QStringLiteral("pactl")},
                            QStringLiteral("Ses seviyesi ve cikis cihazi yonetimi")),
        createReadinessItem(QStringLiteral("power"),
                            QStringLiteral("Power Profiles"),
                            {QStringLiteral("powerprofilesctl"), QStringLiteral("tuned-adm")},
                            QStringLiteral("Guc profili degisimi (tasarruf/dengeli/performans)")),
        createReadinessItem(QStringLiteral("detailedSettings"),
                            QStringLiteral("KDE System Settings"),
                            {QStringLiteral("systemsettings"), QStringLiteral("systemsettings6")},
                            QStringLiteral("Detayli ayarlara gecis"))
    };
}

QVariantMap SettingsBridge::systemInfo() const
{
    QVariantMap info;
    const QVariantMap osRelease = readOsRelease();
    const QString osPrettyName = osRelease.value(QStringLiteral("PRETTY_NAME")).toString().trimmed();
    const QString osId = osRelease.value(QStringLiteral("ID")).toString().trimmed();
    const QString osVersionId = osRelease.value(QStringLiteral("VERSION_ID")).toString().trimmed();
    const QString osVariant = osRelease.value(QStringLiteral("VARIANT")).toString().trimmed();
    const QString osName = osRelease.value(QStringLiteral("NAME")).toString().trimmed();

    const QString effectiveOsName = osPrettyName.isEmpty() ? QSysInfo::prettyProductName() : osPrettyName;
    const QString effectiveDistributionVersion =
        osVersionId.isEmpty() ? QSysInfo::productVersion() : osVersionId;

    const QString userName = currentUserName();
    QString userDisplayName = currentUserDisplayName();
    if (userDisplayName.isEmpty()) {
        userDisplayName = userName;
    }

    const QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    const QString sessionType = env.value(QStringLiteral("XDG_SESSION_TYPE"));
    const QString desktopSession = env.value(QStringLiteral("XDG_CURRENT_DESKTOP"));

    const QString avatarPath = detectUserAvatarPath(userName);

    const QString cpuModel = detectCpuModel();
    const quint64 memTotalBytes = readMemTotalBytes();
    const QString gpuModel = detectGpuModel();

    const QStorageInfo rootStorage = QStorageInfo::root();
    const bool rootStorageReady = rootStorage.isValid() && rootStorage.isReady();
    const quint64 storageTotalBytes = rootStorageReady ? static_cast<quint64>(rootStorage.bytesTotal()) : 0ULL;
    const quint64 storageAvailableBytes =
        rootStorageReady ? static_cast<quint64>(rootStorage.bytesAvailable()) : 0ULL;
    const quint64 storageUsedBytes =
        storageTotalBytes >= storageAvailableBytes ? (storageTotalBytes - storageAvailableBytes) : 0ULL;

    info.insert(QStringLiteral("machineName"), QSysInfo::machineHostName());
    info.insert(QStringLiteral("osName"), effectiveOsName);
    info.insert(QStringLiteral("distributionName"), osName);
    info.insert(QStringLiteral("distributionId"), osId);
    info.insert(QStringLiteral("distributionVersion"), effectiveDistributionVersion);
    info.insert(QStringLiteral("roAsdVersion"), effectiveDistributionVersion);
    info.insert(QStringLiteral("distributionVariant"), osVariant);
    info.insert(QStringLiteral("architecture"), QSysInfo::currentCpuArchitecture());
    info.insert(QStringLiteral("kernelVersion"), QSysInfo::kernelVersion());
    info.insert(QStringLiteral("kernelType"), QSysInfo::kernelType());
    info.insert(QStringLiteral("sessionType"), sessionType);
    info.insert(QStringLiteral("desktopSession"), desktopSession);
    info.insert(QStringLiteral("userName"), userName);
    info.insert(QStringLiteral("userDisplayName"), userDisplayName);
    info.insert(QStringLiteral("userAvatarPath"), avatarPath);
    info.insert(QStringLiteral("userAvatarUrl"),
                avatarPath.isEmpty() ? QString() : QUrl::fromLocalFile(avatarPath).toString());
    info.insert(QStringLiteral("cpuModel"), cpuModel.isEmpty() ? QStringLiteral("Bilinmiyor") : cpuModel);
    info.insert(QStringLiteral("cpuThreadCount"), qMax(1, QThread::idealThreadCount()));
    info.insert(QStringLiteral("memoryTotalBytes"), static_cast<qulonglong>(memTotalBytes));
    info.insert(QStringLiteral("memoryTotal"), memTotalBytes > 0 ? formatBytes(memTotalBytes) : QStringLiteral("Bilinmiyor"));
    info.insert(QStringLiteral("gpuModel"), gpuModel.isEmpty() ? QStringLiteral("Bilinmiyor") : gpuModel);
    info.insert(QStringLiteral("storageRootPath"), rootStorage.rootPath());
    info.insert(QStringLiteral("storageTotalBytes"), static_cast<qulonglong>(storageTotalBytes));
    info.insert(QStringLiteral("storageUsedBytes"), static_cast<qulonglong>(storageUsedBytes));
    info.insert(QStringLiteral("storageAvailableBytes"), static_cast<qulonglong>(storageAvailableBytes));
    info.insert(QStringLiteral("storageTotal"),
                storageTotalBytes > 0 ? formatBytes(storageTotalBytes) : QStringLiteral("Bilinmiyor"));
    info.insert(QStringLiteral("storageUsed"), storageTotalBytes > 0 ? formatBytes(storageUsedBytes) : QStringLiteral("-"));
    info.insert(QStringLiteral("storageAvailable"),
                storageTotalBytes > 0 ? formatBytes(storageAvailableBytes) : QStringLiteral("-"));
    info.insert(QStringLiteral("qtVersion"), QString::fromLatin1(qVersion()));

    QString plasmaVersion = readCommandOutput(QStringLiteral("plasmashell"), {QStringLiteral("--version")});
    if (plasmaVersion.isEmpty()) {
        plasmaVersion = QStringLiteral("Bilinmiyor");
    }
    info.insert(QStringLiteral("plasmaVersion"), plasmaVersion);

    return info;
}

QVariantMap SettingsBridge::networkSnapshot() const
{
    QVariantMap snapshot;
    snapshot.insert(QStringLiteral("available"), false);
    snapshot.insert(QStringLiteral("wifiAvailable"), false);
    snapshot.insert(QStringLiteral("wifiRadioEnabled"), true);
    snapshot.insert(QStringLiteral("ethernetConnected"), false);
    snapshot.insert(QStringLiteral("ethernetDevice"), QStringLiteral("-"));
    snapshot.insert(QStringLiteral("wifiNetworks"), QVariantList{});
    snapshot.insert(QStringLiteral("error"), QString());

    if (QStandardPaths::findExecutable(QStringLiteral("nmcli")).isEmpty()) {
        snapshot.insert(QStringLiteral("error"), QStringLiteral("nmcli bulunamadi"));
        return snapshot;
    }

    snapshot.insert(QStringLiteral("available"), true);

    const CommandResult wifiRadioResult = runCommand(
        QStringLiteral("nmcli"),
        {QStringLiteral("-t"), QStringLiteral("radio"), QStringLiteral("wifi")},
        1200
    );
    if (wifiRadioResult.success) {
        const QString wifiRadioState = wifiRadioResult.stdOut.trimmed().toLower();
        const bool wifiEnabled = (wifiRadioState == QLatin1String("enabled")
                                  || wifiRadioState == QLatin1String("on"));
        snapshot.insert(QStringLiteral("wifiRadioEnabled"), wifiEnabled);
        if (!wifiEnabled) {
            snapshot.insert(QStringLiteral("error"), QStringLiteral("Wi-Fi su an kapali."));
        }
    }

    const CommandResult deviceResult = runCommand(
        QStringLiteral("nmcli"),
        {QStringLiteral("-t"), QStringLiteral("-f"), QStringLiteral("DEVICE,TYPE,STATE"), QStringLiteral("device"), QStringLiteral("status")},
        1500
    );

    if (deviceResult.success) {
        const QStringList lines = deviceResult.stdOut.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        for (const QString &line : lines) {
            const QStringList parts = line.split(QLatin1Char(':'), Qt::KeepEmptyParts);
            if (parts.size() < 3) {
                continue;
            }

            const QString device = parts.at(0).trimmed();
            const QString type = parts.at(1).trimmed();
            const QString state = parts.at(2).trimmed();

            if (type == QLatin1String("wifi")) {
                snapshot.insert(QStringLiteral("wifiAvailable"), true);
            }

            if (type == QLatin1String("ethernet") && state.startsWith(QLatin1String("connected"))) {
                snapshot.insert(QStringLiteral("ethernetConnected"), true);
                snapshot.insert(QStringLiteral("ethernetDevice"), device);
            }
        }
    }

    // Trigger a scan before listing for fresher results.
    runCommand(
        QStringLiteral("nmcli"),
        {
            QStringLiteral("--wait"),
            QStringLiteral("8"),
            QStringLiteral("device"),
            QStringLiteral("wifi"),
            QStringLiteral("rescan")
        },
        9000
    );

    const CommandResult wifiResult = runCommand(
        QStringLiteral("nmcli"),
        {
            QStringLiteral("-t"),
            QStringLiteral("-e"),
            QStringLiteral("yes"),
            QStringLiteral("-f"),
            QStringLiteral("IN-USE,SSID,SIGNAL,SECURITY"),
            QStringLiteral("device"),
            QStringLiteral("wifi"),
            QStringLiteral("list"),
            QStringLiteral("--rescan"),
            QStringLiteral("no")
        },
        4000
    );

    QVariantList wifiNetworks;
    if (wifiResult.success) {
        const QStringList lines = wifiResult.stdOut.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        for (const QString &line : lines) {
            const QString trimmed = line.trimmed();
            if (trimmed.isEmpty()) {
                continue;
            }

            const QStringList fields = splitEscapedFields(trimmed, QLatin1Char(':'), 4);
            if (fields.size() < 4) {
                continue;
            }

            const QString inUse = fields.at(0).trimmed();
            const QString ssidRaw = fields.at(1);
            const QString signalRaw = fields.at(2).trimmed();
            const QString securityRaw = fields.at(3).trimmed();

            QVariantMap network;
            network.insert(QStringLiteral("active"), inUse == QLatin1String("*"));
            network.insert(QStringLiteral("ssid"),
                           ssidRaw.isEmpty() ? QStringLiteral("<Gizli Ag>") : ssidRaw);
            network.insert(QStringLiteral("signal"), signalRaw.toInt());
            network.insert(QStringLiteral("security"),
                           securityRaw.isEmpty() ? QStringLiteral("-") : securityRaw);
            wifiNetworks.push_back(network);
        }
    } else {
        snapshot.insert(QStringLiteral("error"),
                        wifiResult.stdErr.isEmpty()
                        ? QStringLiteral("Wi-Fi listesi alinamadi")
                        : wifiResult.stdErr);
    }

    snapshot.insert(QStringLiteral("wifiNetworks"), wifiNetworks);
    snapshot.insert(QStringLiteral("wifiCount"), wifiNetworks.size());
    return snapshot;
}

QVariantMap SettingsBridge::bluetoothSnapshot(bool triggerScan) const
{
    QVariantMap snapshot;
    snapshot.insert(QStringLiteral("available"), false);
    snapshot.insert(QStringLiteral("powered"), false);
    snapshot.insert(QStringLiteral("discovering"), false);
    snapshot.insert(QStringLiteral("deviceCount"), 0);
    snapshot.insert(QStringLiteral("devices"), QVariantList{});
    snapshot.insert(QStringLiteral("error"), QString());

    if (QStandardPaths::findExecutable(QStringLiteral("bluetoothctl")).isEmpty()) {
        snapshot.insert(QStringLiteral("error"), QStringLiteral("bluetoothctl bulunamadi"));
        return snapshot;
    }

    snapshot.insert(QStringLiteral("available"), true);

    // Ensure controller is on so scanning/listing works in most cases.
    runCommand(QStringLiteral("bluetoothctl"), {QStringLiteral("power"), QStringLiteral("on")}, 2500);

    const CommandResult showResult = runCommand(QStringLiteral("bluetoothctl"), {QStringLiteral("show")}, 2200);
    const QString showOutput = combinedOutput(showResult);

    if (containsTextCaseInsensitive(showOutput, QStringLiteral("No default controller available"))) {
        snapshot.insert(QStringLiteral("error"), QStringLiteral("Varsayilan Bluetooth denetleyicisi bulunamadi."));
        return snapshot;
    }

    const QStringList showLines = showOutput.split(QLatin1Char('\n'));
    for (const QString &line : showLines) {
        const QString trimmed = line.trimmed();
        if (trimmed.startsWith(QStringLiteral("Powered:"), Qt::CaseInsensitive)) {
            const QString value = trimmed.mid(QStringLiteral("Powered:").size()).trimmed().toLower();
            snapshot.insert(QStringLiteral("powered"),
                            value == QLatin1String("yes") || value == QLatin1String("on"));
        } else if (trimmed.startsWith(QStringLiteral("Discovering:"), Qt::CaseInsensitive)) {
            const QString value = trimmed.mid(QStringLiteral("Discovering:").size()).trimmed().toLower();
            snapshot.insert(QStringLiteral("discovering"),
                            value == QLatin1String("yes") || value == QLatin1String("on"));
        }
    }

    if (triggerScan) {
        runCommand(
            QStringLiteral("bluetoothctl"),
            {QStringLiteral("--timeout"), QStringLiteral("7"), QStringLiteral("scan"), QStringLiteral("on")},
            8500
        );
    }

    QMap<QString, QVariantMap> devicesByAddress;
    auto appendDevicesFromOutput = [&devicesByAddress](const QString &output, bool markPairedBySource) {
        const QStringList lines = output.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        static const QRegularExpression deviceRegex(
            QStringLiteral(R"(^\s*Device\s+([0-9A-Fa-f:]{17})\s*(.*)$)")
        );

        for (const QString &line : lines) {
            const QRegularExpressionMatch match = deviceRegex.match(line);
            if (!match.hasMatch()) {
                continue;
            }

            const QString address = match.captured(1).toUpper();
            const QString name = match.captured(2).trimmed();

            QVariantMap device = devicesByAddress.value(address);
            device.insert(QStringLiteral("address"), address);
            if (!name.isEmpty()) {
                device.insert(QStringLiteral("name"), name);
            } else if (!device.contains(QStringLiteral("name"))) {
                device.insert(QStringLiteral("name"), address);
            }
            if (!device.contains(QStringLiteral("paired"))) {
                device.insert(QStringLiteral("paired"), false);
            }
            if (!device.contains(QStringLiteral("connected"))) {
                device.insert(QStringLiteral("connected"), false);
            }
            if (!device.contains(QStringLiteral("trusted"))) {
                device.insert(QStringLiteral("trusted"), false);
            }
            if (!device.contains(QStringLiteral("rssi"))) {
                device.insert(QStringLiteral("rssi"), 0);
            }
            if (markPairedBySource) {
                device.insert(QStringLiteral("paired"), true);
            }
            devicesByAddress.insert(address, device);
        }
    };

    const CommandResult devicesResult = runCommand(QStringLiteral("bluetoothctl"), {QStringLiteral("devices")}, 2500);
    appendDevicesFromOutput(devicesResult.stdOut, false);

    const CommandResult pairedDevicesResult = runCommand(
        QStringLiteral("bluetoothctl"),
        {QStringLiteral("paired-devices")},
        2500
    );
    appendDevicesFromOutput(pairedDevicesResult.stdOut, true);

    QVariantList devices;
    for (auto it = devicesByAddress.begin(); it != devicesByAddress.end(); ++it) {
        QVariantMap device = it.value();
        const QString address = it.key();

        const CommandResult infoResult = runCommand(QStringLiteral("bluetoothctl"), {QStringLiteral("info"), address}, 2500);
        const QStringList infoLines = combinedOutput(infoResult).split(QLatin1Char('\n'));
        for (const QString &line : infoLines) {
            const QString trimmed = line.trimmed();
            if (trimmed.startsWith(QStringLiteral("Name:"), Qt::CaseInsensitive)) {
                const QString name = trimmed.mid(QStringLiteral("Name:").size()).trimmed();
                if (!name.isEmpty()) {
                    device.insert(QStringLiteral("name"), name);
                }
            } else if (trimmed.startsWith(QStringLiteral("Paired:"), Qt::CaseInsensitive)) {
                device.insert(QStringLiteral("paired"),
                              trimmed.mid(QStringLiteral("Paired:").size()).trimmed().toLower() == QLatin1String("yes"));
            } else if (trimmed.startsWith(QStringLiteral("Trusted:"), Qt::CaseInsensitive)) {
                device.insert(QStringLiteral("trusted"),
                              trimmed.mid(QStringLiteral("Trusted:").size()).trimmed().toLower() == QLatin1String("yes"));
            } else if (trimmed.startsWith(QStringLiteral("Connected:"), Qt::CaseInsensitive)) {
                device.insert(QStringLiteral("connected"),
                              trimmed.mid(QStringLiteral("Connected:").size()).trimmed().toLower() == QLatin1String("yes"));
            } else if (trimmed.startsWith(QStringLiteral("RSSI:"), Qt::CaseInsensitive)) {
                device.insert(QStringLiteral("rssi"),
                              trimmed.mid(QStringLiteral("RSSI:").size()).trimmed().toInt());
            }
        }

        devices.push_back(device);
    }

    snapshot.insert(QStringLiteral("devices"), devices);
    snapshot.insert(QStringLiteral("deviceCount"), devices.size());
    return snapshot;
}

QVariantMap SettingsBridge::connectBluetoothDevice(const QString &address, const QString &pin) const
{
    QVariantMap result;
    result.insert(QStringLiteral("success"), false);
    result.insert(QStringLiteral("pinRequired"), false);
    result.insert(QStringLiteral("message"), QStringLiteral("Bluetooth baglantisi kurulamadi."));

    if (QStandardPaths::findExecutable(QStringLiteral("bluetoothctl")).isEmpty()) {
        result.insert(QStringLiteral("message"), QStringLiteral("bluetoothctl bulunamadi."));
        return result;
    }

    const QString normalizedAddress = address.trimmed().toUpper();
    static const QRegularExpression addressRegex(QStringLiteral(R"(^[0-9A-F]{2}(:[0-9A-F]{2}){5}$)"));
    if (!addressRegex.match(normalizedAddress).hasMatch()) {
        result.insert(QStringLiteral("message"), QStringLiteral("Gecersiz Bluetooth adresi."));
        return result;
    }

    runCommand(QStringLiteral("bluetoothctl"), {QStringLiteral("power"), QStringLiteral("on")}, 2500);

    const CommandResult pairResult = runCommand(
        QStringLiteral("bluetoothctl"),
        {QStringLiteral("--timeout"), QStringLiteral("20"), QStringLiteral("pair"), normalizedAddress},
        23000
    );
    const QString pairOutput = combinedOutput(pairResult);
    const bool pairingSucceeded =
        pairResult.success
        || containsAnyCaseInsensitive(pairOutput,
                                      {QStringLiteral("Pairing successful"),
                                       QStringLiteral("Device has been paired"),
                                       QStringLiteral("AlreadyExists"),
                                       QStringLiteral("already paired")});
    const bool pinRequested =
        containsAnyCaseInsensitive(pairOutput,
                                   {QStringLiteral("Enter PIN code"),
                                    QStringLiteral("Request PIN code"),
                                    QStringLiteral("Confirm passkey"),
                                    QStringLiteral("Request passkey"),
                                    QStringLiteral("AuthenticationRequired")});

    if (!pairingSucceeded) {
        if (pinRequested) {
            result.insert(QStringLiteral("pinRequired"), true);
            if (pin.isEmpty()) {
                result.insert(QStringLiteral("message"),
                              QStringLiteral("Bu cihaz PIN/passkey istiyor. PIN girip tekrar dene."));
                return result;
            }

            result.insert(QStringLiteral("message"),
                          QStringLiteral("PIN gerektiren cihaz eslestirmesi bu surumde sinirli destekte."));
            return result;
        }

        const QString failureText = pairOutput.trimmed();
        result.insert(QStringLiteral("message"),
                      failureText.isEmpty()
                          ? QStringLiteral("Bluetooth eslestirmesi basarisiz oldu.")
                          : failureText);
        return result;
    }

    runCommand(QStringLiteral("bluetoothctl"), {QStringLiteral("trust"), normalizedAddress}, 5000);

    const CommandResult connectResult = runCommand(
        QStringLiteral("bluetoothctl"),
        {QStringLiteral("--timeout"), QStringLiteral("20"), QStringLiteral("connect"), normalizedAddress},
        23000
    );

    const CommandResult infoResult = runCommand(
        QStringLiteral("bluetoothctl"),
        {QStringLiteral("info"), normalizedAddress},
        3000
    );

    const QString connectOutput = combinedOutput(connectResult);
    const QString infoOutput = combinedOutput(infoResult);
    const bool connected =
        connectResult.success
        || containsAnyCaseInsensitive(connectOutput,
                                      {QStringLiteral("Connection successful"),
                                       QStringLiteral("Successful connected"),
                                       QStringLiteral("already connected")})
        || containsAnyCaseInsensitive(infoOutput,
                                      {QStringLiteral("Connected: yes"),
                                       QStringLiteral("Connected: true")});

    if (!connected) {
        if (containsAnyCaseInsensitive(connectOutput,
                                       {QStringLiteral("Enter PIN code"),
                                        QStringLiteral("Request PIN code"),
                                        QStringLiteral("Confirm passkey"),
                                        QStringLiteral("Request passkey")})) {
            result.insert(QStringLiteral("pinRequired"), true);
        }

        const QString failureText = connectOutput.trimmed();
        result.insert(QStringLiteral("message"),
                      failureText.isEmpty()
                          ? QStringLiteral("Bluetooth baglantisi basarisiz oldu.")
                          : failureText);
        return result;
    }

    result.insert(QStringLiteral("success"), true);
    result.insert(QStringLiteral("message"),
                  QStringLiteral("Bluetooth cihaza baglanildi: %1").arg(normalizedAddress));
    return result;
}

QVariantMap SettingsBridge::displaySnapshot() const
{
    QVariantMap snapshot;
    snapshot.insert(QStringLiteral("available"), false);
    snapshot.insert(QStringLiteral("outputs"), QVariantList{});
    snapshot.insert(QStringLiteral("outputCount"), 0);
    snapshot.insert(QStringLiteral("error"), QString());

    if (QStandardPaths::findExecutable(QStringLiteral("kscreen-doctor")).isEmpty()) {
        snapshot.insert(QStringLiteral("error"), QStringLiteral("kscreen-doctor bulunamadi"));
        return snapshot;
    }

    snapshot.insert(QStringLiteral("available"), true);

    QVariantList outputs;
    auto finalizeSnapshot = [&snapshot, &outputs]() {
        snapshot.insert(QStringLiteral("outputs"), outputs);
        snapshot.insert(QStringLiteral("outputCount"), outputs.size());
        if (outputs.isEmpty() && snapshot.value(QStringLiteral("error")).toString().isEmpty()) {
            snapshot.insert(QStringLiteral("error"), QStringLiteral("Ekran cikisi bulunamadi."));
        }
    };

    auto addModeFromJson = [](QVariantMap &output,
                              QVariantList &modes,
                              const QString &modeId,
                              const QJsonObject &modeObject,
                              const QString &currentModeId) {
        QString parsedModeId = modeId;
        if (parsedModeId.isEmpty()) {
            const QJsonValue idValue = modeObject.value(QStringLiteral("id"));
            if (idValue.isString()) {
                parsedModeId = idValue.toString();
            } else if (idValue.isDouble()) {
                parsedModeId = QString::number(static_cast<int>(idValue.toDouble()));
            }
        }

        QString modeLabel = sanitizeModeLabel(modeObject.value(QStringLiteral("name")).toString());
        QString resolution = extractResolutionPart(modeLabel);
        QString refresh = extractRefreshPart(modeLabel);

        int width = 0;
        int height = 0;
        const QJsonValue sizeValue = modeObject.value(QStringLiteral("size"));
        if (sizeValue.isObject()) {
            const QJsonObject sizeObject = sizeValue.toObject();
            width = sizeObject.value(QStringLiteral("width")).toInt(0);
            height = sizeObject.value(QStringLiteral("height")).toInt(0);
        } else {
            width = modeObject.value(QStringLiteral("width")).toInt(0);
            height = modeObject.value(QStringLiteral("height")).toInt(0);
        }

        const QJsonValue refreshValue = modeObject.value(QStringLiteral("refreshRate"));
        double refreshRate = refreshValue.isDouble()
                                 ? refreshValue.toDouble()
                                 : modeObject.value(QStringLiteral("refresh")).toDouble(0.0);

        if (resolution.isEmpty() && width > 0 && height > 0) {
            resolution = QStringLiteral("%1x%2").arg(width).arg(height);
        }
        if (refresh.isEmpty() && refreshRate > 0.0) {
            refresh = formatRefreshRate(refreshRate);
        }
        if (modeLabel.isEmpty() && !resolution.isEmpty()) {
            modeLabel = refresh.isEmpty()
                            ? resolution
                            : QStringLiteral("%1@%2").arg(resolution, refresh);
        }

        if (modeLabel.isEmpty()) {
            return;
        }

        const bool current = !currentModeId.isEmpty() && parsedModeId == currentModeId;
        modes.push_back(createModeItem(parsedModeId, modeLabel, resolution, refresh, current));
        if (current) {
            output.insert(QStringLiteral("currentMode"), modeLabel);
            output.insert(QStringLiteral("currentResolution"), resolution);
            output.insert(QStringLiteral("currentRefresh"), refresh);
        }
    };

    auto parseJsonOutputs = [&](const QString &jsonText) -> bool {
        QJsonParseError parseError;
        const QJsonDocument doc = QJsonDocument::fromJson(jsonText.toUtf8(), &parseError);
        if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
            return false;
        }

        const QJsonObject rootObject = doc.object();
        const QJsonValue outputsValue = rootObject.value(QStringLiteral("outputs"));
        if (!outputsValue.isArray()) {
            return false;
        }

        const QJsonArray outputArray = outputsValue.toArray();
        for (const QJsonValue &outputValue : outputArray) {
            if (!outputValue.isObject()) {
                continue;
            }

            const QJsonObject outputObject = outputValue.toObject();
            QString outputId;
            const QJsonValue idValue = outputObject.value(QStringLiteral("id"));
            if (idValue.isString()) {
                outputId = idValue.toString();
            } else if (idValue.isDouble()) {
                outputId = QString::number(static_cast<int>(idValue.toDouble()));
            }

            QString outputName = outputObject.value(QStringLiteral("name")).toString();
            if (outputName.isEmpty()) {
                outputName = outputId;
            }

            QVariantMap output;
            output.insert(QStringLiteral("id"), outputId);
            output.insert(QStringLiteral("name"), outputName.isEmpty() ? QStringLiteral("-") : outputName);
            output.insert(QStringLiteral("connected"), outputObject.value(QStringLiteral("connected")).toBool(false));
            output.insert(QStringLiteral("enabled"), outputObject.value(QStringLiteral("enabled")).toBool(false));
            output.insert(QStringLiteral("scale"), outputObject.value(QStringLiteral("scale")).toDouble(1.0));
            output.insert(QStringLiteral("currentMode"), QString());
            output.insert(QStringLiteral("currentResolution"), QString());
            output.insert(QStringLiteral("currentRefresh"), QString());

            QString currentModeId;
            const QJsonValue currentModeValue = outputObject.value(QStringLiteral("currentModeId"));
            if (currentModeValue.isString()) {
                currentModeId = currentModeValue.toString();
            } else if (currentModeValue.isDouble()) {
                currentModeId = QString::number(static_cast<int>(currentModeValue.toDouble()));
            }

            QVariantList modes;
            const QJsonValue modesValue = outputObject.value(QStringLiteral("modes"));
            if (modesValue.isObject()) {
                const QJsonObject modesObject = modesValue.toObject();
                for (auto modeIt = modesObject.begin(); modeIt != modesObject.end(); ++modeIt) {
                    if (!modeIt.value().isObject()) {
                        continue;
                    }
                    addModeFromJson(output, modes, modeIt.key(), modeIt.value().toObject(), currentModeId);
                }
            } else if (modesValue.isArray()) {
                const QJsonArray modesArray = modesValue.toArray();
                for (const QJsonValue &modeValue : modesArray) {
                    if (!modeValue.isObject()) {
                        continue;
                    }
                    addModeFromJson(output, modes, QString(), modeValue.toObject(), currentModeId);
                }
            }

            if (output.value(QStringLiteral("currentMode")).toString().isEmpty() && !modes.isEmpty()) {
                const QVariantMap firstMode = modes.first().toMap();
                output.insert(QStringLiteral("currentMode"), firstMode.value(QStringLiteral("label")).toString());
                output.insert(QStringLiteral("currentResolution"), firstMode.value(QStringLiteral("resolution")).toString());
                output.insert(QStringLiteral("currentRefresh"), firstMode.value(QStringLiteral("refresh")).toString());
            }

            output.insert(QStringLiteral("modes"), modes);
            output.insert(QStringLiteral("modeCount"), modes.size());
            outputs.push_back(output);
        }

        return true;
    };

    CommandResult jsonResult = runCommand(QStringLiteral("kscreen-doctor"), {QStringLiteral("--json")}, 5000);
    bool parsed = false;
    if (jsonResult.success) {
        parsed = parseJsonOutputs(jsonResult.stdOut);
    } else {
        const CommandResult jsonShortResult = runCommand(QStringLiteral("kscreen-doctor"), {QStringLiteral("-j")}, 5000);
        if (jsonShortResult.success) {
            parsed = parseJsonOutputs(jsonShortResult.stdOut);
        }
    }

    if (parsed) {
        finalizeSnapshot();
        return snapshot;
    }

    // Fallback parser for textual output (-o) if JSON is unavailable.
    CommandResult outputsResult = runCommand(QStringLiteral("kscreen-doctor"), {QStringLiteral("-o")}, 5000);
    if (!outputsResult.success) {
        outputsResult = runCommand(QStringLiteral("kscreen-doctor"), {QStringLiteral("--outputs")}, 5000);
    }

    if (!outputsResult.success) {
        snapshot.insert(QStringLiteral("error"),
                        combinedOutput(outputsResult).isEmpty()
                            ? QStringLiteral("Ekran bilgileri alinamadi.")
                            : combinedOutput(outputsResult));
        finalizeSnapshot();
        return snapshot;
    }

    static const QRegularExpression outputRegex(
        QStringLiteral(R"(^\s*Output:\s+(\d+)\s+(\S+)(.*)$)")
    );
    static const QRegularExpression scaleRegex(
        QStringLiteral(R"(^\s*Scale:\s*([0-9]+(?:\.[0-9]+)?)\s*$)")
    );
    static const QRegularExpression modeTokenRegex(
        QStringLiteral(R"(^(\d+):(.*)$)")
    );

    QVariantMap currentOutput;
    QVariantList currentModes;

    auto flushCurrentOutput = [&]() {
        if (currentOutput.isEmpty()) {
            return;
        }

        if (currentOutput.value(QStringLiteral("currentMode")).toString().isEmpty() && !currentModes.isEmpty()) {
            const QVariantMap firstMode = currentModes.first().toMap();
            currentOutput.insert(QStringLiteral("currentMode"), firstMode.value(QStringLiteral("label")).toString());
            currentOutput.insert(QStringLiteral("currentResolution"), firstMode.value(QStringLiteral("resolution")).toString());
            currentOutput.insert(QStringLiteral("currentRefresh"), firstMode.value(QStringLiteral("refresh")).toString());
        }

        currentOutput.insert(QStringLiteral("modes"), currentModes);
        currentOutput.insert(QStringLiteral("modeCount"), currentModes.size());
        outputs.push_back(currentOutput);
        currentOutput.clear();
        currentModes.clear();
    };

    auto parseModesFromChunk = [&](const QString &chunk) {
        const QStringList tokens = chunk.split(QRegularExpression(QStringLiteral(R"(\s+)")), Qt::SkipEmptyParts);
        for (const QString &rawToken : tokens) {
            const QRegularExpressionMatch tokenMatch = modeTokenRegex.match(rawToken.trimmed());
            if (!tokenMatch.hasMatch()) {
                continue;
            }

            const QString modeId = tokenMatch.captured(1).trimmed();
            const QString modeLabelRaw = sanitizeModeLabel(tokenMatch.captured(2).trimmed());
            if (modeLabelRaw.isEmpty()) {
                continue;
            }

            const bool current = rawToken.contains(QLatin1Char('*'));
            const QString resolution = extractResolutionPart(modeLabelRaw);
            const QString refresh = extractRefreshPart(modeLabelRaw);

            currentModes.push_back(createModeItem(modeId, modeLabelRaw, resolution, refresh, current));
            if (current) {
                currentOutput.insert(QStringLiteral("currentMode"), modeLabelRaw);
                currentOutput.insert(QStringLiteral("currentResolution"), resolution);
                currentOutput.insert(QStringLiteral("currentRefresh"), refresh);
            }
        }
    };

    const QStringList lines = outputsResult.stdOut.split(QLatin1Char('\n'));
    for (const QString &line : lines) {
        const QString trimmed = line.trimmed();
        if (trimmed.isEmpty()) {
            continue;
        }

        const QRegularExpressionMatch outputMatch = outputRegex.match(trimmed);
        if (outputMatch.hasMatch()) {
            flushCurrentOutput();

            const QString outputId = outputMatch.captured(1);
            const QString outputName = outputMatch.captured(2);
            const QString rest = outputMatch.captured(3);

            currentOutput.insert(QStringLiteral("id"), outputId);
            currentOutput.insert(QStringLiteral("name"), outputName);
            currentOutput.insert(QStringLiteral("connected"), containsTextCaseInsensitive(rest, QStringLiteral("connected")));
            currentOutput.insert(QStringLiteral("enabled"), containsTextCaseInsensitive(rest, QStringLiteral("enabled")));
            currentOutput.insert(QStringLiteral("scale"), 1.0);
            currentOutput.insert(QStringLiteral("currentMode"), QString());
            currentOutput.insert(QStringLiteral("currentResolution"), QString());
            currentOutput.insert(QStringLiteral("currentRefresh"), QString());

            const int modesIndex = rest.indexOf(QStringLiteral("Modes:"), 0, Qt::CaseInsensitive);
            if (modesIndex >= 0) {
                parseModesFromChunk(rest.mid(modesIndex + 6));
            }

            continue;
        }

        if (currentOutput.isEmpty()) {
            continue;
        }

        const QRegularExpressionMatch scaleMatch = scaleRegex.match(trimmed);
        if (scaleMatch.hasMatch()) {
            currentOutput.insert(QStringLiteral("scale"), scaleMatch.captured(1).toDouble());
            continue;
        }

        const int modesIndex = trimmed.indexOf(QStringLiteral("Modes:"), 0, Qt::CaseInsensitive);
        if (modesIndex >= 0) {
            parseModesFromChunk(trimmed.mid(modesIndex + 6));
        }
    }
    flushCurrentOutput();

    finalizeSnapshot();
    return snapshot;
}

QVariantMap SettingsBridge::applyDisplaySettings(const QString &outputId,
                                                 const QString &modeLabel,
                                                 double scale) const
{
    if (QStandardPaths::findExecutable(QStringLiteral("kscreen-doctor")).isEmpty()) {
        return makeDisplayError(QStringLiteral("kscreen-doctor bulunamadi."));
    }

    const QString normalizedOutputId = outputId.trimmed();
    if (normalizedOutputId.isEmpty()) {
        return makeDisplayError(QStringLiteral("Gecerli bir ekran secimi yok."));
    }

    const QString normalizedModeLabel = sanitizeModeLabel(modeLabel);
    if (normalizedModeLabel.isEmpty()) {
        return makeDisplayError(QStringLiteral("Gecerli bir mod secimi yok."));
    }

    const double normalizedScale = (scale <= 0.0) ? 1.0 : scale;
    const QString scaleString = formatScaleValue(normalizedScale);

    QStringList arguments = {
        QStringLiteral("output.%1.enable").arg(normalizedOutputId),
        QStringLiteral("output.%1.mode.%2").arg(normalizedOutputId, normalizedModeLabel),
        QStringLiteral("output.%1.scale.%2").arg(normalizedOutputId, scaleString)
    };

    const CommandResult result = runCommand(QStringLiteral("kscreen-doctor"), arguments, 8000);
    if (!result.success) {
        const QString errorText = combinedOutput(result).trimmed();
        return makeDisplayError(errorText.isEmpty()
                                    ? QStringLiteral("Ekran ayarlari uygulanamadi.")
                                    : errorText);
    }

    QVariantMap success;
    success.insert(QStringLiteral("success"), true);
    success.insert(QStringLiteral("message"),
                   QStringLiteral("Ekran ayarlari uygulandi: %1 -> %2, olcek %3")
                       .arg(normalizedOutputId, normalizedModeLabel, scaleString));
    return success;
}

QVariantMap SettingsBridge::audioSnapshot() const
{
    QVariantMap snapshot;
    snapshot.insert(QStringLiteral("available"), false);
    snapshot.insert(QStringLiteral("backend"), QString());
    snapshot.insert(QStringLiteral("outputs"), QVariantList{});
    snapshot.insert(QStringLiteral("outputCount"), 0);
    snapshot.insert(QStringLiteral("defaultOutputId"), QString());
    snapshot.insert(QStringLiteral("volumePercent"), 0);
    snapshot.insert(QStringLiteral("muted"), false);
    snapshot.insert(QStringLiteral("error"), QString());

    const bool hasPactl = !QStandardPaths::findExecutable(QStringLiteral("pactl")).isEmpty();
    const bool hasWpctl = !QStandardPaths::findExecutable(QStringLiteral("wpctl")).isEmpty();
    if (!hasPactl && !hasWpctl) {
        snapshot.insert(QStringLiteral("error"), QStringLiteral("pactl/wpctl bulunamadi."));
        return snapshot;
    }

    if (hasPactl) {
        snapshot.insert(QStringLiteral("available"), true);
        snapshot.insert(QStringLiteral("backend"), QStringLiteral("pactl"));

        const CommandResult defaultSinkResult = runCommand(
            QStringLiteral("pactl"),
            {QStringLiteral("get-default-sink")},
            2000
        );
        const QString defaultSinkId = defaultSinkResult.success
                                          ? defaultSinkResult.stdOut.trimmed()
                                          : QString();
        snapshot.insert(QStringLiteral("defaultOutputId"), defaultSinkId);

        QMap<QString, QString> sinkNameToDescription;
        const CommandResult sinksVerboseResult = runCommand(
            QStringLiteral("pactl"),
            {QStringLiteral("list"), QStringLiteral("sinks")},
            7000
        );
        if (sinksVerboseResult.success) {
            QString currentName;
            const QStringList lines = sinksVerboseResult.stdOut.split(QLatin1Char('\n'));
            for (const QString &line : lines) {
                const QString trimmed = line.trimmed();
                if (trimmed.startsWith(QStringLiteral("Name:"), Qt::CaseInsensitive)) {
                    currentName = trimmed.mid(QStringLiteral("Name:").size()).trimmed();
                    continue;
                }

                if (trimmed.startsWith(QStringLiteral("Description:"), Qt::CaseInsensitive)) {
                    const QString description =
                        trimmed.mid(QStringLiteral("Description:").size()).trimmed();
                    if (!currentName.isEmpty() && !description.isEmpty()) {
                        sinkNameToDescription.insert(currentName, description);
                    }
                }
            }
        }

        const CommandResult sinksShortResult = runCommand(
            QStringLiteral("pactl"),
            {QStringLiteral("list"), QStringLiteral("short"), QStringLiteral("sinks")},
            3000
        );
        if (!sinksShortResult.success) {
            snapshot.insert(QStringLiteral("error"),
                            combinedOutput(sinksShortResult).isEmpty()
                                ? QStringLiteral("Ses cikislari listelenemedi.")
                                : combinedOutput(sinksShortResult));
            return snapshot;
        }

        QVariantList outputs;
        int defaultVolumePercent = 0;
        bool defaultMuted = false;

        const QStringList sinkLines = sinksShortResult.stdOut.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
        for (const QString &line : sinkLines) {
            QStringList parts = line.split(QLatin1Char('\t'), Qt::KeepEmptyParts);
            if (parts.size() < 2) {
                parts = line.split(QRegularExpression(QStringLiteral(R"(\s+)")), Qt::SkipEmptyParts);
            }
            if (parts.size() < 2) {
                continue;
            }

            const QString sinkIndex = parts.at(0).trimmed();
            const QString sinkName = parts.at(1).trimmed();
            if (sinkName.isEmpty()) {
                continue;
            }

            const CommandResult volumeResult = runCommand(
                QStringLiteral("pactl"),
                {QStringLiteral("get-sink-volume"), sinkName},
                2000
            );
            const int volumePercent = extractPercentValue(combinedOutput(volumeResult), 0);

            const CommandResult muteResult = runCommand(
                QStringLiteral("pactl"),
                {QStringLiteral("get-sink-mute"), sinkName},
                2000
            );
            const QString muteText = combinedOutput(muteResult).toLower();
            const bool muted = muteText.contains(QStringLiteral("yes"));

            const bool isDefault = !defaultSinkId.isEmpty() && sinkName == defaultSinkId;

            QVariantMap output;
            output.insert(QStringLiteral("id"), sinkName);
            output.insert(QStringLiteral("index"), sinkIndex);
            output.insert(QStringLiteral("name"), sinkNameToDescription.value(sinkName, sinkName));
            output.insert(QStringLiteral("rawName"), sinkName);
            output.insert(QStringLiteral("default"), isDefault);
            output.insert(QStringLiteral("volumePercent"), volumePercent);
            output.insert(QStringLiteral("muted"), muted);
            outputs.push_back(output);

            if (isDefault) {
                defaultVolumePercent = volumePercent;
                defaultMuted = muted;
            }
        }

        if (defaultSinkId.isEmpty() && !outputs.isEmpty()) {
            const QVariantMap firstOutput = outputs.first().toMap();
            snapshot.insert(QStringLiteral("defaultOutputId"), firstOutput.value(QStringLiteral("id")).toString());
            defaultVolumePercent = firstOutput.value(QStringLiteral("volumePercent")).toInt();
            defaultMuted = firstOutput.value(QStringLiteral("muted")).toBool();
        }

        snapshot.insert(QStringLiteral("outputs"), outputs);
        snapshot.insert(QStringLiteral("outputCount"), outputs.size());
        snapshot.insert(QStringLiteral("volumePercent"), defaultVolumePercent);
        snapshot.insert(QStringLiteral("muted"), defaultMuted);
        return snapshot;
    }

    snapshot.insert(QStringLiteral("available"), true);
    snapshot.insert(QStringLiteral("backend"), QStringLiteral("wpctl"));

    const CommandResult volumeResult = runCommand(
        QStringLiteral("wpctl"),
        {QStringLiteral("get-volume"), QStringLiteral("@DEFAULT_AUDIO_SINK@")},
        1500
    );
    if (!volumeResult.success) {
        snapshot.insert(QStringLiteral("error"),
                        combinedOutput(volumeResult).isEmpty()
                            ? QStringLiteral("Varsayilan ses seviyesi alinamadi.")
                            : combinedOutput(volumeResult));
        return snapshot;
    }

    static const QRegularExpression volumeRegex(QStringLiteral(R"(Volume:\s*([0-9]+(?:\.[0-9]+)?))"));
    const QRegularExpressionMatch volumeMatch = volumeRegex.match(volumeResult.stdOut);
    int volumePercent = 0;
    if (volumeMatch.hasMatch()) {
        bool ok = false;
        const double volumeValue = volumeMatch.captured(1).toDouble(&ok);
        if (ok) {
            volumePercent = clampPercent(static_cast<int>(std::round(volumeValue * 100.0)));
        }
    }

    const bool muted = containsTextCaseInsensitive(volumeResult.stdOut, QStringLiteral("MUTED"));

    snapshot.insert(QStringLiteral("defaultOutputId"), QStringLiteral("@DEFAULT_AUDIO_SINK@"));
    snapshot.insert(QStringLiteral("volumePercent"), volumePercent);
    snapshot.insert(QStringLiteral("muted"), muted);
    return snapshot;
}

QVariantMap SettingsBridge::setAudioVolume(int percent) const
{
    const int normalizedPercent = clampPercent(percent);

    if (!QStandardPaths::findExecutable(QStringLiteral("pactl")).isEmpty()) {
        const CommandResult result = runCommand(
            QStringLiteral("pactl"),
            {
                QStringLiteral("set-sink-volume"),
                QStringLiteral("@DEFAULT_SINK@"),
                QStringLiteral("%1%").arg(normalizedPercent)
            },
            2500
        );

        if (!result.success) {
            const QString errorText = combinedOutput(result).trimmed();
            return createActionResult(false,
                                      errorText.isEmpty()
                                          ? QStringLiteral("Ses seviyesi degistirilemedi.")
                                          : errorText);
        }

        return createActionResult(true,
                                  QStringLiteral("Ses seviyesi %1%% olarak ayarlandi.")
                                      .arg(normalizedPercent));
    }

    if (!QStandardPaths::findExecutable(QStringLiteral("wpctl")).isEmpty()) {
        const CommandResult result = runCommand(
            QStringLiteral("wpctl"),
            {
                QStringLiteral("set-volume"),
                QStringLiteral("@DEFAULT_AUDIO_SINK@"),
                QStringLiteral("%1%").arg(normalizedPercent)
            },
            2500
        );
        if (!result.success) {
            const QString errorText = combinedOutput(result).trimmed();
            return createActionResult(false,
                                      errorText.isEmpty()
                                          ? QStringLiteral("Ses seviyesi degistirilemedi.")
                                          : errorText);
        }

        return createActionResult(true,
                                  QStringLiteral("Ses seviyesi %1%% olarak ayarlandi.")
                                      .arg(normalizedPercent));
    }

    return createActionResult(false, QStringLiteral("pactl/wpctl bulunamadi."));
}

QVariantMap SettingsBridge::setAudioMuted(bool muted) const
{
    if (!QStandardPaths::findExecutable(QStringLiteral("pactl")).isEmpty()) {
        const CommandResult result = runCommand(
            QStringLiteral("pactl"),
            {
                QStringLiteral("set-sink-mute"),
                QStringLiteral("@DEFAULT_SINK@"),
                muted ? QStringLiteral("1") : QStringLiteral("0")
            },
            2500
        );

        if (!result.success) {
            const QString errorText = combinedOutput(result).trimmed();
            return createActionResult(false,
                                      errorText.isEmpty()
                                          ? QStringLiteral("Sessiz ayari degistirilemedi.")
                                          : errorText);
        }

        return createActionResult(true,
                                  muted ? QStringLiteral("Ses kapatildi.")
                                        : QStringLiteral("Ses acildi."));
    }

    if (!QStandardPaths::findExecutable(QStringLiteral("wpctl")).isEmpty()) {
        const CommandResult result = runCommand(
            QStringLiteral("wpctl"),
            {
                QStringLiteral("set-mute"),
                QStringLiteral("@DEFAULT_AUDIO_SINK@"),
                muted ? QStringLiteral("1") : QStringLiteral("0")
            },
            2500
        );
        if (!result.success) {
            const QString errorText = combinedOutput(result).trimmed();
            return createActionResult(false,
                                      errorText.isEmpty()
                                          ? QStringLiteral("Sessiz ayari degistirilemedi.")
                                          : errorText);
        }

        return createActionResult(true,
                                  muted ? QStringLiteral("Ses kapatildi.")
                                        : QStringLiteral("Ses acildi."));
    }

    return createActionResult(false, QStringLiteral("pactl/wpctl bulunamadi."));
}

QVariantMap SettingsBridge::setDefaultAudioOutput(const QString &outputId) const
{
    const QString normalizedOutputId = outputId.trimmed();
    if (normalizedOutputId.isEmpty()) {
        return createActionResult(false, QStringLiteral("Gecerli bir ses cikisi secilmedi."));
    }

    if (!QStandardPaths::findExecutable(QStringLiteral("pactl")).isEmpty()) {
        const CommandResult result = runCommand(
            QStringLiteral("pactl"),
            {QStringLiteral("set-default-sink"), normalizedOutputId},
            3000
        );
        if (!result.success) {
            const QString errorText = combinedOutput(result).trimmed();
            return createActionResult(false,
                                      errorText.isEmpty()
                                          ? QStringLiteral("Varsayilan ses cikisi degistirilemedi.")
                                          : errorText);
        }

        return createActionResult(true, QStringLiteral("Varsayilan ses cikisi guncellendi."));
    }

    if (!QStandardPaths::findExecutable(QStringLiteral("wpctl")).isEmpty()) {
        const CommandResult result = runCommand(
            QStringLiteral("wpctl"),
            {QStringLiteral("set-default"), normalizedOutputId},
            3000
        );
        if (!result.success) {
            const QString errorText = combinedOutput(result).trimmed();
            return createActionResult(false,
                                      errorText.isEmpty()
                                          ? QStringLiteral("Varsayilan ses cikisi degistirilemedi.")
                                          : errorText);
        }

        return createActionResult(true, QStringLiteral("Varsayilan ses cikisi guncellendi."));
    }

    return createActionResult(false, QStringLiteral("pactl/wpctl bulunamadi."));
}

QVariantMap SettingsBridge::powerSnapshot() const
{
    QVariantMap snapshot;
    snapshot.insert(QStringLiteral("available"), false);
    snapshot.insert(QStringLiteral("backend"), QString());
    snapshot.insert(QStringLiteral("activeProfile"), QString());
    snapshot.insert(QStringLiteral("profiles"), QVariantList{});
    snapshot.insert(QStringLiteral("error"), QString());

    auto buildProfiles = [](const QString &activeProfile, const QStringList &availableProfiles) {
        QVariantList profiles;
        const QStringList order = {
            QStringLiteral("power-saver"),
            QStringLiteral("balanced"),
            QStringLiteral("performance")
        };

        for (const QString &id : order) {
            QVariantMap item;
            item.insert(QStringLiteral("id"), id);
            item.insert(QStringLiteral("label"), localizedPowerProfileLabel(id));
            item.insert(QStringLiteral("available"), availableProfiles.contains(id));
            item.insert(QStringLiteral("active"), id == activeProfile);
            profiles.push_back(item);
        }

        return profiles;
    };

    if (!QStandardPaths::findExecutable(QStringLiteral("powerprofilesctl")).isEmpty()) {
        snapshot.insert(QStringLiteral("available"), true);
        snapshot.insert(QStringLiteral("backend"), QStringLiteral("powerprofilesctl"));

        QString activeProfile;
        const CommandResult getResult = runCommand(
            QStringLiteral("powerprofilesctl"),
            {QStringLiteral("get")},
            1500
        );
        if (getResult.success) {
            activeProfile = normalizePowerProfileId(getResult.stdOut);
        }

        QStringList availableProfiles;
        auto addAvailable = [&availableProfiles](const QString &profileId) {
            if (!profileId.isEmpty() && !availableProfiles.contains(profileId)) {
                availableProfiles.push_back(profileId);
            }
        };

        const CommandResult listResult = runCommand(
            QStringLiteral("powerprofilesctl"),
            {QStringLiteral("list")},
            1500
        );
        if (listResult.success) {
            const QStringList lines = listResult.stdOut.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
            static const QRegularExpression profileRegex(
                QStringLiteral(R"(\b(power-saver|balanced|performance)\b)")
            );
            for (const QString &line : lines) {
                const QString trimmed = line.trimmed();
                const QRegularExpressionMatch match = profileRegex.match(trimmed);
                if (!match.hasMatch()) {
                    continue;
                }

                const QString profileId = normalizePowerProfileId(match.captured(1));
                addAvailable(profileId);
                if (trimmed.startsWith(QLatin1Char('*'))) {
                    activeProfile = profileId;
                }
            }
        }

        if (activeProfile.isEmpty()) {
            activeProfile = QStringLiteral("balanced");
        }
        addAvailable(activeProfile);

        snapshot.insert(QStringLiteral("activeProfile"), activeProfile);
        snapshot.insert(QStringLiteral("profiles"), buildProfiles(activeProfile, availableProfiles));
        return snapshot;
    }

    if (!QStandardPaths::findExecutable(QStringLiteral("tuned-adm")).isEmpty()) {
        snapshot.insert(QStringLiteral("available"), true);
        snapshot.insert(QStringLiteral("backend"), QStringLiteral("tuned-adm"));

        QString activeProfile;
        QStringList availableProfiles;
        auto addAvailable = [&availableProfiles](const QString &profileId) {
            if (!profileId.isEmpty() && !availableProfiles.contains(profileId)) {
                availableProfiles.push_back(profileId);
            }
        };

        const CommandResult activeResult = runCommand(
            QStringLiteral("tuned-adm"),
            {QStringLiteral("active")},
            2500
        );
        if (activeResult.success) {
            static const QRegularExpression activeRegex(
                QStringLiteral(R"(Current\s+active\s+profile:\s*([A-Za-z0-9._-]+))"),
                QRegularExpression::CaseInsensitiveOption
            );
            const QRegularExpressionMatch match = activeRegex.match(activeResult.stdOut);
            if (match.hasMatch()) {
                activeProfile = normalizePowerProfileId(match.captured(1));
            }
        }

        const CommandResult listResult = runCommand(
            QStringLiteral("tuned-adm"),
            {QStringLiteral("list")},
            2500
        );
        if (listResult.success) {
            const QString text = listResult.stdOut.toLower();
            if (text.contains(QStringLiteral("powersave")) || text.contains(QStringLiteral("power-save"))) {
                addAvailable(QStringLiteral("power-saver"));
            }
            if (text.contains(QStringLiteral("balanced"))) {
                addAvailable(QStringLiteral("balanced"));
            }
            if (text.contains(QStringLiteral("throughput-performance"))
                || text.contains(QStringLiteral("latency-performance"))
                || text.contains(QStringLiteral("performance"))) {
                addAvailable(QStringLiteral("performance"));
            }
        }

        if (activeProfile.isEmpty()) {
            activeProfile = QStringLiteral("balanced");
        }
        addAvailable(activeProfile);

        snapshot.insert(QStringLiteral("activeProfile"), activeProfile);
        snapshot.insert(QStringLiteral("profiles"), buildProfiles(activeProfile, availableProfiles));
        return snapshot;
    }

    snapshot.insert(QStringLiteral("error"), QStringLiteral("powerprofilesctl/tuned-adm bulunamadi."));
    snapshot.insert(QStringLiteral("profiles"), buildProfiles(QStringLiteral("balanced"), QStringList{}));
    return snapshot;
}

QVariantMap SettingsBridge::setPowerProfile(const QString &profileId) const
{
    const QString normalizedProfile = normalizePowerProfileId(profileId);
    if (normalizedProfile.isEmpty()) {
        return createActionResult(false, QStringLiteral("Gecerli bir guc profili secilmedi."));
    }

    if (!QStandardPaths::findExecutable(QStringLiteral("powerprofilesctl")).isEmpty()) {
        const CommandResult result = runCommand(
            QStringLiteral("powerprofilesctl"),
            {QStringLiteral("set"), normalizedProfile},
            2500
        );
        if (!result.success) {
            const QString errorText = combinedOutput(result).trimmed();
            return createActionResult(false,
                                      errorText.isEmpty()
                                          ? QStringLiteral("Guc profili degistirilemedi.")
                                          : errorText);
        }

        return createActionResult(true,
                                  QStringLiteral("Guc profili: %1")
                                      .arg(localizedPowerProfileLabel(normalizedProfile)));
    }

    if (!QStandardPaths::findExecutable(QStringLiteral("tuned-adm")).isEmpty()) {
        QString tunedProfile;
        if (normalizedProfile == QLatin1String("power-saver")) {
            tunedProfile = QStringLiteral("powersave");
        } else if (normalizedProfile == QLatin1String("balanced")) {
            tunedProfile = QStringLiteral("balanced");
        } else if (normalizedProfile == QLatin1String("performance")) {
            tunedProfile = QStringLiteral("throughput-performance");
        }

        const CommandResult result = runCommand(
            QStringLiteral("tuned-adm"),
            {QStringLiteral("profile"), tunedProfile},
            3000
        );
        if (!result.success) {
            const QString errorText = combinedOutput(result).trimmed();
            return createActionResult(false,
                                      errorText.isEmpty()
                                          ? QStringLiteral("Guc profili degistirilemedi.")
                                          : errorText);
        }

        return createActionResult(true,
                                  QStringLiteral("Guc profili: %1")
                                      .arg(localizedPowerProfileLabel(normalizedProfile)));
    }

    return createActionResult(false, QStringLiteral("powerprofilesctl/tuned-adm bulunamadi."));
}

QVariantMap SettingsBridge::inputDevicesSnapshot() const
{
    QVariantMap snapshot;
    snapshot.insert(QStringLiteral("available"), false);
    snapshot.insert(QStringLiteral("mouseDevices"), QVariantList{});
    snapshot.insert(QStringLiteral("touchpadDevices"), QVariantList{});
    snapshot.insert(QStringLiteral("mouseCount"), 0);
    snapshot.insert(QStringLiteral("touchpadCount"), 0);
    snapshot.insert(QStringLiteral("error"), QString());

    QString serviceError;
    if (!isKWinServiceAvailable(&serviceError)) {
        snapshot.insert(QStringLiteral("error"), serviceError);
        return snapshot;
    }

    snapshot.insert(QStringLiteral("available"), true);

    QString listError;
    const QStringList deviceIds = listKWinPointerDevices(&listError);
    if (deviceIds.isEmpty() && !listError.isEmpty()) {
        snapshot.insert(QStringLiteral("error"), listError);
        return snapshot;
    }

    QVariantList mouseDevices;
    QVariantList touchpadDevices;
    QString firstPropertyError;

    for (const QString &deviceId : deviceIds) {
        QString propertyError;
        const QVariantMap props = getKWinInputDeviceProperties(deviceId, &propertyError);
        if (props.isEmpty()) {
            if (firstPropertyError.isEmpty() && !propertyError.isEmpty()) {
                firstPropertyError = propertyError;
            }
            continue;
        }

        const bool touchpad = props.value(QStringLiteral("touchpad"), false).toBool();
        if (touchpad) {
            touchpadDevices.push_back(createTouchpadDeviceItem(deviceId, props));
        } else {
            mouseDevices.push_back(createMouseDeviceItem(deviceId, props));
        }
    }

    snapshot.insert(QStringLiteral("mouseDevices"), mouseDevices);
    snapshot.insert(QStringLiteral("touchpadDevices"), touchpadDevices);
    snapshot.insert(QStringLiteral("mouseCount"), mouseDevices.size());
    snapshot.insert(QStringLiteral("touchpadCount"), touchpadDevices.size());

    if (!firstPropertyError.isEmpty()) {
        snapshot.insert(QStringLiteral("error"), firstPropertyError);
    }

    return snapshot;
}

QVariantMap SettingsBridge::applyMouseSettings(const QString &deviceId,
                                               double pointerAcceleration,
                                               bool accelerationEnabled) const
{
    const QString normalizedDeviceId = deviceId.trimmed();
    if (normalizedDeviceId.isEmpty()) {
        return createInputActionResult(false, QStringLiteral("Gecerli bir fare secimi yapilmadi."));
    }

    QString serviceError;
    if (!isKWinServiceAvailable(&serviceError)) {
        return createInputActionResult(false, serviceError);
    }

    QString propsError;
    const QVariantMap props = getKWinInputDeviceProperties(normalizedDeviceId, &propsError);
    if (props.isEmpty()) {
        return createInputActionResult(false,
                                       propsError.isEmpty()
                                           ? QStringLiteral("Fare bilgisi alinamadi.")
                                           : propsError);
    }

    if (props.value(QStringLiteral("touchpad"), false).toBool()) {
        return createInputActionResult(false, QStringLiteral("Secilen cihaz fare degil."));
    }

    bool anyChange = false;
    QString failureMessage;

    if (props.value(QStringLiteral("supportsPointerAcceleration"), false).toBool()) {
        anyChange = true;
        const double normalizedAcceleration = clampPointerAcceleration(pointerAcceleration);
        if (!setKWinInputDeviceProperty(normalizedDeviceId,
                                        QStringLiteral("pointerAcceleration"),
                                        normalizedAcceleration,
                                        &failureMessage)) {
            return createInputActionResult(false, failureMessage);
        }
    }

    if (props.value(QStringLiteral("supportsPointerAccelerationProfileAdaptive"), false).toBool()) {
        anyChange = true;
        const bool adaptive = accelerationEnabled;
        const bool flat = !accelerationEnabled;

        if (!setKWinInputDeviceProperty(normalizedDeviceId,
                                        QStringLiteral("pointerAccelerationProfileAdaptive"),
                                        adaptive,
                                        &failureMessage)) {
            return createInputActionResult(false, failureMessage);
        }

        if (!setKWinInputDeviceProperty(normalizedDeviceId,
                                        QStringLiteral("pointerAccelerationProfileFlat"),
                                        flat,
                                        &failureMessage)) {
            return createInputActionResult(false, failureMessage);
        }
    }

    if (!anyChange) {
        return createInputActionResult(false, QStringLiteral("Bu fare temel hiz/ivme ayarlarini desteklemiyor."));
    }

    return createInputActionResult(true, QStringLiteral("Fare ayarlari uygulandi."));
}

QVariantMap SettingsBridge::applyTouchpadSettings(const QString &deviceId,
                                                  bool enabled,
                                                  bool tapToClick,
                                                  bool disableWhileTyping,
                                                  double pointerAcceleration,
                                                  bool accelerationEnabled) const
{
    const QString normalizedDeviceId = deviceId.trimmed();
    if (normalizedDeviceId.isEmpty()) {
        return createInputActionResult(false, QStringLiteral("Gecerli bir dokunmatik yuzey secimi yapilmadi."));
    }

    QString serviceError;
    if (!isKWinServiceAvailable(&serviceError)) {
        return createInputActionResult(false, serviceError);
    }

    QString propsError;
    const QVariantMap props = getKWinInputDeviceProperties(normalizedDeviceId, &propsError);
    if (props.isEmpty()) {
        return createInputActionResult(false,
                                       propsError.isEmpty()
                                           ? QStringLiteral("Dokunmatik yuzey bilgisi alinamadi.")
                                           : propsError);
    }

    if (!props.value(QStringLiteral("touchpad"), false).toBool()) {
        return createInputActionResult(false, QStringLiteral("Secilen cihaz dokunmatik yuzey degil."));
    }

    bool anyChange = false;
    QString failureMessage;

    if (props.value(QStringLiteral("supportsDisableEvents"), false).toBool()) {
        anyChange = true;
        if (!setKWinInputDeviceProperty(normalizedDeviceId, QStringLiteral("enabled"), enabled, &failureMessage)) {
            return createInputActionResult(false, failureMessage);
        }
    }

    if (props.contains(QStringLiteral("tapToClick"))) {
        anyChange = true;
        if (!setKWinInputDeviceProperty(normalizedDeviceId, QStringLiteral("tapToClick"), tapToClick, &failureMessage)) {
            return createInputActionResult(false, failureMessage);
        }
    }

    if (props.value(QStringLiteral("supportsDisableWhileTyping"), false).toBool()) {
        anyChange = true;
        if (!setKWinInputDeviceProperty(normalizedDeviceId,
                                        QStringLiteral("disableWhileTyping"),
                                        disableWhileTyping,
                                        &failureMessage)) {
            return createInputActionResult(false, failureMessage);
        }
    }

    if (props.value(QStringLiteral("supportsPointerAcceleration"), false).toBool()) {
        anyChange = true;
        const double normalizedAcceleration = clampPointerAcceleration(pointerAcceleration);
        if (!setKWinInputDeviceProperty(normalizedDeviceId,
                                        QStringLiteral("pointerAcceleration"),
                                        normalizedAcceleration,
                                        &failureMessage)) {
            return createInputActionResult(false, failureMessage);
        }
    }

    if (props.value(QStringLiteral("supportsPointerAccelerationProfileAdaptive"), false).toBool()) {
        anyChange = true;
        const bool adaptive = accelerationEnabled;
        const bool flat = !accelerationEnabled;

        if (!setKWinInputDeviceProperty(normalizedDeviceId,
                                        QStringLiteral("pointerAccelerationProfileAdaptive"),
                                        adaptive,
                                        &failureMessage)) {
            return createInputActionResult(false, failureMessage);
        }
        if (!setKWinInputDeviceProperty(normalizedDeviceId,
                                        QStringLiteral("pointerAccelerationProfileFlat"),
                                        flat,
                                        &failureMessage)) {
            return createInputActionResult(false, failureMessage);
        }
    }

    if (!anyChange) {
        return createInputActionResult(false, QStringLiteral("Bu dokunmatik yuzey secili ayarlari desteklemiyor."));
    }

    return createInputActionResult(true, QStringLiteral("Dokunmatik yuzey ayarlari uygulandi."));
}

QVariantMap SettingsBridge::connectToWifi(const QString &ssid,
                                          const QString &password,
                                          const QString &security) const
{
    QVariantMap result;
    result.insert(QStringLiteral("success"), false);
    result.insert(QStringLiteral("message"), QStringLiteral("Baglanti kurulamadi."));

    if (QStandardPaths::findExecutable(QStringLiteral("nmcli")).isEmpty()) {
        result.insert(QStringLiteral("message"), QStringLiteral("nmcli bulunamadi."));
        return result;
    }

    const QString normalizedSsid = ssid.trimmed();
    if (normalizedSsid.isEmpty() || normalizedSsid == QLatin1String("<Gizli Ag>")) {
        result.insert(QStringLiteral("message"), QStringLiteral("Bu ag icin otomatik baglanti desteklenmiyor."));
        return result;
    }

    const QString normalizedSecurity = security.trimmed();
    if (isEnterpriseSecurity(normalizedSecurity)) {
        result.insert(QStringLiteral("message"),
                      QStringLiteral("802.1X / Enterprise aglar bu surumde henuz desteklenmiyor."));
        return result;
    }

    if (!isOpenSecurity(normalizedSecurity) && password.isEmpty()) {
        result.insert(QStringLiteral("message"), QStringLiteral("Bu ag icin sifre gerekli."));
        return result;
    }

    QStringList arguments = {
        QStringLiteral("--wait"),
        QStringLiteral("15"),
        QStringLiteral("device"),
        QStringLiteral("wifi"),
        QStringLiteral("connect"),
        normalizedSsid
    };
    if (!isOpenSecurity(normalizedSecurity)) {
        arguments.append(QStringLiteral("password"));
        arguments.append(password);
    }

    const CommandResult commandResult = runCommand(QStringLiteral("nmcli"), arguments, 18000);
    if (commandResult.success) {
        result.insert(QStringLiteral("success"), true);
        result.insert(QStringLiteral("message"),
                      QStringLiteral("Baglanti basarili: %1").arg(normalizedSsid));
        return result;
    }

    const QString errorText = !commandResult.stdErr.isEmpty()
                                  ? commandResult.stdErr
                                  : commandResult.stdOut;
    result.insert(QStringLiteral("message"),
                  errorText.isEmpty()
                      ? QStringLiteral("Baglanti basarisiz oldu.")
                      : errorText);
    return result;
}
