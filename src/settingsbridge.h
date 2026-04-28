#pragma once

#include <QObject>
#include <QVariantList>
#include <QVariantMap>

class SettingsBridge : public QObject
{
    Q_OBJECT

public:
    explicit SettingsBridge(QObject *parent = nullptr);

    Q_INVOKABLE bool openDetailedSettings();
    Q_INVOKABLE QVariantList backendReadiness() const;
    Q_INVOKABLE QVariantMap systemInfo() const;
    Q_INVOKABLE QVariantMap networkSnapshot() const;
    Q_INVOKABLE QVariantMap connectToWifi(const QString &ssid,
                                          const QString &password,
                                          const QString &security) const;
    Q_INVOKABLE QVariantMap bluetoothSnapshot(bool triggerScan) const;
    Q_INVOKABLE QVariantMap connectBluetoothDevice(const QString &address,
                                                   const QString &pin) const;
    Q_INVOKABLE QVariantMap displaySnapshot() const;
    Q_INVOKABLE QVariantMap applyDisplaySettings(const QString &outputId,
                                                 const QString &modeLabel,
                                                 double scale) const;
    Q_INVOKABLE QVariantMap audioSnapshot() const;
    Q_INVOKABLE QVariantMap setAudioVolume(int percent) const;
    Q_INVOKABLE QVariantMap setAudioMuted(bool muted) const;
    Q_INVOKABLE QVariantMap setDefaultAudioOutput(const QString &outputId) const;
    Q_INVOKABLE QVariantMap powerSnapshot() const;
    Q_INVOKABLE QVariantMap setPowerProfile(const QString &profileId) const;
    Q_INVOKABLE QVariantMap inputDevicesSnapshot() const;
    Q_INVOKABLE QVariantMap applyMouseSettings(const QString &deviceId,
                                               double pointerAcceleration,
                                               bool accelerationEnabled) const;
    Q_INVOKABLE QVariantMap applyTouchpadSettings(const QString &deviceId,
                                                  bool enabled,
                                                  bool tapToClick,
                                                  bool disableWhileTyping,
                                                  double pointerAcceleration,
                                                  bool accelerationEnabled) const;
};
