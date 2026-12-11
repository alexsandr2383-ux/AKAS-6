# Приложение Android (React Native)

Автор программной части: А. М. Скляров (UD6ANF). Конструкция устройства: А. Н. Кошевой (UB6A).

Обратная связь: **alexsandr23.83@mail.ru**.

Пульт для телефона: те же функции, что у веб-страницы — углы, задание цели, кнопки направления,
стоп, спутники и небесные тела.

> **Статус: не готово к использованию в BLE-режиме.** В `android/app/src/main/AndroidManifest.xml`
> объявлен только `INTERNET`: нет `BLUETOOTH_SCAN`, `BLUETOOTH_CONNECT` (Android 12+) и
> `ACCESS_FINE_LOCATION` (Android 11 и ниже). Без них сканирование Bluetooth не запускается.
> Wi-Fi-режим рабочий: приложение подключается к ESP32 (`ws://192.168.4.1:3000/ws`) или к
> Node-серверу (`ws://<ПК>:3000/ws`).

## Сборка

```bash
npm install
npx react-native run-android        # отладочная сборка на устройстве
cd android && ./gradlew assembleRelease   # APK (нужен wrapper: он в архиве исходников)
```

Готовый APK публикуется в GitHub Releases: в репозитории его нет из-за размера (52 МБ).
Текущий собранный файл — `release/RotatorNero.apk` (в git не входит, см. `.gitignore`).

## Что нужно поправить

1. Права Bluetooth в манифесте и запрос разрешений в рантайме.
2. Ключ Google Maps в манифесте (`com.google.android.geo.API_KEY`) — иначе экран карты пустой.
3. Release-подпись: сейчас APK подписан debug-ключом (`signingConfig signingConfigs.debug`).
4. Имя в лончере: `RotatorNeroTemp` (`android/app/src/main/res/values/strings.xml`).

## Структура

```
src/
  screens/    Home, Map, Satellite, Celestial, Settings
  services/   RotatorProtocol (интерфейс), WifiService (WebSocket), BleService (Nordic UART)
  components/ AngleInput, Compass, ControlPad, ConnectionStatus
  store/      zustand-состояние
  i18n/       переводы (ru/en)
```
