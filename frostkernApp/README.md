# FrostKern app

A mobile app (iOS, Android, web) that shows the cooling loop live and changes the fan settings.
It is built with **Expo 58 / React Native 0.88**, expo-router and the Firebase JS SDK.
It talks only to Firebase Realtime Database. The ESP32 bridge does the rest; see [docs/ARCHITECTURE.md](../docs/ARCHITECTURE.md) §4.

## Screens

| Tab | File | Shows |
|---|---|---|
| Dashboard | `src/app/(tabs)/index.tsx` | Engine state card (all OK / alarms), live sensor grid: loop temperature and flow per slave, A/C air temperature, bridge online/offline |
| Graphs | `src/app/(tabs)/graph.tsx` | Rolling history of the water loop, the A/C section and battery levels |
| Edit | `src/app/(tabs)/edit.tsx` | Fan settings: A/C fan on/off, radiator AUTO thresholds (T_off, T_on, T_full, min %). Validates input and shows whether the controller applied the change |
| More | `src/app/(tabs)/more.tsx` | Language (English / Spanish), theme (system / light / dark), about |

## Code map

| Path | Contents |
|---|---|
| `src/lib/firebase.ts` | Firebase init from `EXPO_PUBLIC_FIREBASE_*` env vars |
| `src/lib/firebase-auth*.ts` | Anonymous sign-in. On native it is persisted in expo-sqlite so the same account survives restarts |
| `src/context/live-data.tsx` | Subscribes to `/slaves`, `/master/airC`, `/bridge/lastSeen`. Maps slaves to radiator inlet/outlet by IEEE (`POSITION_BY_IEEE`: FC28 = inlet, FD70 = outlet; add new boards here) and works out bridge freshness |
| `src/hooks/use-device-config.ts` | Reads `/config`, `/configStatus`, `/master`. Writes the whole `/config` with a server-timestamp `rev` and derives the sync state (sending / applied / rejected / timeout) |
| `src/context/settings.tsx` | Local preferences (language, theme), stored on the device |
| `src/constants/sensors.ts` | Sensor definitions, units, thresholds |
| `src/i18n/translations.ts` | English and Spanish strings |
| `src/components/` | UI building blocks (cards, graph, inputs, pickers) |

## Run

```bash
cd frostkernApp
npm install
cp .env.example .env.local
npx expo start
```

Fill `.env.local` with the Firebase web app config (Firebase console → Project settings → Your apps → Web app).
These values are not secrets; access is protected by the database rules.
Then open the app in Expo Go, an emulator, or the browser (`w`).

Native builds:

```bash
npx expo run:ios
```

```bash
npx expo run:android
```

The iOS bundle id is `com.frostkern.app`. The generated `ios/` and `android/` folders are not committed.

## Firebase setup

1. Create a Realtime Database and enable **Anonymous** sign-in under Authentication.
2. Rules: allow read/write only to signed-in users (`auth != null`). The ESP32 uses the database secret and is not affected.
3. Put the same database URL in the app's `.env.local` and in the ESP32's `menuconfig`.

## Lint

```bash
npm run lint
```
