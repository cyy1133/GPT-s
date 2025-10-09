/*
 * MMD Firmware Prototype
 *
 * This sketch provides a slightly more complete reference implementation for the
 * Modular Motion Device (MMD).  It extends the basic skeleton by adding
 * primitive support for:
 *   - Parsing simple JSON control messages delivered over Serial (or BLE).
 *   - Executing set‑point commands via the "SETPOS" message type.
 *   - Falling back to a built‑in default motion script when no external
 *     sequence is loaded.  This allows the device to operate even if no
 *     card is inserted or no app is connected.
 *
 * NOTE: This example still omits many production features such as true
 *       concurrency (FreeRTOS tasks), BLE stack integration, safety limits,
 *       OTA updates and signed content verification.  It is intended only
 *       as an educational starting point.
 */

#include <Arduino.h>
// 스텝모터 제어를 위한 라이브러리 (예: TMCStepper)
// #include <TMCStepper.h>
// 오디오/I2S 라이브러리, BLE 라이브러리 등을 필요에 따라 추가합니다.

// Very small JSON helper.  For demonstration purposes we avoid adding a heavy
// dependency such as ArduinoJson.  This function looks for a key within a
// JSON‑like string and returns the associated value.  It assumes keys and
// values are enclosed in double quotes and are separated by colons.  For
// example: {"cmd":"SETPOS","pos":1.0,"t":0.1}
static String getJsonValue(const String &json, const String &key) {
  int idx = json.indexOf("\"" + key + "\"");
  if (idx < 0) return "";
  int colon = json.indexOf(':', idx);
  if (colon < 0) return "";
  // Skip any whitespace
  int start = colon + 1;
  while (start < (int)json.length() && isspace(json[start])) start++;
  // If the value is quoted, return the quoted string
  if (json[start] == '"') {
    int end = json.indexOf('"', start + 1);
    return json.substring(start + 1, end);
  }
  // Otherwise parse until comma or end
  int end = start;
  while (end < (int)json.length() && json[end] != ',' && json[end] != '}') end++;
  return json.substring(start, end);
}

// Forward declarations
void playMotion();
void executeSetPos(float posMm, float tSec);
void handleControlMessage(const String &msg);

struct MotionPoint {
  float time_sec;
  float position_mm;
  float velocity_mm_s;
  float accel_mm_s2;
};

// 간단한 배열에 모션 데이터를 저장합니다. 실제 구현에서는
// SD 카드, SPIFFS, USB MSC 등에서 CSV를 읽어 파싱해야 합니다.
static MotionPoint motionTrack[1000];
static size_t motionLength = 0;

// Default motion script stored in flash.  This is used when no external
// sequence has been loaded via LOAD/SETPOS commands.  Users can replace
// these values with their own preferred default pattern.
static const MotionPoint defaultTrack[] = {
    {0.0f, 0.0f,  0.0f,   0.0f},
    {0.1f, 1.0f, 10.0f,  50.0f},
    {0.2f, 2.0f, 10.0f,   0.0f},
    {0.3f, 1.0f, -10.0f, -50.0f},
    {0.4f, 0.0f, -10.0f,  0.0f},
};

static const size_t defaultLength = sizeof(defaultTrack) / sizeof(defaultTrack[0]);

// 간단한 CSV 파서: CSV 문자열을 각 필드로 분리합니다.
// 실제 구현에서는 더 견고한 파싱과 오류 처리가 필요합니다.
bool parseMotionCsv(const String &csvContent) {
  motionLength = 0;
  int start = csvContent.indexOf('\n');
  if (start < 0) return false; // 헤더 없음
  int idx = start + 1;
  while (idx < (int)csvContent.length() && motionLength < 1000) {
    int lineEnd = csvContent.indexOf('\n', idx);
    if (lineEnd < 0) lineEnd = csvContent.length();
    String line = csvContent.substring(idx, lineEnd);
    // 빈 줄 건너뜀
    if (line.length() > 0) {
      MotionPoint pt;
      int comma1 = line.indexOf(',');
      int comma2 = line.indexOf(',', comma1 + 1);
      int comma3 = line.indexOf(',', comma2 + 1);
      if (comma1 < 0 || comma2 < 0 || comma3 < 0) {
        idx = lineEnd + 1;
        continue;
      }
      pt.time_sec = line.substring(0, comma1).toFloat();
      pt.position_mm = line.substring(comma1 + 1, comma2).toFloat();
      pt.velocity_mm_s = line.substring(comma2 + 1, comma3).toFloat();
      pt.accel_mm_s2 = line.substring(comma3 + 1).toFloat();
      motionTrack[motionLength++] = pt;
    }
    idx = lineEnd + 1;
  }
  return motionLength > 0;
}

// 움직임을 재생하는 예제 함수. 실제 구현에서는 S-curve 보간과
// 속도/가속 제한, 엔드스톱 체크 등이 포함되어야 합니다.
void playMotion() {
  if (motionLength == 0) return;
  unsigned long startMs = millis();
  size_t i = 0;
  while (i < motionLength) {
    float targetTimeMs = motionTrack[i].time_sec * 1000.0f;
    unsigned long nowMs = millis() - startMs;
    if (nowMs >= targetTimeMs) {
      // TODO: 스텝모터를 해당 position_mm에 맞게 이동
      // 예: motorMoveTo(motionTrack[i].position_mm);
      i++;
    }
    // 작업 중 다른 시스템 상태 체크, BLE 명령 처리 등
    yield();
  }
}

// Execute a set‑point command.  In a real implementation this function
// converts a position in millimetres to motor steps and updates the motor
// controller accordingly.  Here we simply print the requested position and
// timestamp to the serial monitor.
void executeSetPos(float posMm, float tSec) {
  Serial.print(F("[SETPOS] pos="));
  Serial.print(posMm);
  Serial.print(F(" mm at t="));
  Serial.println(tSec);
  // TODO: convert mm to steps and drive motor driver here
}

// Parse a JSON control message and perform the corresponding action.  The
// supported messages are:
//   {"cmd":"PLAY"}          – start playing the currently loaded motion
//                                sequence (or the default sequence if none)
//   {"cmd":"SETPOS","pos":<mm>,"t":<sec>}
//                             – immediately set motor to the given position
//   {"cmd":"LOAD","metaUrl":"<path>"}
//                             – load a motion sequence from a file in SPIFFS
void handleControlMessage(const String &msg) {
  String cmd = getJsonValue(msg, "cmd");
  if (cmd == "PLAY") {
    Serial.println(F("Command: PLAY"));
    if (motionLength == 0) {
      // If no custom sequence loaded, copy the default track
      motionLength = defaultLength;
      for (size_t i = 0; i < defaultLength; i++) {
        motionTrack[i] = defaultTrack[i];
      }
    }
    playMotion();
  } else if (cmd == "SETPOS") {
    String posStr = getJsonValue(msg, "pos");
    String timeStr = getJsonValue(msg, "t");
    float pos = posStr.toFloat();
    float t = timeStr.toFloat();
    executeSetPos(pos, t);
  } else if (cmd == "LOAD") {
    // Simplified LOAD: the "metaUrl" field contains the path to a CSV file
    String url = getJsonValue(msg, "metaUrl");
    Serial.print(F("Command: LOAD from "));
    Serial.println(url);
    // In this prototype we assume the URL is a path in SPIFFS and we cannot
    // actually open files.  Production firmware should mount the filesystem
    // and parse the CSV file here.
  } else {
    Serial.print(F("Unknown command: "));
    Serial.println(cmd);
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println(F("MMD firmware skeleton starting..."));
  // 모터 드라이버 초기화, 엔드스톱 핀 설정, BLE 시작 등.

  // In the absence of BLE, we'll simulate receiving control messages via
  // the serial interface.  Users can send JSON commands from the serial
  // monitor (115200 bps) to exercise the control path.  For example:
  //   {"cmd":"PLAY"}
  //   {"cmd":"SETPOS","pos":5.0,"t":0.2}
  //   {"cmd":"LOAD","metaUrl":"/meta/meta_sample.json"}
}

void loop() {
  // Continuously poll Serial for incoming control messages.  In a real device
  // the BLE stack would deliver messages via a callback; here we read lines
  // terminated by a newline and treat them as JSON commands.
  static String input;
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\n') {
      // Process complete command line
      input.trim();
      if (input.length() > 0) {
        handleControlMessage(input);
      }
      input = "";
    } else {
      input += c;
    }
  }
  // Idle tasks can be performed here, e.g. monitoring sensors
  delay(20);
}
