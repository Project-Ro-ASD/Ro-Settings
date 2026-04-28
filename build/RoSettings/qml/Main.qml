import QtQuick
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

Kirigami.ApplicationWindow {
    id: root

    visible: true
    width: 1180
    height: 740
    minimumWidth: 920
    minimumHeight: 600
    title: "Ro Tez Ayarlar"

    property bool sidebarPinned: false
    property bool sidebarHovered: false
    readonly property bool sidebarExpanded: sidebarPinned || sidebarHovered
    readonly property int sidebarCollapsedWidth: 78
    readonly property int sidebarExpandedWidth: 296

    property string selectedPageId: "wifiEthernet"
    property string selectedPageTitle: "Wi-Fi & Ethernet"
    property var readinessItems: []
    property var currentSystemInfo: ({})
    property var currentNetworkSnapshot: ({
        available: false,
        wifiAvailable: false,
        wifiRadioEnabled: true,
        ethernetConnected: false,
        ethernetDevice: "-",
        wifiNetworks: [],
        wifiCount: 0,
        error: ""
    })
    property var currentBluetoothSnapshot: ({
        available: false,
        powered: false,
        discovering: false,
        deviceCount: 0,
        devices: [],
        error: ""
    })
    property var currentDisplaySnapshot: ({
        available: false,
        outputs: [],
        outputCount: 0,
        error: ""
    })
    property var currentAudioSnapshot: ({
        available: false,
        backend: "",
        outputs: [],
        outputCount: 0,
        defaultOutputId: "",
        volumePercent: 0,
        muted: false,
        error: ""
    })
    property var currentPowerSnapshot: ({
        available: false,
        backend: "",
        activeProfile: "balanced",
        profiles: [],
        error: ""
    })
    property var currentInputSnapshot: ({
        available: false,
        mouseDevices: [],
        touchpadDevices: [],
        mouseCount: 0,
        touchpadCount: 0,
        error: ""
    })
    property var selectedWifiEntry: ({})
    property var selectedBluetoothEntry: ({})
    property string wifiConnectionMessage: ""
    property bool wifiConnectionSuccess: false
    property bool showWifiPassword: false
    property bool bluetoothShowPinInput: false
    property string bluetoothDialogMessage: ""
    property string bluetoothConnectionMessage: ""
    property bool bluetoothConnectionSuccess: false
    property string selectedDisplayOutputId: ""
    property string selectedDisplayResolution: ""
    property string selectedDisplayRefresh: ""
    property string selectedDisplayScale: "1"
    property var displayResolutionOptions: []
    property var displayRefreshOptions: []
    readonly property var displayScaleOptions: ["1", "1.25", "1.5", "1.75", "2"]
    property string displayApplyMessage: ""
    property bool displayApplySuccess: false
    property int pendingAudioVolumePercent: 0
    property bool pendingAudioMuted: false
    property string selectedAudioOutputId: ""
    property int selectedEqualizerPresetIndex: 0
    readonly property var audioEqualizerPresets: ["Flat", "Muzik", "Film", "Konusma", "Bass Boost"]
    property string audioActionMessage: ""
    property bool audioActionSuccess: false
    property string selectedPowerProfileId: ""
    property string powerActionMessage: ""
    property bool powerActionSuccess: false
    property string selectedMouseDeviceId: ""
    property int mousePointerSpeedValue: 0
    property bool mouseAccelerationEnabled: true
    property string selectedTouchpadDeviceId: ""
    property bool touchpadEnabled: true
    property bool touchpadTapToClick: false
    property bool touchpadDisableWhileTyping: false
    property int touchpadPointerSpeedValue: 0
    property bool touchpadAccelerationEnabled: true
    property string inputActionMessage: ""
    property bool inputActionSuccess: false

    readonly property var pageSummaries: ({
        "wifiEthernet": "Kablolu durum, Wi-Fi tarama ve baglanti akisi",
        "bluetooth": "Cihaz tarama, eslestirme ve baglanti akisi",
        "generalTheme": "Tema ayarlari Phase 3 ile acilacak",
        "wallpaper": "Duvar kagidi ayarlari Phase 3 ile acilacak",
        "displays": "Monitor secimi, cozunurluk, olcek ve Hz",
        "sound": "Ses seviyesi ve cikis cihazi secimi",
        "power": "Guc profili secimi: tasarruf / dengeli / performans",
        "mouseTouchpad": "Temel fare ve touchpad ayarlari",
        "aboutSystem": "Sistem bilgileri ve surum ozetleri"
    })

    property var navigationSections: [
        {
            title: "Bağlantılar",
            entries: [
                { id: "wifiEthernet", title: "Wi-Fi & Ethernet", icon: "network-wireless" },
                { id: "bluetooth", title: "Bluetooth", icon: "preferences-system-bluetooth" }
            ]
        },
        {
            title: "Temalar",
            entries: [
                { id: "generalTheme", title: "Genel Tema", icon: "preferences-desktop-theme-global" },
                { id: "wallpaper", title: "Duvar Kağıdı", icon: "preferences-desktop-wallpaper" }
            ]
        },
        {
            title: "Sistem",
            entries: [
                { id: "displays", title: "Ekranlar", icon: "video-display" },
                { id: "sound", title: "Ses", icon: "audio-volume-high" },
                { id: "power", title: "Güç Yönetimi", icon: "battery" }
            ]
        },
        {
            title: "Cihazlar",
            entries: [
                { id: "mouseTouchpad", title: "Fare ve Dokunmatik Yüzey", icon: "input-mouse" }
            ]
        },
        {
            title: "Hakkında",
            entries: [
                { id: "aboutSystem", title: "Sistem", icon: "computer" }
            ]
        }
    ]

    function selectPage(entry) {
        selectedPageId = entry.id
        selectedPageTitle = entry.title

        if (entry.id === "wifiEthernet") {
            refreshNetworkData()
        } else if (entry.id === "bluetooth") {
            refreshBluetoothData(true)
        } else if (entry.id === "displays") {
            refreshDisplayData()
        } else if (entry.id === "sound") {
            refreshAudioData()
        } else if (entry.id === "power") {
            refreshPowerData()
        } else if (entry.id === "mouseTouchpad") {
            refreshInputData()
        } else if (entry.id === "aboutSystem") {
            refreshRuntimeData()
        }
    }

    function refreshRuntimeData() {
        readinessItems = settingsBridge.backendReadiness()
        currentSystemInfo = settingsBridge.systemInfo()
    }

    function refreshNetworkData() {
        currentNetworkSnapshot = settingsBridge.networkSnapshot()
    }

    function refreshBluetoothData(triggerScan) {
        currentBluetoothSnapshot = settingsBridge.bluetoothSnapshot(Boolean(triggerScan))
    }

    function refreshDisplayData() {
        currentDisplaySnapshot = settingsBridge.displaySnapshot()
        ensureSelectedDisplayOutput()
    }

    function refreshAudioData() {
        currentAudioSnapshot = settingsBridge.audioSnapshot()
        pendingAudioVolumePercent = Number(safeValue(currentAudioSnapshot.volumePercent, 0))
        pendingAudioMuted = Boolean(safeValue(currentAudioSnapshot.muted, false))
        ensureSelectedAudioOutput()
    }

    function refreshPowerData() {
        currentPowerSnapshot = settingsBridge.powerSnapshot()
        selectedPowerProfileId = String(safeValue(currentPowerSnapshot.activeProfile, "balanced"))
    }

    function refreshInputData() {
        currentInputSnapshot = settingsBridge.inputDevicesSnapshot()
        ensureSelectedMouseDevice()
        ensureSelectedTouchpadDevice()
    }

    function safeValue(value, fallbackValue) {
        return (value === undefined || value === null) ? fallbackValue : value
    }

    function wifiIsEnterprise(security) {
        const normalized = String(safeValue(security, "")).toUpperCase()
        return normalized.indexOf("802.1X") >= 0
               || normalized.indexOf("WPA-EAP") >= 0
               || normalized.indexOf("EAP") >= 0
               || normalized.indexOf("ENTERPRISE") >= 0
    }

    function wifiIsOpen(security) {
        const normalized = String(safeValue(security, "")).trim().toUpperCase()
        return normalized.length === 0
               || normalized === "-"
               || normalized === "--"
               || normalized === "NONE"
               || normalized === "OPEN"
    }

    function wifiNeedsPassword(security) {
        if (wifiIsEnterprise(security)) {
            return false
        }
        return !wifiIsOpen(security)
    }

    function openWifiDialog(network) {
        selectedWifiEntry = network
        wifiConnectionMessage = ""
        wifiConnectionSuccess = false
        showWifiPassword = false
        wifiPasswordField.text = ""
        wifiConnectDialog.open()
    }

    function connectSelectedWifi() {
        const ssid = String(safeValue(selectedWifiEntry.ssid, ""))
        const security = String(safeValue(selectedWifiEntry.security, ""))
        const password = wifiNeedsPassword(security) ? wifiPasswordField.text : ""
        const result = settingsBridge.connectToWifi(ssid, password, security)

        wifiConnectionSuccess = Boolean(result.success)
        wifiConnectionMessage = String(safeValue(result.message, "Baglanti sonucu alinamadi."))
        wifiConnectResultDialog.open()

        if (wifiConnectionSuccess) {
            wifiConnectDialog.close()
            refreshNetworkData()
        }
    }

    function openBluetoothDialog(device) {
        selectedBluetoothEntry = device
        bluetoothShowPinInput = false
        bluetoothDialogMessage = ""
        bluetoothConnectionMessage = ""
        bluetoothConnectionSuccess = false
        bluetoothPinField.text = ""
        bluetoothConnectDialog.open()
    }

    function connectSelectedBluetooth() {
        const address = String(safeValue(selectedBluetoothEntry.address, ""))
        const pin = bluetoothShowPinInput ? bluetoothPinField.text : ""
        const result = settingsBridge.connectBluetoothDevice(address, pin)
        const pinRequired = Boolean(safeValue(result.pinRequired, false))
        const message = String(safeValue(result.message, "Bluetooth islem sonucu alinamadi."))

        if (pinRequired && !bluetoothShowPinInput) {
            bluetoothShowPinInput = true
            bluetoothDialogMessage = message
            bluetoothPinField.forceActiveFocus()
            return
        }

        bluetoothConnectionSuccess = Boolean(result.success)
        bluetoothConnectionMessage = message
        bluetoothConnectResultDialog.open()

        if (bluetoothConnectionSuccess) {
            bluetoothConnectDialog.close()
            refreshBluetoothData(false)
        }
    }

    function displayOutputs() {
        return safeValue(currentDisplaySnapshot.outputs, [])
    }

    function displayModeParts(modeLabel) {
        const label = String(safeValue(modeLabel, ""))
        const atIndex = label.indexOf("@")
        if (atIndex < 0) {
            return { resolution: label, refresh: "" }
        }
        return {
            resolution: label.substring(0, atIndex),
            refresh: label.substring(atIndex + 1)
        }
    }

    function findDisplayOutputById(outputId) {
        const outputs = displayOutputs()
        for (let i = 0; i < outputs.length; i += 1) {
            const output = outputs[i]
            if (String(safeValue(output.id, "")) === String(outputId)) {
                return output
            }
        }
        return null
    }

    function selectedDisplayOutput() {
        return findDisplayOutputById(selectedDisplayOutputId)
    }

    function updateDisplayOptionModels() {
        const output = selectedDisplayOutput()
        if (!output) {
            displayResolutionOptions = []
            displayRefreshOptions = []
            selectedDisplayResolution = ""
            selectedDisplayRefresh = ""
            return
        }

        const modes = safeValue(output.modes, [])
        const resolutions = []
        for (let i = 0; i < modes.length; i += 1) {
            const resolution = String(safeValue(modes[i].resolution, ""))
            if (resolution.length === 0) {
                continue
            }
            if (resolutions.indexOf(resolution) < 0) {
                resolutions.push(resolution)
            }
        }
        displayResolutionOptions = resolutions

        if (resolutions.length === 0) {
            selectedDisplayResolution = ""
            displayRefreshOptions = []
            selectedDisplayRefresh = ""
            return
        }

        if (resolutions.indexOf(selectedDisplayResolution) < 0) {
            selectedDisplayResolution = resolutions[0]
        }

        const refreshes = []
        for (let i = 0; i < modes.length; i += 1) {
            const mode = modes[i]
            if (String(safeValue(mode.resolution, "")) !== selectedDisplayResolution) {
                continue
            }
            const refresh = String(safeValue(mode.refresh, ""))
            if (refresh.length === 0) {
                continue
            }
            if (refreshes.indexOf(refresh) < 0) {
                refreshes.push(refresh)
            }
        }
        displayRefreshOptions = refreshes
        if (refreshes.length === 0) {
            selectedDisplayRefresh = ""
            return
        }
        if (refreshes.indexOf(selectedDisplayRefresh) < 0) {
            selectedDisplayRefresh = refreshes[0]
        }
    }

    function selectDisplayOutput(output) {
        if (!output) {
            return
        }

        selectedDisplayOutputId = String(safeValue(output.id, ""))
        const currentMode = String(safeValue(output.currentMode, ""))
        const modeParts = displayModeParts(currentMode)
        selectedDisplayResolution = modeParts.resolution
        selectedDisplayRefresh = modeParts.refresh

        const scaleValue = Number(safeValue(output.scale, 1.0))
        if (isNaN(scaleValue) || scaleValue <= 0) {
            selectedDisplayScale = "1"
        } else {
            selectedDisplayScale = String(scaleValue)
        }

        displayApplyMessage = ""
        displayApplySuccess = false
        updateDisplayOptionModels()
    }

    function ensureSelectedDisplayOutput() {
        const outputs = displayOutputs()
        if (outputs.length === 0) {
            selectedDisplayOutputId = ""
            updateDisplayOptionModels()
            return
        }

        if (selectedDisplayOutputId.length === 0 || !findDisplayOutputById(selectedDisplayOutputId)) {
            selectDisplayOutput(outputs[0])
            return
        }

        const output = findDisplayOutputById(selectedDisplayOutputId)
        if (output) {
            const scaleValue = Number(safeValue(output.scale, 1.0))
            selectedDisplayScale = isNaN(scaleValue) || scaleValue <= 0 ? "1" : String(scaleValue)
        }
        updateDisplayOptionModels()
    }

    function applySelectedDisplaySettings() {
        const output = selectedDisplayOutput()
        if (!output) {
            displayApplySuccess = false
            displayApplyMessage = "Gecerli bir ekran secimi yok."
            displayApplyResultDialog.open()
            return
        }

        const modes = safeValue(output.modes, [])
        let modeLabel = ""
        for (let i = 0; i < modes.length; i += 1) {
            const mode = modes[i]
            if (String(safeValue(mode.resolution, "")) !== selectedDisplayResolution) {
                continue
            }
            if (String(safeValue(mode.refresh, "")) !== selectedDisplayRefresh) {
                continue
            }
            modeLabel = String(safeValue(mode.label, ""))
            break
        }

        if (modeLabel.length === 0 && modes.length > 0) {
            modeLabel = String(safeValue(modes[0].label, ""))
        }

        const scale = Number(selectedDisplayScale)
        const result = settingsBridge.applyDisplaySettings(
            String(safeValue(output.id, "")),
            modeLabel,
            isNaN(scale) ? 1.0 : scale
        )

        displayApplySuccess = Boolean(safeValue(result.success, false))
        displayApplyMessage = String(safeValue(result.message, "Ekran ayarlari uygulanamadi."))
        displayApplyResultDialog.open()

        if (displayApplySuccess) {
            refreshDisplayData()
        }
    }

    function audioOutputs() {
        return safeValue(currentAudioSnapshot.outputs, [])
    }

    function findAudioOutputById(outputId) {
        const outputs = audioOutputs()
        for (let i = 0; i < outputs.length; i += 1) {
            if (String(safeValue(outputs[i].id, "")) === String(outputId)) {
                return outputs[i]
            }
        }
        return null
    }

    function ensureSelectedAudioOutput() {
        const outputs = audioOutputs()
        if (outputs.length === 0) {
            selectedAudioOutputId = ""
            return
        }

        if (selectedAudioOutputId.length > 0 && findAudioOutputById(selectedAudioOutputId)) {
            return
        }

        const defaultId = String(safeValue(currentAudioSnapshot.defaultOutputId, ""))
        if (defaultId.length > 0 && findAudioOutputById(defaultId)) {
            selectedAudioOutputId = defaultId
            return
        }

        selectedAudioOutputId = String(safeValue(outputs[0].id, ""))
    }

    function selectedAudioOutputIndex() {
        const outputs = audioOutputs()
        for (let i = 0; i < outputs.length; i += 1) {
            if (String(safeValue(outputs[i].id, "")) === selectedAudioOutputId) {
                return i
            }
        }
        return outputs.length > 0 ? 0 : -1
    }

    function applyAudioVolume() {
        const result = settingsBridge.setAudioVolume(Math.round(Number(pendingAudioVolumePercent)))
        audioActionSuccess = Boolean(safeValue(result.success, false))
        audioActionMessage = String(safeValue(result.message, "Ses seviyesi uygulanamadi."))
        audioActionResultDialog.open()
        refreshAudioData()
    }

    function applyAudioMute() {
        const result = settingsBridge.setAudioMuted(Boolean(pendingAudioMuted))
        audioActionSuccess = Boolean(safeValue(result.success, false))
        audioActionMessage = String(safeValue(result.message, "Sessiz ayari uygulanamadi."))
        audioActionResultDialog.open()
        refreshAudioData()
    }

    function applyAudioOutputSelection() {
        if (selectedAudioOutputId.length === 0) {
            audioActionSuccess = false
            audioActionMessage = "Gecerli bir ses cikisi secilmedi."
            audioActionResultDialog.open()
            return
        }

        const result = settingsBridge.setDefaultAudioOutput(selectedAudioOutputId)
        audioActionSuccess = Boolean(safeValue(result.success, false))
        audioActionMessage = String(safeValue(result.message, "Ses cikisi degistirilemedi."))
        audioActionResultDialog.open()
        refreshAudioData()
    }

    function powerProfiles() {
        return safeValue(currentPowerSnapshot.profiles, [])
    }

    function applyPowerProfile(profileId) {
        const result = settingsBridge.setPowerProfile(String(profileId))
        powerActionSuccess = Boolean(safeValue(result.success, false))
        powerActionMessage = String(safeValue(result.message, "Guc profili degistirilemedi."))
        powerActionResultDialog.open()
        refreshPowerData()
    }

    function mouseDevices() {
        return safeValue(currentInputSnapshot.mouseDevices, [])
    }

    function touchpadDevices() {
        return safeValue(currentInputSnapshot.touchpadDevices, [])
    }

    function findMouseDeviceById(deviceId) {
        const devices = mouseDevices()
        for (let i = 0; i < devices.length; i += 1) {
            if (String(safeValue(devices[i].id, "")) === String(deviceId)) {
                return devices[i]
            }
        }
        return null
    }

    function selectedMouseDevice() {
        return findMouseDeviceById(selectedMouseDeviceId)
    }

    function findTouchpadDeviceById(deviceId) {
        const devices = touchpadDevices()
        for (let i = 0; i < devices.length; i += 1) {
            if (String(safeValue(devices[i].id, "")) === String(deviceId)) {
                return devices[i]
            }
        }
        return null
    }

    function selectedTouchpadDevice() {
        return findTouchpadDeviceById(selectedTouchpadDeviceId)
    }

    function selectedMouseIndex() {
        const devices = mouseDevices()
        for (let i = 0; i < devices.length; i += 1) {
            if (String(safeValue(devices[i].id, "")) === selectedMouseDeviceId) {
                return i
            }
        }
        return devices.length > 0 ? 0 : -1
    }

    function selectedTouchpadIndex() {
        const devices = touchpadDevices()
        for (let i = 0; i < devices.length; i += 1) {
            if (String(safeValue(devices[i].id, "")) === selectedTouchpadDeviceId) {
                return i
            }
        }
        return devices.length > 0 ? 0 : -1
    }

    function syncMouseControlsFromSelection() {
        const device = selectedMouseDevice()
        if (!device) {
            mousePointerSpeedValue = 0
            mouseAccelerationEnabled = true
            return
        }

        mousePointerSpeedValue = Math.round(Number(safeValue(device.pointerAcceleration, 0.0)) * 100)
        const adaptiveSupported = Boolean(safeValue(device.supportsPointerAccelerationProfileAdaptive, false))
        if (adaptiveSupported) {
            mouseAccelerationEnabled = Boolean(safeValue(device.pointerAccelerationProfileAdaptive, true))
        } else {
            mouseAccelerationEnabled = true
        }
    }

    function syncTouchpadControlsFromSelection() {
        const device = selectedTouchpadDevice()
        if (!device) {
            touchpadEnabled = true
            touchpadTapToClick = false
            touchpadDisableWhileTyping = false
            touchpadPointerSpeedValue = 0
            touchpadAccelerationEnabled = true
            return
        }

        touchpadEnabled = Boolean(safeValue(device.enabled, true))
        touchpadTapToClick = Boolean(safeValue(device.tapToClick, false))
        touchpadDisableWhileTyping = Boolean(safeValue(device.disableWhileTyping, false))
        touchpadPointerSpeedValue = Math.round(Number(safeValue(device.pointerAcceleration, 0.0)) * 100)
        const adaptiveSupported = Boolean(safeValue(device.supportsPointerAccelerationProfileAdaptive, false))
        if (adaptiveSupported) {
            touchpadAccelerationEnabled = Boolean(safeValue(device.pointerAccelerationProfileAdaptive, true))
        } else {
            touchpadAccelerationEnabled = true
        }
    }

    function ensureSelectedMouseDevice() {
        const devices = mouseDevices()
        if (devices.length === 0) {
            selectedMouseDeviceId = ""
            syncMouseControlsFromSelection()
            return
        }

        if (selectedMouseDeviceId.length > 0 && findMouseDeviceById(selectedMouseDeviceId)) {
            syncMouseControlsFromSelection()
            return
        }

        selectedMouseDeviceId = String(safeValue(devices[0].id, ""))
        syncMouseControlsFromSelection()
    }

    function ensureSelectedTouchpadDevice() {
        const devices = touchpadDevices()
        if (devices.length === 0) {
            selectedTouchpadDeviceId = ""
            syncTouchpadControlsFromSelection()
            return
        }

        if (selectedTouchpadDeviceId.length > 0 && findTouchpadDeviceById(selectedTouchpadDeviceId)) {
            syncTouchpadControlsFromSelection()
            return
        }

        selectedTouchpadDeviceId = String(safeValue(devices[0].id, ""))
        syncTouchpadControlsFromSelection()
    }

    function applyMouseSettingsAction() {
        if (selectedMouseDeviceId.length === 0) {
            inputActionSuccess = false
            inputActionMessage = "Gecerli bir fare secimi yok."
            inputActionResultDialog.open()
            return
        }

        const result = settingsBridge.applyMouseSettings(
            selectedMouseDeviceId,
            Number(mousePointerSpeedValue) / 100.0,
            Boolean(mouseAccelerationEnabled)
        )
        inputActionSuccess = Boolean(safeValue(result.success, false))
        inputActionMessage = String(safeValue(result.message, "Fare ayarlari uygulanamadi."))
        inputActionResultDialog.open()
        refreshInputData()
    }

    function applyTouchpadSettingsAction() {
        if (selectedTouchpadDeviceId.length === 0) {
            inputActionSuccess = false
            inputActionMessage = "Gecerli bir dokunmatik yuzey secimi yok."
            inputActionResultDialog.open()
            return
        }

        const result = settingsBridge.applyTouchpadSettings(
            selectedTouchpadDeviceId,
            Boolean(touchpadEnabled),
            Boolean(touchpadTapToClick),
            Boolean(touchpadDisableWhileTyping),
            Number(touchpadPointerSpeedValue) / 100.0,
            Boolean(touchpadAccelerationEnabled)
        )
        inputActionSuccess = Boolean(safeValue(result.success, false))
        inputActionMessage = String(safeValue(result.message, "Dokunmatik yuzey ayarlari uygulanamadi."))
        inputActionResultDialog.open()
        refreshInputData()
    }

    Component.onCompleted: {
        refreshRuntimeData()
        refreshNetworkData()
        refreshBluetoothData(false)
        refreshDisplayData()
        refreshAudioData()
        refreshPowerData()
        refreshInputData()
    }

    QQC2.Dialog {
        id: detailSettingsErrorDialog
        modal: true
        title: "Hata"
        standardButtons: QQC2.Dialog.Ok

        contentItem: QQC2.Label {
            text: "Detaylı Ayarlar açılamadı. Lütfen systemsettings kurulumunu kontrol edin."
            wrapMode: Text.WordWrap
        }
    }

    QQC2.Dialog {
        id: wifiConnectDialog
        modal: true
        title: "Wi-Fi Baglantisi"
        width: 430
        onOpened: {
            if (root.wifiNeedsPassword(root.selectedWifiEntry.security)) {
                wifiPasswordField.forceActiveFocus()
            }
        }

        contentItem: Column {
            width: 390
            spacing: 10

            QQC2.Label {
                text: "Ag: " + String(safeValue(root.selectedWifiEntry.ssid, "-"))
                font.weight: Font.Medium
            }

            QQC2.Label {
                text: "Guvenlik: " + String(safeValue(root.selectedWifiEntry.security, "-"))
                color: Kirigami.Theme.disabledTextColor
            }

            QQC2.Label {
                visible: root.wifiIsEnterprise(root.selectedWifiEntry.security)
                width: parent.width
                wrapMode: Text.WordWrap
                color: "#B26A00"
                text: "802.1X / Enterprise aglar bir sonraki fazda eklenecek."
            }

            QQC2.TextField {
                id: wifiPasswordField
                visible: root.wifiNeedsPassword(root.selectedWifiEntry.security)
                width: parent.width
                placeholderText: "Wi-Fi sifresi"
                echoMode: root.showWifiPassword ? TextInput.Normal : TextInput.Password
                onAccepted: root.connectSelectedWifi()
            }

            QQC2.CheckBox {
                visible: root.wifiNeedsPassword(root.selectedWifiEntry.security)
                text: "Sifreyi goster"
                checked: root.showWifiPassword
                onToggled: root.showWifiPassword = checked
            }
        }

        footer: Item {
            implicitHeight: 58

            Row {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.rightMargin: 12
                spacing: 8

                QQC2.Button {
                    text: "Vazgec"
                    onClicked: wifiConnectDialog.close()
                }

                QQC2.Button {
                    text: "Baglan"
                    enabled: !root.wifiIsEnterprise(root.selectedWifiEntry.security)
                             && (!root.wifiNeedsPassword(root.selectedWifiEntry.security)
                                 || wifiPasswordField.text.length > 0)
                    onClicked: root.connectSelectedWifi()
                }
            }
        }
    }

    QQC2.Dialog {
        id: wifiConnectResultDialog
        modal: true
        title: root.wifiConnectionSuccess ? "Baglanti Basarili" : "Baglanti Hatasi"
        standardButtons: QQC2.Dialog.Ok

        contentItem: QQC2.Label {
            width: 420
            wrapMode: Text.WordWrap
            text: root.wifiConnectionMessage
        }
    }

    QQC2.Dialog {
        id: bluetoothConnectDialog
        modal: true
        title: "Bluetooth Baglantisi"
        width: 430
        onOpened: {
            if (root.bluetoothShowPinInput) {
                bluetoothPinField.forceActiveFocus()
            }
        }

        contentItem: Column {
            width: 390
            spacing: 10

            QQC2.Label {
                text: "Cihaz: " + String(safeValue(root.selectedBluetoothEntry.name, "-"))
                font.weight: Font.Medium
            }

            QQC2.Label {
                text: "Adres: " + String(safeValue(root.selectedBluetoothEntry.address, "-"))
                color: Kirigami.Theme.disabledTextColor
            }

            QQC2.Label {
                visible: root.bluetoothDialogMessage.length > 0
                width: parent.width
                wrapMode: Text.WordWrap
                color: "#B26A00"
                text: root.bluetoothDialogMessage
            }

            QQC2.TextField {
                id: bluetoothPinField
                visible: root.bluetoothShowPinInput
                width: parent.width
                placeholderText: "Bluetooth PIN / Passkey"
                echoMode: TextInput.Password
                onAccepted: root.connectSelectedBluetooth()
            }
        }

        footer: Item {
            implicitHeight: 58

            Row {
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                anchors.rightMargin: 12
                spacing: 8

                QQC2.Button {
                    text: "Vazgec"
                    onClicked: bluetoothConnectDialog.close()
                }

                QQC2.Button {
                    text: "Baglan"
                    enabled: !root.bluetoothShowPinInput || bluetoothPinField.text.length > 0
                    onClicked: root.connectSelectedBluetooth()
                }
            }
        }
    }

    QQC2.Dialog {
        id: bluetoothConnectResultDialog
        modal: true
        title: root.bluetoothConnectionSuccess ? "Bluetooth Baglandi" : "Bluetooth Hatasi"
        standardButtons: QQC2.Dialog.Ok

        contentItem: QQC2.Label {
            width: 420
            wrapMode: Text.WordWrap
            text: root.bluetoothConnectionMessage
        }
    }

    QQC2.Dialog {
        id: displayApplyResultDialog
        modal: true
        title: root.displayApplySuccess ? "Ekran Ayari Uygulandi" : "Ekran Ayari Hatasi"
        standardButtons: QQC2.Dialog.Ok

        contentItem: QQC2.Label {
            width: 420
            wrapMode: Text.WordWrap
            text: root.displayApplyMessage
        }
    }

    QQC2.Dialog {
        id: audioActionResultDialog
        modal: true
        title: root.audioActionSuccess ? "Ses Ayari Uygulandi" : "Ses Ayari Hatasi"
        standardButtons: QQC2.Dialog.Ok

        contentItem: QQC2.Label {
            width: 420
            wrapMode: Text.WordWrap
            text: root.audioActionMessage
        }
    }

    QQC2.Dialog {
        id: powerActionResultDialog
        modal: true
        title: root.powerActionSuccess ? "Guc Profili Uygulandi" : "Guc Profili Hatasi"
        standardButtons: QQC2.Dialog.Ok

        contentItem: QQC2.Label {
            width: 420
            wrapMode: Text.WordWrap
            text: root.powerActionMessage
        }
    }

    QQC2.Dialog {
        id: inputActionResultDialog
        modal: true
        title: root.inputActionSuccess ? "Ayar Uygulandi" : "Ayar Hatasi"
        standardButtons: QQC2.Dialog.Ok

        contentItem: QQC2.Label {
            width: 420
            wrapMode: Text.WordWrap
            text: root.inputActionMessage
        }
    }

    Rectangle {
        anchors.fill: parent
        color: Kirigami.Theme.alternateBackgroundColor
    }

    Rectangle {
        id: sidebar
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: root.sidebarExpanded ? root.sidebarExpandedWidth : root.sidebarCollapsedWidth
        color: Kirigami.Theme.backgroundColor
        border.color: Qt.rgba(0.0, 0.0, 0.0, 0.12)

        Behavior on width {
            NumberAnimation {
                duration: 170
                easing.type: Easing.InOutCubic
            }
        }

        HoverHandler {
            onHoveredChanged: root.sidebarHovered = hovered
        }

        QQC2.ScrollView {
            id: navigationScroll
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: sidebarFooter.top
            anchors.margins: 10
            clip: true

            Column {
                width: navigationScroll.availableWidth
                spacing: 10

                Repeater {
                    model: root.navigationSections

                    delegate: Column {
                        width: parent.width
                        spacing: 2
                        property var sectionModel: modelData

                        QQC2.Label {
                            width: parent.width
                            text: sectionModel.title
                            visible: root.sidebarExpanded
                            color: Kirigami.Theme.disabledTextColor
                            font.pixelSize: 12
                            font.weight: Font.Medium
                            leftPadding: 8
                            topPadding: 4
                            bottomPadding: 4
                        }

                        Repeater {
                            model: sectionModel.entries

                            delegate: QQC2.ItemDelegate {
                                required property var modelData
                                property var entry: modelData

                                width: parent.width
                                text: entry.title
                                icon.name: entry.icon
                                display: root.sidebarExpanded
                                         ? QQC2.AbstractButton.TextBesideIcon
                                         : QQC2.AbstractButton.IconOnly
                                highlighted: root.selectedPageId === entry.id
                                padding: 10

                                QQC2.ToolTip.visible: hovered && !root.sidebarExpanded
                                QQC2.ToolTip.text: entry.title
                                QQC2.ToolTip.delay: 350

                                onClicked: root.selectPage(entry)
                            }
                        }
                    }
                }
            }
        }

        Rectangle {
            id: sidebarFooter
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: root.sidebarExpanded ? 116 : 98
            color: "transparent"
            border.color: Qt.rgba(0.0, 0.0, 0.0, 0.08)
            border.width: 1

            Column {
                anchors.fill: parent
                anchors.margins: 10
                spacing: 8

                QQC2.ToolButton {
                    id: pinButton
                    width: parent.width
                    checkable: true
                    checked: root.sidebarPinned
                    text: checked ? "Sidebar Sabit" : "Sidebar Sabitle"
                    icon.name: checked ? "object-locked" : "object-unlocked"
                    display: root.sidebarExpanded
                             ? QQC2.AbstractButton.TextBesideIcon
                             : QQC2.AbstractButton.IconOnly

                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.text: checked ? "Sidebar sabit. Tıklayarak serbest bırak." : "Sidebar sabit değil. Tıklayarak sabitle."

                    onToggled: root.sidebarPinned = checked
                }

                QQC2.Button {
                    id: detailedSettingsButton
                    width: parent.width
                    text: "Detaylı Ayarlar"
                    icon.name: "configure"
                    display: root.sidebarExpanded
                             ? QQC2.AbstractButton.TextBesideIcon
                             : QQC2.AbstractButton.IconOnly

                    QQC2.ToolTip.visible: hovered && !root.sidebarExpanded
                    QQC2.ToolTip.text: "Detaylı Ayarlar"

                    onClicked: {
                        const opened = settingsBridge.openDetailedSettings()
                        if (!opened) {
                            detailSettingsErrorDialog.open()
                        }
                    }
                }
            }
        }
    }

    Rectangle {
        id: mainPanel
        anchors.top: parent.top
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.left: sidebar.right
        color: Kirigami.Theme.alternateBackgroundColor

        Column {
            anchors.fill: parent
            anchors.margins: 28
            spacing: 14

            Row {
                width: parent.width
                spacing: 12

                QQC2.Label {
                    width: Math.max(parent.width - refreshButton.implicitWidth - 24, 240)
                    text: selectedPageTitle
                    font.pixelSize: 28
                    font.weight: Font.DemiBold
                    color: Kirigami.Theme.textColor
                    elide: Text.ElideRight
                }

                QQC2.ToolButton {
                    id: refreshButton
                    icon.name: "view-refresh"
                    display: QQC2.AbstractButton.IconOnly
                    QQC2.ToolTip.visible: hovered
                    QQC2.ToolTip.text: "Durum verisini yenile"
                    onClicked: {
                        refreshRuntimeData()
                        if (root.selectedPageId === "wifiEthernet") {
                            refreshNetworkData()
                        } else if (root.selectedPageId === "bluetooth") {
                            refreshBluetoothData(true)
                        } else if (root.selectedPageId === "displays") {
                            refreshDisplayData()
                        } else if (root.selectedPageId === "sound") {
                            refreshAudioData()
                        } else if (root.selectedPageId === "power") {
                            refreshPowerData()
                        } else if (root.selectedPageId === "mouseTouchpad") {
                            refreshInputData()
                        }
                    }
                }
            }

            QQC2.Label {
                text: safeValue(root.pageSummaries[root.selectedPageId], "Bu bolum sonraki fazda aktif olacak.")
                color: Kirigami.Theme.disabledTextColor
                wrapMode: Text.WordWrap
            }

            Rectangle {
                width: parent.width
                height: Math.max(parent.height - 120, 180)
                radius: 8
                color: Kirigami.Theme.backgroundColor
                border.color: Qt.rgba(0.0, 0.0, 0.0, 0.1)

                Column {
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 12

                    QQC2.Label {
                        text: root.selectedPageId === "aboutSystem"
                              ? "Sistem Ozeti"
                              : root.selectedPageId === "wifiEthernet"
                                ? "Ag Durumu"
                                  : root.selectedPageId === "bluetooth"
                                    ? "Bluetooth Durumu"
                                    : root.selectedPageId === "displays"
                                      ? "Ekran Ayarlari"
                                      : root.selectedPageId === "sound"
                                        ? "Ses Ayarlari"
                                        : root.selectedPageId === "power"
                                          ? "Guc Yonetimi"
                                          : root.selectedPageId === "mouseTouchpad"
                                            ? "Fare ve Dokunmatik Yuzey"
                                : "Backend Hazirlik Durumu"
                        font.pixelSize: 17
                        font.weight: Font.Medium
                    }

                    Repeater {
                        model: (root.selectedPageId === "aboutSystem"
                                || root.selectedPageId === "wifiEthernet"
                                || root.selectedPageId === "bluetooth"
                                || root.selectedPageId === "displays"
                                || root.selectedPageId === "sound"
                                || root.selectedPageId === "power"
                                || root.selectedPageId === "mouseTouchpad")
                               ? []
                               : root.readinessItems

                        delegate: Rectangle {
                            required property var modelData
                            property bool itemHovered: false
                            width: parent.width
                            height: 40
                            radius: 6
                            color: Qt.rgba(0.0, 0.0, 0.0, 0.03)
                            border.color: Qt.rgba(0.0, 0.0, 0.0, 0.08)

                            Row {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                spacing: 10

                                Kirigami.Icon {
                                    width: 18
                                    height: 18
                                    anchors.verticalCenter: parent.verticalCenter
                                    source: modelData.available ? "emblem-default" : "dialog-warning"
                                }

                                QQC2.Label {
                                    width: Math.max(parent.width - statusLabel.implicitWidth - 36, 200)
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: modelData.title
                                    elide: Text.ElideRight
                                }

                                QQC2.Label {
                                    id: statusLabel
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: modelData.available ? "Hazir" : "Eksik"
                                    color: modelData.available ? "#2E7D32" : "#B26A00"
                                    font.weight: Font.Medium
                                }
                            }

                            HoverHandler {
                                onHoveredChanged: parent.itemHovered = hovered
                            }

                            QQC2.ToolTip.visible: itemHovered
                            QQC2.ToolTip.text: modelData.purpose
                        }
                    }

                    Column {
                        visible: root.selectedPageId === "wifiEthernet"
                        width: parent.width
                        spacing: 10

                        Rectangle {
                            width: parent.width
                            height: 42
                            radius: 6
                            color: Qt.rgba(0.0, 0.0, 0.0, 0.03)
                            border.color: Qt.rgba(0.0, 0.0, 0.0, 0.08)

                            Row {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                spacing: 10

                                Kirigami.Icon {
                                    width: 18
                                    height: 18
                                    anchors.verticalCenter: parent.verticalCenter
                                    source: root.currentNetworkSnapshot.ethernetConnected ? "network-wired" : "network-offline"
                                }

                                QQC2.Label {
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: "Kablolu: " + (root.currentNetworkSnapshot.ethernetConnected
                                                         ? "Bagli (" + String(root.currentNetworkSnapshot.ethernetDevice) + ")"
                                                         : "Bagli degil")
                                }
                            }
                        }

                        QQC2.Label {
                            visible: !Boolean(safeValue(root.currentNetworkSnapshot.wifiRadioEnabled, true))
                            width: parent.width
                            wrapMode: Text.WordWrap
                            color: "#B26A00"
                            text: "Wi-Fi kapali gorunuyor. Aglarin listelenmesi icin Wi-Fi acik olmali."
                        }

                        QQC2.Label {
                            text: "Wi-Fi Aglari (" + String(safeValue(root.currentNetworkSnapshot.wifiCount, 0)) + ")"
                            font.weight: Font.Medium
                        }

                        QQC2.Label {
                            visible: String(safeValue(root.currentNetworkSnapshot.error, "")).length > 0
                            width: parent.width
                            wrapMode: Text.WordWrap
                            color: "#B26A00"
                            text: String(safeValue(root.currentNetworkSnapshot.error, ""))
                        }

                        QQC2.ScrollView {
                            width: parent.width
                            height: 250
                            clip: true

                            ListView {
                                width: parent.width
                                height: parent.height
                                spacing: 8
                                model: safeValue(root.currentNetworkSnapshot.wifiNetworks, [])

                                delegate: Rectangle {
                                    required property var modelData
                                    property bool rowHovered: false
                                    width: ListView.view.width
                                    height: 44
                                    radius: 6
                                    color: rowHovered ? Qt.rgba(0.0, 0.0, 0.0, 0.06) : Qt.rgba(0.0, 0.0, 0.0, 0.03)
                                    border.color: Qt.rgba(0.0, 0.0, 0.0, 0.08)

                                    Row {
                                        anchors.fill: parent
                                        anchors.leftMargin: 10
                                        anchors.rightMargin: 10
                                        spacing: 10

                                        Kirigami.Icon {
                                            width: 18
                                            height: 18
                                            anchors.verticalCenter: parent.verticalCenter
                                            source: modelData.active ? "emblem-default" : "network-wireless"
                                        }

                                        QQC2.Label {
                                            width: Math.max(parent.width - 250, 120)
                                            anchors.verticalCenter: parent.verticalCenter
                                            text: String(safeValue(modelData.ssid, "<Gizli Ag>"))
                                            elide: Text.ElideRight
                                        }

                                        QQC2.Label {
                                            width: 64
                                            anchors.verticalCenter: parent.verticalCenter
                                            text: String(safeValue(modelData.signal, 0)) + "%"
                                            horizontalAlignment: Text.AlignRight
                                        }

                                        QQC2.Label {
                                            width: 140
                                            anchors.verticalCenter: parent.verticalCenter
                                            text: String(safeValue(modelData.security, "-"))
                                            elide: Text.ElideRight
                                        }
                                    }

                                    HoverHandler {
                                        onHoveredChanged: parent.rowHovered = hovered
                                    }

                                    TapHandler {
                                        onTapped: root.openWifiDialog(modelData)
                                    }
                                }
                            }
                        }
                    }

                    Column {
                        visible: root.selectedPageId === "bluetooth"
                        width: parent.width
                        spacing: 10

                        Rectangle {
                            width: parent.width
                            height: 46
                            radius: 6
                            color: Qt.rgba(0.0, 0.0, 0.0, 0.03)
                            border.color: Qt.rgba(0.0, 0.0, 0.0, 0.08)

                            Row {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                spacing: 10

                                Kirigami.Icon {
                                    width: 18
                                    height: 18
                                    anchors.verticalCenter: parent.verticalCenter
                                    source: Boolean(safeValue(root.currentBluetoothSnapshot.powered, false))
                                            ? "preferences-system-bluetooth"
                                            : "dialog-warning"
                                }

                                QQC2.Label {
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: Boolean(safeValue(root.currentBluetoothSnapshot.powered, false))
                                          ? "Bluetooth acik"
                                          : "Bluetooth kapali"
                                }

                                QQC2.Label {
                                    anchors.verticalCenter: parent.verticalCenter
                                    color: Kirigami.Theme.disabledTextColor
                                    text: Boolean(safeValue(root.currentBluetoothSnapshot.discovering, false))
                                          ? " | Taranıyor"
                                          : " | Beklemede"
                                }
                            }
                        }

                        Row {
                            spacing: 8

                            QQC2.Button {
                                text: "Tarama Yenile"
                                icon.name: "view-refresh"
                                onClicked: root.refreshBluetoothData(true)
                            }
                        }

                        QQC2.Label {
                            visible: String(safeValue(root.currentBluetoothSnapshot.error, "")).length > 0
                            width: parent.width
                            wrapMode: Text.WordWrap
                            color: "#B26A00"
                            text: String(safeValue(root.currentBluetoothSnapshot.error, ""))
                        }

                        QQC2.Label {
                            text: "Bluetooth Cihazlari (" + String(safeValue(root.currentBluetoothSnapshot.deviceCount, 0)) + ")"
                            font.weight: Font.Medium
                        }

                        QQC2.Label {
                            visible: (safeValue(root.currentBluetoothSnapshot.devices, []).length === 0)
                            width: parent.width
                            wrapMode: Text.WordWrap
                            color: Kirigami.Theme.disabledTextColor
                            text: "Henuz cihaz bulunamadi. Cihazi eslestirme moduna alip tarama yenileyin."
                        }

                        QQC2.ScrollView {
                            width: parent.width
                            height: 250
                            clip: true

                            ListView {
                                width: parent.width
                                height: parent.height
                                spacing: 8
                                model: safeValue(root.currentBluetoothSnapshot.devices, [])

                                delegate: Rectangle {
                                    required property var modelData
                                    property bool rowHovered: false
                                    width: ListView.view.width
                                    height: 52
                                    radius: 6
                                    color: rowHovered ? Qt.rgba(0.0, 0.0, 0.0, 0.06) : Qt.rgba(0.0, 0.0, 0.0, 0.03)
                                    border.color: Qt.rgba(0.0, 0.0, 0.0, 0.08)

                                    Row {
                                        anchors.fill: parent
                                        anchors.leftMargin: 10
                                        anchors.rightMargin: 10
                                        spacing: 10

                                        Kirigami.Icon {
                                            width: 18
                                            height: 18
                                            anchors.verticalCenter: parent.verticalCenter
                                            source: Boolean(safeValue(modelData.connected, false))
                                                    ? "emblem-default"
                                                    : "preferences-system-bluetooth"
                                        }

                                        Column {
                                            width: Math.max(parent.width - 220, 120)
                                            anchors.verticalCenter: parent.verticalCenter
                                            spacing: 2

                                            QQC2.Label {
                                                width: parent.width
                                                text: String(safeValue(modelData.name, safeValue(modelData.address, "-")))
                                                elide: Text.ElideRight
                                            }

                                            QQC2.Label {
                                                width: parent.width
                                                color: Kirigami.Theme.disabledTextColor
                                                text: String(safeValue(modelData.address, "-"))
                                                elide: Text.ElideRight
                                                font.pixelSize: 12
                                            }
                                        }

                                        QQC2.Label {
                                            width: 72
                                            anchors.verticalCenter: parent.verticalCenter
                                            horizontalAlignment: Text.AlignRight
                                            text: Boolean(safeValue(modelData.paired, false)) ? "Eslesmis" : "Yeni"
                                            color: Boolean(safeValue(modelData.paired, false)) ? "#2E7D32" : Kirigami.Theme.disabledTextColor
                                        }

                                        QQC2.Label {
                                            width: 72
                                            anchors.verticalCenter: parent.verticalCenter
                                            horizontalAlignment: Text.AlignRight
                                            text: Boolean(safeValue(modelData.connected, false)) ? "Bagli" : "Bagli Degil"
                                            color: Boolean(safeValue(modelData.connected, false)) ? "#2E7D32" : Kirigami.Theme.disabledTextColor
                                        }
                                    }

                                    HoverHandler {
                                        onHoveredChanged: parent.rowHovered = hovered
                                    }

                                    TapHandler {
                                        onTapped: root.openBluetoothDialog(modelData)
                                    }
                                }
                            }
                        }
                    }

                    Column {
                        visible: root.selectedPageId === "displays"
                        width: parent.width
                        spacing: 10

                        QQC2.Label {
                            visible: String(safeValue(root.currentDisplaySnapshot.error, "")).length > 0
                            width: parent.width
                            wrapMode: Text.WordWrap
                            color: "#B26A00"
                            text: String(safeValue(root.currentDisplaySnapshot.error, ""))
                        }

                        QQC2.Label {
                            text: "Ekranlar (" + String(safeValue(root.currentDisplaySnapshot.outputCount, 0)) + ")"
                            font.weight: Font.Medium
                        }

                        QQC2.Label {
                            visible: (safeValue(root.currentDisplaySnapshot.outputs, []).length === 0)
                            width: parent.width
                            wrapMode: Text.WordWrap
                            color: Kirigami.Theme.disabledTextColor
                            text: "Ekran bilgisi alinamadi."
                        }

                        QQC2.ScrollView {
                            width: parent.width
                            height: 170
                            clip: true

                            ListView {
                                width: parent.width
                                height: parent.height
                                spacing: 8
                                model: safeValue(root.currentDisplaySnapshot.outputs, [])

                                delegate: Rectangle {
                                    required property var modelData
                                    property bool rowHovered: false
                                    readonly property bool selected: String(safeValue(modelData.id, "")) === root.selectedDisplayOutputId

                                    width: ListView.view.width
                                    height: 50
                                    radius: 6
                                    color: selected
                                           ? Qt.rgba(0.18, 0.42, 0.73, 0.20)
                                           : rowHovered ? Qt.rgba(0.0, 0.0, 0.0, 0.06) : Qt.rgba(0.0, 0.0, 0.0, 0.03)
                                    border.color: selected ? Qt.rgba(0.18, 0.42, 0.73, 0.55) : Qt.rgba(0.0, 0.0, 0.0, 0.08)

                                    Row {
                                        anchors.fill: parent
                                        anchors.leftMargin: 10
                                        anchors.rightMargin: 10
                                        spacing: 10

                                        Kirigami.Icon {
                                            width: 18
                                            height: 18
                                            anchors.verticalCenter: parent.verticalCenter
                                            source: selected ? "emblem-default" : "video-display"
                                        }

                                        Column {
                                            width: Math.max(parent.width - 280, 120)
                                            anchors.verticalCenter: parent.verticalCenter
                                            spacing: 2

                                            QQC2.Label {
                                                width: parent.width
                                                text: String(safeValue(modelData.name, "-"))
                                                elide: Text.ElideRight
                                            }

                                            QQC2.Label {
                                                width: parent.width
                                                color: Kirigami.Theme.disabledTextColor
                                                text: Boolean(safeValue(modelData.connected, false)) ? "Bagli" : "Bagli degil"
                                                font.pixelSize: 12
                                            }
                                        }

                                        QQC2.Label {
                                            width: 90
                                            anchors.verticalCenter: parent.verticalCenter
                                            horizontalAlignment: Text.AlignRight
                                            text: String(safeValue(modelData.currentResolution, "-"))
                                        }

                                        QQC2.Label {
                                            width: 70
                                            anchors.verticalCenter: parent.verticalCenter
                                            horizontalAlignment: Text.AlignRight
                                            text: String(safeValue(modelData.currentRefresh, "-")) + " Hz"
                                        }
                                    }

                                    HoverHandler {
                                        onHoveredChanged: parent.rowHovered = hovered
                                    }

                                    TapHandler {
                                        onTapped: root.selectDisplayOutput(modelData)
                                    }
                                }
                            }
                        }

                        Rectangle {
                            width: parent.width
                            height: 168
                            radius: 6
                            color: Qt.rgba(0.0, 0.0, 0.0, 0.03)
                            border.color: Qt.rgba(0.0, 0.0, 0.0, 0.08)

                            Column {
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 10

                                QQC2.Label {
                                    text: "Secili Ekran Ayarlari"
                                    font.weight: Font.Medium
                                }

                                Row {
                                    spacing: 8

                                    QQC2.ComboBox {
                                        id: displayResolutionCombo
                                        width: 180
                                        model: root.displayResolutionOptions
                                        enabled: model.length > 0
                                        currentIndex: find(root.selectedDisplayResolution, Qt.MatchFixedString)
                                        onActivated: {
                                            root.selectedDisplayResolution = currentText
                                            root.updateDisplayOptionModels()
                                        }
                                    }

                                    QQC2.ComboBox {
                                        id: displayRefreshCombo
                                        width: 130
                                        model: root.displayRefreshOptions
                                        enabled: model.length > 0
                                        currentIndex: find(root.selectedDisplayRefresh, Qt.MatchFixedString)
                                        onActivated: root.selectedDisplayRefresh = currentText
                                    }

                                    QQC2.ComboBox {
                                        id: displayScaleCombo
                                        width: 120
                                        model: root.displayScaleOptions
                                        currentIndex: find(root.selectedDisplayScale, Qt.MatchFixedString)
                                        onActivated: root.selectedDisplayScale = currentText
                                    }
                                }

                                Row {
                                    spacing: 8

                                    QQC2.Button {
                                        text: "Uygula"
                                        icon.name: "dialog-ok-apply"
                                        enabled: root.selectedDisplayOutputId.length > 0
                                                 && root.selectedDisplayResolution.length > 0
                                                 && root.selectedDisplayRefresh.length > 0
                                        onClicked: root.applySelectedDisplaySettings()
                                    }

                                    QQC2.Label {
                                        anchors.verticalCenter: parent.verticalCenter
                                        color: Kirigami.Theme.disabledTextColor
                                        text: "Cozunurluk / Hz / Olcek"
                                    }
                                }
                            }
                        }
                    }

                    Column {
                        visible: root.selectedPageId === "sound"
                        width: parent.width
                        spacing: 10

                        QQC2.Label {
                            visible: String(safeValue(root.currentAudioSnapshot.error, "")).length > 0
                            width: parent.width
                            wrapMode: Text.WordWrap
                            color: "#B26A00"
                            text: String(safeValue(root.currentAudioSnapshot.error, ""))
                        }

                        Rectangle {
                            width: parent.width
                            height: 46
                            radius: 6
                            color: Qt.rgba(0.0, 0.0, 0.0, 0.03)
                            border.color: Qt.rgba(0.0, 0.0, 0.0, 0.08)

                            Row {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                spacing: 10

                                Kirigami.Icon {
                                    width: 18
                                    height: 18
                                    anchors.verticalCenter: parent.verticalCenter
                                    source: Boolean(safeValue(root.currentAudioSnapshot.available, false))
                                            ? "audio-volume-high"
                                            : "dialog-warning"
                                }

                                QQC2.Label {
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: "Cikis: " + String(safeValue(root.currentAudioSnapshot.outputCount, 0))
                                }

                                QQC2.Label {
                                    anchors.verticalCenter: parent.verticalCenter
                                    color: Kirigami.Theme.disabledTextColor
                                    text: " | Backend: " + String(safeValue(root.currentAudioSnapshot.backend, "-"))
                                }
                            }
                        }

                        Rectangle {
                            width: parent.width
                            height: 212
                            radius: 6
                            color: Qt.rgba(0.0, 0.0, 0.0, 0.03)
                            border.color: Qt.rgba(0.0, 0.0, 0.0, 0.08)

                            Column {
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 10

                                QQC2.Label {
                                    text: "Ses Cikisi"
                                    font.weight: Font.Medium
                                }

                                Row {
                                    spacing: 8

                                    QQC2.ComboBox {
                                        id: audioOutputCombo
                                        width: 400
                                        model: root.audioOutputs()
                                        textRole: "name"
                                        enabled: model.length > 0
                                        currentIndex: root.selectedAudioOutputIndex()
                                        onActivated: {
                                            const outputs = root.audioOutputs()
                                            if (currentIndex >= 0 && currentIndex < outputs.length) {
                                                root.selectedAudioOutputId = String(safeValue(outputs[currentIndex].id, ""))
                                            }
                                        }
                                    }

                                    QQC2.Button {
                                        text: "Varsayilan Yap"
                                        icon.name: "dialog-ok-apply"
                                        enabled: root.selectedAudioOutputId.length > 0
                                        onClicked: root.applyAudioOutputSelection()
                                    }
                                }

                                Row {
                                    spacing: 8

                                    QQC2.Slider {
                                        id: audioVolumeSlider
                                        width: 320
                                        from: 0
                                        to: 150
                                        stepSize: 1
                                        value: Number(root.pendingAudioVolumePercent)
                                        onMoved: root.pendingAudioVolumePercent = Math.round(value)
                                    }

                                    QQC2.Label {
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: 52
                                        horizontalAlignment: Text.AlignRight
                                        text: String(Math.round(Number(root.pendingAudioVolumePercent))) + "%"
                                    }

                                    QQC2.Button {
                                        text: "Ses Uygula"
                                        icon.name: "dialog-ok-apply"
                                        onClicked: root.applyAudioVolume()
                                    }
                                }

                                Row {
                                    spacing: 8

                                    QQC2.CheckBox {
                                        id: audioMuteCheckbox
                                        text: "Sessiz"
                                        checked: root.pendingAudioMuted
                                        onToggled: root.pendingAudioMuted = checked
                                    }

                                    QQC2.Button {
                                        text: "Sessiz Ayarini Uygula"
                                        icon.name: "dialog-ok-apply"
                                        onClicked: root.applyAudioMute()
                                    }
                                }
                            }
                        }

                        Rectangle {
                            width: parent.width
                            height: 94
                            radius: 6
                            color: Qt.rgba(0.0, 0.0, 0.0, 0.03)
                            border.color: Qt.rgba(0.0, 0.0, 0.0, 0.08)

                            Row {
                                anchors.fill: parent
                                anchors.leftMargin: 12
                                anchors.rightMargin: 12
                                spacing: 10

                                QQC2.ComboBox {
                                    width: 220
                                    model: root.audioEqualizerPresets
                                    currentIndex: root.selectedEqualizerPresetIndex
                                    enabled: false
                                }

                                QQC2.Label {
                                    anchors.verticalCenter: parent.verticalCenter
                                    color: Kirigami.Theme.disabledTextColor
                                    text: "Ekolayzer preset entegrasyonu bir sonraki fazda acilacak."
                                }
                            }
                        }
                    }

                    Column {
                        visible: root.selectedPageId === "power"
                        width: parent.width
                        spacing: 10

                        QQC2.Label {
                            visible: String(safeValue(root.currentPowerSnapshot.error, "")).length > 0
                            width: parent.width
                            wrapMode: Text.WordWrap
                            color: "#B26A00"
                            text: String(safeValue(root.currentPowerSnapshot.error, ""))
                        }

                        Rectangle {
                            width: parent.width
                            height: 46
                            radius: 6
                            color: Qt.rgba(0.0, 0.0, 0.0, 0.03)
                            border.color: Qt.rgba(0.0, 0.0, 0.0, 0.08)

                            Row {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 10
                                spacing: 10

                                Kirigami.Icon {
                                    width: 18
                                    height: 18
                                    anchors.verticalCenter: parent.verticalCenter
                                    source: Boolean(safeValue(root.currentPowerSnapshot.available, false))
                                            ? "battery"
                                            : "dialog-warning"
                                }

                                QQC2.Label {
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: "Aktif Profil: " + String(safeValue(root.currentPowerSnapshot.activeProfile, "balanced"))
                                }

                                QQC2.Label {
                                    anchors.verticalCenter: parent.verticalCenter
                                    color: Kirigami.Theme.disabledTextColor
                                    text: " | Backend: " + String(safeValue(root.currentPowerSnapshot.backend, "-"))
                                }
                            }
                        }

                        Rectangle {
                            width: parent.width
                            height: 134
                            radius: 6
                            color: Qt.rgba(0.0, 0.0, 0.0, 0.03)
                            border.color: Qt.rgba(0.0, 0.0, 0.0, 0.08)

                            Column {
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 10

                                QQC2.Label {
                                    text: "Profil Secimi"
                                    font.weight: Font.Medium
                                }

                                Row {
                                    spacing: 8

                                    Repeater {
                                        model: root.powerProfiles()
                                        delegate: QQC2.Button {
                                            required property var modelData
                                            text: String(safeValue(modelData.label, safeValue(modelData.id, "-")))
                                            highlighted: String(safeValue(modelData.id, "")) === root.selectedPowerProfileId
                                            enabled: Boolean(safeValue(modelData.available, false))
                                            onClicked: root.selectedPowerProfileId = String(safeValue(modelData.id, ""))
                                        }
                                    }
                                }

                                QQC2.Button {
                                    text: "Guc Profilini Uygula"
                                    icon.name: "dialog-ok-apply"
                                    enabled: root.selectedPowerProfileId.length > 0
                                    onClicked: root.applyPowerProfile(root.selectedPowerProfileId)
                                }
                            }
                        }
                    }

                    Column {
                        visible: root.selectedPageId === "mouseTouchpad"
                        width: parent.width
                        spacing: 10

                        QQC2.Label {
                            visible: String(safeValue(root.currentInputSnapshot.error, "")).length > 0
                            width: parent.width
                            wrapMode: Text.WordWrap
                            color: "#B26A00"
                            text: String(safeValue(root.currentInputSnapshot.error, ""))
                        }

                        Rectangle {
                            width: parent.width
                            height: 206
                            radius: 6
                            color: Qt.rgba(0.0, 0.0, 0.0, 0.03)
                            border.color: Qt.rgba(0.0, 0.0, 0.0, 0.08)

                            Column {
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 10

                                QQC2.Label {
                                    text: "Fare Aygitlari (" + String(safeValue(root.currentInputSnapshot.mouseCount, 0)) + ")"
                                    font.weight: Font.Medium
                                }

                                QQC2.ComboBox {
                                    id: mouseDeviceCombo
                                    width: 430
                                    model: root.mouseDevices()
                                    textRole: "name"
                                    enabled: model.length > 0
                                    currentIndex: root.selectedMouseIndex()
                                    onActivated: {
                                        const devices = root.mouseDevices()
                                        if (currentIndex >= 0 && currentIndex < devices.length) {
                                            root.selectedMouseDeviceId = String(safeValue(devices[currentIndex].id, ""))
                                            root.syncMouseControlsFromSelection()
                                        }
                                    }
                                }

                                Row {
                                    spacing: 8

                                    QQC2.Slider {
                                        id: mousePointerSpeedSlider
                                        width: 300
                                        from: -100
                                        to: 100
                                        stepSize: 1
                                        value: Number(root.mousePointerSpeedValue)
                                        enabled: root.selectedMouseDeviceId.length > 0
                                                 && Boolean(safeValue(root.selectedMouseDevice() ? root.selectedMouseDevice().supportsPointerAcceleration : false, false))
                                        onMoved: root.mousePointerSpeedValue = Math.round(value)
                                    }

                                    QQC2.Label {
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: 56
                                        horizontalAlignment: Text.AlignRight
                                        text: String(root.mousePointerSpeedValue / 100.0)
                                    }

                                    QQC2.CheckBox {
                                        text: "Ivme Acik"
                                        enabled: root.selectedMouseDeviceId.length > 0
                                                 && Boolean(safeValue(root.selectedMouseDevice() ? root.selectedMouseDevice().supportsPointerAccelerationProfileAdaptive : false, false))
                                        checked: root.mouseAccelerationEnabled
                                        onToggled: root.mouseAccelerationEnabled = checked
                                    }

                                    QQC2.Button {
                                        text: "Fare Uygula"
                                        icon.name: "dialog-ok-apply"
                                        enabled: root.selectedMouseDeviceId.length > 0
                                        onClicked: root.applyMouseSettingsAction()
                                    }
                                }
                            }
                        }

                        Rectangle {
                            width: parent.width
                            height: 232
                            radius: 6
                            color: Qt.rgba(0.0, 0.0, 0.0, 0.03)
                            border.color: Qt.rgba(0.0, 0.0, 0.0, 0.08)

                            Column {
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 10

                                QQC2.Label {
                                    text: "Dokunmatik Yuzey (" + String(safeValue(root.currentInputSnapshot.touchpadCount, 0)) + ")"
                                    font.weight: Font.Medium
                                }

                                QQC2.ComboBox {
                                    id: touchpadDeviceCombo
                                    width: 430
                                    model: root.touchpadDevices()
                                    textRole: "name"
                                    enabled: model.length > 0
                                    currentIndex: root.selectedTouchpadIndex()
                                    onActivated: {
                                        const devices = root.touchpadDevices()
                                        if (currentIndex >= 0 && currentIndex < devices.length) {
                                            root.selectedTouchpadDeviceId = String(safeValue(devices[currentIndex].id, ""))
                                            root.syncTouchpadControlsFromSelection()
                                        }
                                    }
                                }

                                Row {
                                    spacing: 8

                                    QQC2.CheckBox {
                                        text: "Etkin"
                                        enabled: root.selectedTouchpadDeviceId.length > 0
                                                 && Boolean(safeValue(root.selectedTouchpadDevice() ? root.selectedTouchpadDevice().supportsDisableEvents : false, false))
                                        checked: root.touchpadEnabled
                                        onToggled: root.touchpadEnabled = checked
                                    }

                                    QQC2.CheckBox {
                                        text: "Tap-to-click"
                                        enabled: root.selectedTouchpadDeviceId.length > 0
                                                 && Boolean(safeValue(root.selectedTouchpadDevice() ? root.selectedTouchpadDevice().supportsTapToClick : false, false))
                                        checked: root.touchpadTapToClick
                                        onToggled: root.touchpadTapToClick = checked
                                    }

                                    QQC2.CheckBox {
                                        text: "Yazarken Devre Disi"
                                        enabled: root.selectedTouchpadDeviceId.length > 0
                                                 && Boolean(safeValue(root.selectedTouchpadDevice() ? root.selectedTouchpadDevice().supportsDisableWhileTyping : false, false))
                                        checked: root.touchpadDisableWhileTyping
                                        onToggled: root.touchpadDisableWhileTyping = checked
                                    }
                                }

                                Row {
                                    spacing: 8

                                    QQC2.Slider {
                                        id: touchpadPointerSpeedSlider
                                        width: 300
                                        from: -100
                                        to: 100
                                        stepSize: 1
                                        value: Number(root.touchpadPointerSpeedValue)
                                        enabled: root.selectedTouchpadDeviceId.length > 0
                                                 && Boolean(safeValue(root.selectedTouchpadDevice() ? root.selectedTouchpadDevice().supportsPointerAcceleration : false, false))
                                        onMoved: root.touchpadPointerSpeedValue = Math.round(value)
                                    }

                                    QQC2.Label {
                                        anchors.verticalCenter: parent.verticalCenter
                                        width: 56
                                        horizontalAlignment: Text.AlignRight
                                        text: String(root.touchpadPointerSpeedValue / 100.0)
                                    }

                                    QQC2.CheckBox {
                                        text: "Ivme Acik"
                                        enabled: root.selectedTouchpadDeviceId.length > 0
                                                 && Boolean(safeValue(root.selectedTouchpadDevice() ? root.selectedTouchpadDevice().supportsPointerAccelerationProfileAdaptive : false, false))
                                        checked: root.touchpadAccelerationEnabled
                                        onToggled: root.touchpadAccelerationEnabled = checked
                                    }

                                    QQC2.Button {
                                        text: "Dokunmatik Uygula"
                                        icon.name: "dialog-ok-apply"
                                        enabled: root.selectedTouchpadDeviceId.length > 0
                                        onClicked: root.applyTouchpadSettingsAction()
                                    }
                                }
                            }
                        }
                    }

                    Column {
                        visible: root.selectedPageId === "aboutSystem"
                        width: parent.width
                        spacing: 12

                        Row {
                            width: parent.width
                            spacing: 12

                            Rectangle {
                                width: 72
                                height: 72
                                radius: 36
                                color: Qt.rgba(0.0, 0.0, 0.0, 0.06)
                                border.color: Qt.rgba(0.0, 0.0, 0.0, 0.12)
                                clip: true

                                Image {
                                    id: userAvatarImage
                                    anchors.fill: parent
                                    source: String(safeValue(root.currentSystemInfo.userAvatarUrl, ""))
                                    fillMode: Image.PreserveAspectCrop
                                    visible: String(safeValue(root.currentSystemInfo.userAvatarUrl, "")).length > 0
                                }

                                Kirigami.Icon {
                                    anchors.centerIn: parent
                                    width: 34
                                    height: 34
                                    source: "user-identity"
                                    visible: !Boolean(userAvatarImage.visible)
                                }
                            }

                            Column {
                                width: Math.max(parent.width - 96, 220)
                                spacing: 3

                                QQC2.Label {
                                    width: parent.width
                                    text: String(safeValue(root.currentSystemInfo.userDisplayName, "-"))
                                    font.pixelSize: 18
                                    font.weight: Font.Medium
                                    elide: Text.ElideRight
                                }

                                QQC2.Label {
                                    width: parent.width
                                    color: Kirigami.Theme.disabledTextColor
                                    text: "Kullanici: " + String(safeValue(root.currentSystemInfo.userName, "-"))
                                    elide: Text.ElideRight
                                }

                                QQC2.Label {
                                    width: parent.width
                                    color: Kirigami.Theme.disabledTextColor
                                    text: "Oturum: "
                                          + String(safeValue(root.currentSystemInfo.desktopSession, "-"))
                                          + " / "
                                          + String(safeValue(root.currentSystemInfo.sessionType, "-"))
                                    elide: Text.ElideRight
                                }
                            }
                        }

                        Rectangle {
                            width: parent.width
                            height: 1
                            color: Qt.rgba(0.0, 0.0, 0.0, 0.08)
                        }

                        Grid {
                            width: parent.width
                            columns: 2
                            columnSpacing: 14
                            rowSpacing: 8

                            QQC2.Label { text: "Makine Adi"; color: Kirigami.Theme.disabledTextColor }
                            QQC2.Label {
                                width: Math.max(parent.width - 180, 220)
                                text: String(safeValue(root.currentSystemInfo.machineName, "-"))
                                wrapMode: Text.WordWrap
                            }

                            QQC2.Label { text: "Isletim Sistemi"; color: Kirigami.Theme.disabledTextColor }
                            QQC2.Label {
                                width: Math.max(parent.width - 180, 220)
                                text: String(safeValue(root.currentSystemInfo.osName, "-"))
                                wrapMode: Text.WordWrap
                            }

                            QQC2.Label { text: "Distro Surumu"; color: Kirigami.Theme.disabledTextColor }
                            QQC2.Label {
                                width: Math.max(parent.width - 180, 220)
                                text: String(safeValue(root.currentSystemInfo.distributionVersion, "-"))
                                wrapMode: Text.WordWrap
                            }

                            QQC2.Label { text: "Kernel"; color: Kirigami.Theme.disabledTextColor }
                            QQC2.Label {
                                width: Math.max(parent.width - 180, 220)
                                text: String(safeValue(root.currentSystemInfo.kernelType, "-"))
                                      + " "
                                      + String(safeValue(root.currentSystemInfo.kernelVersion, "-"))
                                wrapMode: Text.WordWrap
                            }

                            QQC2.Label { text: "Plasma"; color: Kirigami.Theme.disabledTextColor }
                            QQC2.Label {
                                width: Math.max(parent.width - 180, 220)
                                text: String(safeValue(root.currentSystemInfo.plasmaVersion, "-"))
                                wrapMode: Text.WordWrap
                            }

                            QQC2.Label { text: "Mimari"; color: Kirigami.Theme.disabledTextColor }
                            QQC2.Label {
                                width: Math.max(parent.width - 180, 220)
                                text: String(safeValue(root.currentSystemInfo.architecture, "-"))
                                wrapMode: Text.WordWrap
                            }

                            QQC2.Label { text: "Islemci"; color: Kirigami.Theme.disabledTextColor }
                            QQC2.Label {
                                width: Math.max(parent.width - 180, 220)
                                text: String(safeValue(root.currentSystemInfo.cpuModel, "-"))
                                      + " | "
                                      + String(safeValue(root.currentSystemInfo.cpuThreadCount, 0))
                                      + " thread"
                                wrapMode: Text.WordWrap
                            }

                            QQC2.Label { text: "RAM"; color: Kirigami.Theme.disabledTextColor }
                            QQC2.Label {
                                width: Math.max(parent.width - 180, 220)
                                text: String(safeValue(root.currentSystemInfo.memoryTotal, "-"))
                                wrapMode: Text.WordWrap
                            }

                            QQC2.Label { text: "GPU"; color: Kirigami.Theme.disabledTextColor }
                            QQC2.Label {
                                width: Math.max(parent.width - 180, 220)
                                text: String(safeValue(root.currentSystemInfo.gpuModel, "-"))
                                wrapMode: Text.WordWrap
                            }

                            QQC2.Label { text: "Depolama (/)"; color: Kirigami.Theme.disabledTextColor }
                            QQC2.Label {
                                width: Math.max(parent.width - 180, 220)
                                text: String(safeValue(root.currentSystemInfo.storageUsed, "-"))
                                      + " / "
                                      + String(safeValue(root.currentSystemInfo.storageTotal, "-"))
                                      + " (Bos: "
                                      + String(safeValue(root.currentSystemInfo.storageAvailable, "-"))
                                      + ")"
                                wrapMode: Text.WordWrap
                            }

                            QQC2.Label { text: "Qt"; color: Kirigami.Theme.disabledTextColor }
                            QQC2.Label {
                                width: Math.max(parent.width - 180, 220)
                                text: String(safeValue(root.currentSystemInfo.qtVersion, "-"))
                                wrapMode: Text.WordWrap
                            }
                        }
                    }

                    QQC2.Label {
                        visible: root.selectedPageId !== "aboutSystem"
                                 && root.selectedPageId !== "wifiEthernet"
                                 && root.selectedPageId !== "bluetooth"
                                 && root.selectedPageId !== "displays"
                                 && root.selectedPageId !== "sound"
                                 && root.selectedPageId !== "power"
                                 && root.selectedPageId !== "mouseTouchpad"
                        width: parent.width
                        wrapMode: Text.WordWrap
                        color: Kirigami.Theme.disabledTextColor
                        text: "Secili bolum icin ayar kontrolleri bir sonraki adimda acilacak."
                    }
                }
            }
        }
    }
}
