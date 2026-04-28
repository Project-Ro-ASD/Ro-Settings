/****************************************************************************
** Meta object code from reading C++ file 'settingsbridge.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.11.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../src/settingsbridge.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'settingsbridge.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 69
#error "This file was generated using the moc from 6.11.0. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

#ifndef Q_CONSTINIT
#define Q_CONSTINIT
#endif

QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
QT_WARNING_DISABLE_GCC("-Wuseless-cast")
namespace {
struct qt_meta_tag_ZN14SettingsBridgeE_t {};
} // unnamed namespace

template <> constexpr inline auto SettingsBridge::qt_create_metaobjectdata<qt_meta_tag_ZN14SettingsBridgeE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "SettingsBridge",
        "openDetailedSettings",
        "",
        "backendReadiness",
        "QVariantList",
        "systemInfo",
        "QVariantMap",
        "networkSnapshot",
        "connectToWifi",
        "ssid",
        "password",
        "security",
        "bluetoothSnapshot",
        "triggerScan",
        "connectBluetoothDevice",
        "address",
        "pin",
        "displaySnapshot",
        "applyDisplaySettings",
        "outputId",
        "modeLabel",
        "scale",
        "audioSnapshot",
        "setAudioVolume",
        "percent",
        "setAudioMuted",
        "muted",
        "setDefaultAudioOutput",
        "powerSnapshot",
        "setPowerProfile",
        "profileId",
        "inputDevicesSnapshot",
        "applyMouseSettings",
        "deviceId",
        "pointerAcceleration",
        "accelerationEnabled",
        "applyTouchpadSettings",
        "enabled",
        "tapToClick",
        "disableWhileTyping"
    };

    QtMocHelpers::UintData qt_methods {
        // Method 'openDetailedSettings'
        QtMocHelpers::MethodData<bool()>(1, 2, QMC::AccessPublic, QMetaType::Bool),
        // Method 'backendReadiness'
        QtMocHelpers::MethodData<QVariantList() const>(3, 2, QMC::AccessPublic, 0x80000000 | 4),
        // Method 'systemInfo'
        QtMocHelpers::MethodData<QVariantMap() const>(5, 2, QMC::AccessPublic, 0x80000000 | 6),
        // Method 'networkSnapshot'
        QtMocHelpers::MethodData<QVariantMap() const>(7, 2, QMC::AccessPublic, 0x80000000 | 6),
        // Method 'connectToWifi'
        QtMocHelpers::MethodData<QVariantMap(const QString &, const QString &, const QString &) const>(8, 2, QMC::AccessPublic, 0x80000000 | 6, {{
            { QMetaType::QString, 9 }, { QMetaType::QString, 10 }, { QMetaType::QString, 11 },
        }}),
        // Method 'bluetoothSnapshot'
        QtMocHelpers::MethodData<QVariantMap(bool) const>(12, 2, QMC::AccessPublic, 0x80000000 | 6, {{
            { QMetaType::Bool, 13 },
        }}),
        // Method 'connectBluetoothDevice'
        QtMocHelpers::MethodData<QVariantMap(const QString &, const QString &) const>(14, 2, QMC::AccessPublic, 0x80000000 | 6, {{
            { QMetaType::QString, 15 }, { QMetaType::QString, 16 },
        }}),
        // Method 'displaySnapshot'
        QtMocHelpers::MethodData<QVariantMap() const>(17, 2, QMC::AccessPublic, 0x80000000 | 6),
        // Method 'applyDisplaySettings'
        QtMocHelpers::MethodData<QVariantMap(const QString &, const QString &, double) const>(18, 2, QMC::AccessPublic, 0x80000000 | 6, {{
            { QMetaType::QString, 19 }, { QMetaType::QString, 20 }, { QMetaType::Double, 21 },
        }}),
        // Method 'audioSnapshot'
        QtMocHelpers::MethodData<QVariantMap() const>(22, 2, QMC::AccessPublic, 0x80000000 | 6),
        // Method 'setAudioVolume'
        QtMocHelpers::MethodData<QVariantMap(int) const>(23, 2, QMC::AccessPublic, 0x80000000 | 6, {{
            { QMetaType::Int, 24 },
        }}),
        // Method 'setAudioMuted'
        QtMocHelpers::MethodData<QVariantMap(bool) const>(25, 2, QMC::AccessPublic, 0x80000000 | 6, {{
            { QMetaType::Bool, 26 },
        }}),
        // Method 'setDefaultAudioOutput'
        QtMocHelpers::MethodData<QVariantMap(const QString &) const>(27, 2, QMC::AccessPublic, 0x80000000 | 6, {{
            { QMetaType::QString, 19 },
        }}),
        // Method 'powerSnapshot'
        QtMocHelpers::MethodData<QVariantMap() const>(28, 2, QMC::AccessPublic, 0x80000000 | 6),
        // Method 'setPowerProfile'
        QtMocHelpers::MethodData<QVariantMap(const QString &) const>(29, 2, QMC::AccessPublic, 0x80000000 | 6, {{
            { QMetaType::QString, 30 },
        }}),
        // Method 'inputDevicesSnapshot'
        QtMocHelpers::MethodData<QVariantMap() const>(31, 2, QMC::AccessPublic, 0x80000000 | 6),
        // Method 'applyMouseSettings'
        QtMocHelpers::MethodData<QVariantMap(const QString &, double, bool) const>(32, 2, QMC::AccessPublic, 0x80000000 | 6, {{
            { QMetaType::QString, 33 }, { QMetaType::Double, 34 }, { QMetaType::Bool, 35 },
        }}),
        // Method 'applyTouchpadSettings'
        QtMocHelpers::MethodData<QVariantMap(const QString &, bool, bool, bool, double, bool) const>(36, 2, QMC::AccessPublic, 0x80000000 | 6, {{
            { QMetaType::QString, 33 }, { QMetaType::Bool, 37 }, { QMetaType::Bool, 38 }, { QMetaType::Bool, 39 },
            { QMetaType::Double, 34 }, { QMetaType::Bool, 35 },
        }}),
    };
    QtMocHelpers::UintData qt_properties {
    };
    QtMocHelpers::UintData qt_enums {
    };
    return QtMocHelpers::metaObjectData<SettingsBridge, qt_meta_tag_ZN14SettingsBridgeE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums);
}
Q_CONSTINIT const QMetaObject SettingsBridge::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN14SettingsBridgeE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN14SettingsBridgeE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN14SettingsBridgeE_t>.metaTypes,
    nullptr
} };

void SettingsBridge::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<SettingsBridge *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: { bool _r = _t->openDetailedSettings();
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 1: { QVariantList _r = _t->backendReadiness();
            if (_a[0]) *reinterpret_cast<QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 2: { QVariantMap _r = _t->systemInfo();
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 3: { QVariantMap _r = _t->networkSnapshot();
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 4: { QVariantMap _r = _t->connectToWifi((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[3])));
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 5: { QVariantMap _r = _t->bluetoothSnapshot((*reinterpret_cast<std::add_pointer_t<bool>>(_a[1])));
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 6: { QVariantMap _r = _t->connectBluetoothDevice((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[2])));
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 7: { QVariantMap _r = _t->displaySnapshot();
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 8: { QVariantMap _r = _t->applyDisplaySettings((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<double>>(_a[3])));
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 9: { QVariantMap _r = _t->audioSnapshot();
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 10: { QVariantMap _r = _t->setAudioVolume((*reinterpret_cast<std::add_pointer_t<int>>(_a[1])));
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 11: { QVariantMap _r = _t->setAudioMuted((*reinterpret_cast<std::add_pointer_t<bool>>(_a[1])));
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 12: { QVariantMap _r = _t->setDefaultAudioOutput((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 13: { QVariantMap _r = _t->powerSnapshot();
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 14: { QVariantMap _r = _t->setPowerProfile((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 15: { QVariantMap _r = _t->inputDevicesSnapshot();
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 16: { QVariantMap _r = _t->applyMouseSettings((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<double>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<bool>>(_a[3])));
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 17: { QVariantMap _r = _t->applyTouchpadSettings((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<bool>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<bool>>(_a[3])),(*reinterpret_cast<std::add_pointer_t<bool>>(_a[4])),(*reinterpret_cast<std::add_pointer_t<double>>(_a[5])),(*reinterpret_cast<std::add_pointer_t<bool>>(_a[6])));
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        default: ;
        }
    }
}

const QMetaObject *SettingsBridge::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *SettingsBridge::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN14SettingsBridgeE_t>.strings))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int SettingsBridge::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 18)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 18;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 18)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 18;
    }
    return _id;
}
QT_WARNING_POP
