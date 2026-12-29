# MMD Android App

This repository provides a reference Android application for controlling the **Modular Motion Device (MMD)**.  
It demonstrates how to scan NFC/USB cards, download card meta data, stream audio and motion files, and control the device over Bluetooth Low Energy (BLE).

## Features

* **NFC/USB card scanning** – Read card identifiers or URLs from NFC tags (NTAG213/215, etc.) or USB memory cards.
* **Meta and motion download** – Fetch `meta.json` and CSV motion files from a remote server based on the card metadata.
* **Audio streaming and motion synchronisation** – Stream audio using ExoPlayer while sending high‑frequency set‑point commands to the device over BLE.
* **Card queue management** – Maintain a queue of up to three cards, preloading the next track so that playback transitions seamlessly.
* **BLE device control** – Scan for, connect to and control the MMD device; send play/pause/seek commands, receive status updates and synchronisation events.
* **Simple UI** – Provide buttons for connecting to the device and starting playback along with a status display.  Additional UI elements can be added as needed.

## Building

This project is structured as a standard Android Studio project.  To build and run the application:

1. Install the latest stable version of **Android Studio**.
2. Clone this repository and open the `mmd_app` folder in Android Studio.
3. Allow Gradle to download dependencies when prompted.
4. Connect an Android device (or use an emulator) running **Android 8.0 (API 26)** or newer.  The device must support BLE and, if you wish to test NFC, an NFC reader.
5. Build and run the app from Android Studio.

### Dependencies

The app relies on a small set of libraries defined in `app/build.gradle`:

| Dependency                              | Purpose                                 |
|----------------------------------------|-----------------------------------------|
| `androidx.core:core‑ktx`                | Kotlin extensions for Android core APIs |
| `androidx.appcompat:appcompat`         | Backwards compatible UI components      |
| `com.google.android.material:material`  | Material design UI widgets              |
| `androidx.activity:activity‑ktx`        | Lifecycle aware activities              |
| `androidx.lifecycle:lifecycle‑runtime`  | Lifecycle management                    |
| `org.jetbrains.kotlinx:kotlinx‑coroutines‑android` | Coroutine support for Android          |
| `com.google.android.exoplayer:exoplayer` | Audio streaming and playback            |
| `com.google.code.gson:gson`            | JSON parsing of `meta.json`             |

## Card and Motion File Format

Each card is expected to provide either a URL or embed a `meta.json` file in a recognised format.  The `meta.json` structure looks like this:

```
{
  "id": "CARD001",
  "title": "Example Scene",
  "sequence": [
    { "audio": "https://example.com/audio/a01.ogg", "motion": "https://example.com/motion/track01.csv", "duration": 120.0 },
    { "audio": "https://example.com/audio/a02.ogg", "motion": "https://example.com/motion/track02.csv", "duration": 180.0 }
  ],
  "offline_ok": true,
  "signature": "base64_hmac"
}
```

The `sequence` array defines one or more segments.  For each segment, the `audio` field points to an audio file (OGG/MP3), the `motion` field points to a CSV file containing position data, and `duration` specifies the nominal playback length in seconds.  The `offline_ok` flag indicates whether the card can be used without network connectivity (e.g. if the device has a local copy of the media).

Motion CSV files must include a header line:

```
time_sec,position_mm,velocity_mm_s,accel_mm_s2
0.000,0.000,0.000,0.000
0.020,0.500,25.000,500.000
...
```

The sampling interval should be between **10 ms and 20 ms**.  The app parses the CSV and transmits set‑points at an appropriate rate via BLE.

## Limitations & Next Steps

This reference implementation is a **starting point**.  It lacks robust error handling, security features (such as HMAC verification of metadata), complex card management and background playback.  Developers integrating this code should:

* Add proper NFC/USB detection and error recovery.
* Implement persistent caching of downloaded media and metadata.
* Harden BLE communication with encryption and authentication.
* Flesh out the UI with card management and playback controls.
* Integrate with the MMD device’s firmware for a production‑ready experience.

## License

Original work by cyy1133 is available under the [MIT + No Capture License (MITNC-1.1)](LICENSE).
Previously distributed copies and third-party components retain their original terms.
