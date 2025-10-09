# MMD Project – Feature Check and Roadmap

This document reviews the requested core features for the Modular Motion Device (MMD) system.
It indicates which capabilities are present in the current prototype (firmware and Android app)
and suggests additional work or sample implementations for missing functionality.

## 1. Audio playback via earphones/smartphone

### Implemented

* The current design offloads all **audio playback** to the smartphone app.  The Android
  app uses **ExoPlayer** to stream and play audio files specified in each card’s
  `meta.json`.  Users listen through the phone’s own speakers or via any
  earphones (wired or Bluetooth) connected to the phone.  The hardware therefore does not
  require a built‑in DAC or headphone jack.

### Additional work

* If the device must provide its own sound output (e.g. for standalone operation),
  incorporate an **I2S DAC/amp** such as MAX98357A and extend the firmware to
  decode OGG/MP3 and output audio.  This significantly increases complexity and
  is not included in the current prototype.

## 2. Basic stroker functionality

### Implemented

* The firmware includes a **default motion script** stored in flash.  If no external
  sequence is loaded (e.g. no card or app connected), issuing a `{"cmd":"PLAY"}`
  command over Serial/BLE causes the device to replay this pattern.  See
  `src/main.cpp` for the `defaultTrack` array and the `playMotion()` function.
* Incoming motion tracks are parsed from CSV files and executed as set‑point
  commands to the motor.  The provided `MotionPlayer` class in the app demonstrates
  how to stream motion data to the device at regular intervals.

### Additional work

* Implement **S‑curve interpolation** and **jerk/acceleration limits** for smoother
  actuation.
* Add **safety checks** using end‑stop sensors, current and temperature monitoring.
* Support multiple axes or variable stroke lengths as the hardware evolves.

## 3. App‑to‑device synchronisation

### Implemented

* The app loads `meta.json` for each card and streams audio and motion concurrently.
  The `startSequence()` helper method in `MainActivity.kt` plays audio with
  ExoPlayer and schedules motion set‑points using `MotionPlayer`.
* BLE communication uses a simple JSON protocol.  The `control` characteristic
  accepts commands such as `PLAY`, `SETPOS` and `LOAD`.  Status updates are
  delivered via the `status` characteristic.

### Additional work

* Implement a **synchronisation characteristic** (`sync`) to exchange timestamps
  and correct drift between the phone and the device.  Adjust the rate of set‑point
  transmission based on device feedback.
* Handle **packet loss/retransmission** and degrade gracefully if the BLE link is
  interrupted.

## 4. Card management (NFC/USB)

### Implemented

* The app reads NFC tags (NTAG213/215) via the `CardManager` class.  Each tag
  should contain a URL to a `meta.json`.  Up to **three cards** are queued for
  sequential playback.
* `CardManager` provides `enqueue()`, `dequeue()` and `size()` methods to manage
  the queue.  When playback finishes for a card, the app automatically
  dequeues and starts the next.

### Additional work

* For physical card slots, wire **microswitches or Hall sensors** to the MCU to
  detect insertion.  In the firmware, poll these sensors and read NFC/USB
  identifiers from each slot.  Then build a queue analogous to the app’s
  `CardManager`.
* Add **USB mass storage** support to the firmware (e.g. via the ESP32’s
  USB‑OTG mode) to read `meta.json` and motion files directly from a card.  The
  current firmware only simulates file loading.

## 5. Button functionality

### Not yet implemented in firmware

* At present all commands are delivered over Serial or BLE.  Physical buttons are
  not handled.

### Sample extension

Define GPIO pins for each button and poll or interrupt on those pins.  Map
each press to a control command:

```cpp
// Example: handling play/pause and power buttons
const int PIN_BTN_PLAY = 4;
const int PIN_BTN_POWER = 5;

void setup() {
  pinMode(PIN_BTN_PLAY, INPUT_PULLUP);
  pinMode(PIN_BTN_POWER, INPUT_PULLUP);
  // ... other init ...
}

void loop() {
  if (digitalRead(PIN_BTN_PLAY) == LOW) {
    handleControlMessage("{\"cmd\":\"PLAY\"}");
    delay(200); // debounce
  }
  if (digitalRead(PIN_BTN_POWER) == LOW) {
    // Insert power‑down or standby behaviour here
    delay(200);
  }
  // ... existing loop logic ...
}
```

## 6. Battery management

### Not yet implemented

* The current hardware design assumes an external 12/24 V supply.  There is no code
  for monitoring battery voltage or controlling charging.

### Sample extension

* Add a battery fuel gauge or voltage divider connected to an ADC pin on the
  ESP32.  Periodically sample the battery level and publish it via the
  `status` characteristic so the app can display it.
* Integrate a battery charger IC (e.g. TP4056) into the hardware.  In firmware,
  monitor the charging state and stop motion or reduce speed if voltage falls
  below a safe threshold.

---

This document serves as a roadmap for developers to understand what is ready in
the prototype and what remains to be implemented for a production‑ready MMD
system.  Contributions and improvements are welcome!
