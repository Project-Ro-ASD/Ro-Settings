# Ro Tez Ayarlar (Phase 1)

Bu depo, Ro-ASD icin planlanan "Tez Ayarlar" uygulamasinin Phase 1 iskeletini icerir:

- Sol sidebar (hover ile acilan, pinlenebilen)
- Sidebar menulerine tiklama ve secim durumu
- Sag tarafta secilen menuye gore placeholder alan
- Altta "Detayli Ayarlar" butonu (`systemsettings` acma denemesi)
- Wi-Fi & Ethernet sayfasinda `nmcli` uzerinden temel durum ozeti (Ethernet + Wi-Fi listeleme)
- Wi-Fi listesinde aga tiklayip popup ile baglanma denemesi (802.1X/Enterprise sonraki faz)
- Bluetooth sayfasinda tarama + cihaz listeleme + cihaz secip baglanma denemesi
- Ekranlar sayfasinda monitor secimi + cozunurluk/Hz/olcek uygulama
- Ses sayfasinda ses seviyesi, sessiz/acik ve varsayilan cikis secimi (`pactl`/`wpctl`)
- Guc Yonetimi sayfasinda profil secimi (tasarruf/dengeli/performans) (`powerprofilesctl`/`tuned-adm`)

## Gereksinimler (Fedora 43)

Asagidaki paketler kurulu olmali:

```bash
sudo dnf install cmake ninja-build gcc-c++ extra-cmake-modules qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtquickcontrols2-devel kf6-kirigami-devel
```

Not: KDE stili icin su paket de tavsiye edilir:

```bash
sudo dnf install kf6-qqc2-desktop-style
```

## Build ve Calistirma

```bash
rm -rf build
cmake -S . -B build
cmake --build build
./build/ro-settings
```

## Sorun Giderme

`KF6` veya `Kirigami` bulunamadi hatasi alirsan:

```bash
dnf provides '*/KF6Kirigami2Config.cmake'
```

Bu dosyayi saglayan paketi kurduktan sonra tekrar dene.

## Durum

- Phase 1: Basladi, UI iskeleti hazir.
- Phase 2: Ag, Bluetooth, Ekran, Ses ve Guc Yonetimi tarafinda temel durum/aksiyon entegrasyonu acildi.
- Phase 3: Tema entegrasyonu (simdilik kapali).
