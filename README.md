# MMD Firmware Starter

이 저장소는 맞춤형 모션 장치(MMD)를 위한 **ESP32‑S3** 기반 펌웨어 스켈레톤과 간단한 예제를 제공합니다.  
생산용 펌웨어를 개발하기 위한 출발점으로 사용하세요.

## 주요 구성

- **src/main.cpp** – 스텝모터 제어, CSV 기반 모션 재생, BLE 명령 처리 등을 위한 기본 코드 스켈레톤입니다.
- **platformio.ini** – PlatformIO를 사용하여 ESP32‑S3 보드로 빌드할 수 있는 설정입니다.
- **meta/meta_sample.json** & **meta/motion_sample.csv** – 샘플 메타 데이터와 모션 트랙입니다. 앱 또는 펌웨어에서 이 파일들을 읽어 동작을 테스트할 수 있습니다.
- **docs/EOL_Test_Guide.pdf** – 제조 라인에서 제품을 검사할 때 사용할 수 있는 엔드 오브 라인(EOL) 테스트 가이드입니다.

## 개발 환경 설정

### PlatformIO 사용 (권장)

1. Visual Studio Code와 PlatformIO 확장 플러그인을 설치합니다.
2. 본 저장소를 클론(clone)한 후 `platformio.ini`가 있는 루트를 열어 빌드합니다.
3. 보드와 포트를 적절히 설정한 뒤 `Upload`를 실행하면 ESP32‑S3에 펌웨어가 업로드됩니다.

### Arduino IDE 사용

이 프로젝트는 Arduino‐ESP32 프레임워크를 사용하도록 구성되어 있습니다. Arduino IDE를 사용하는 경우:

1. **Arduion IDE 2.x** 이상 버전을 설치합니다.
2. [Espressif ESP32 보드 매니저](https://docs.espressif.com/projects/arduino-esp32/en/latest/installing.html)를 추가하고 **ESP32‑S3** 보드를 선택합니다.
3. `src/main.cpp` 파일을 새로운 스케치로 열어 복사한 뒤 컴파일하고 업로드합니다.

## 실제 사용 예

### 1. 모션/음성 데이터 준비

1. `meta/meta_sample.json` 파일의 `sequence` 항목을 참고하여, 오디오 파일과 모션 CSV를 준비합니다.  
2. 각 CSV 파일은 다음 형식의 헤더를 가져야 합니다.  
   `time_sec,position_mm,velocity_mm_s,accel_mm_s2`

### 2. 펌웨어 플래시 및 테스트

1. ESP32‑S3 보드를 PC와 USB로 연결합니다.
2. PlatformIO 또는 Arduino IDE로 펌웨어를 업로드합니다.
3. 시리얼 모니터(115200 bps)를 열어 초기화 로그와 상태 메시지를 확인합니다.
4. 메타 데이터와 모션 CSV를 SPIFFS/microSD 또는 USB 카드에 넣고 장치에 연결합니다.

### 3. BLE를 통한 제어

펌웨어는 Bluetooth Low Energy(GATT) 서버로 동작하며 다음 특성을 제공합니다:

- `control` (Write without response) – 명령을 JSON 형태로 전송합니다. 예: `{"cmd":"PLAY","seq":0}`
- `status` (Notify) – 재생 상태와 위치를 JSON으로 제공합니다.
- `sync` (Write/Notify) – 오디오와의 동기화를 위해 현재 재생 시간을 공유합니다.

#### nRF Connect 앱으로 테스트하기

1. 휴대폰에 [**nRF Connect for Mobile**](https://play.google.com/store/apps/details?id=no.nordicsemi.android.mcp)를 설치하고 BLE 스캐닝을 실행합니다.
2. 장치를 선택하고 서비스가 `0000feed-0000-1000-8000-00805f9b34fb` UUID를 가진 것을 확인합니다.
3. `control` 특성에 다음과 같이 명령을 써서 동작을 시험할 수 있습니다:

```json
{"cmd":"LOAD","metaUrl":"/meta/meta_sample.json"}
```

재생을 시작하려면:

```json
{"cmd":"PLAY","seq":0}
```

### 4. 제조용 EOL 테스트

`docs/EOL_Test_Guide.pdf` 파일에는 생산 라인에서 제품을 검사할 때 사용할 수 있는 표준화된 테스트 절차가 포함되어 있습니다. 
테스트 모드 진입 및 명령 포맷에 대한 세부 사항을 확인하세요.

---

이 프로젝트는 기본적인 스켈레톤이며, 실제 제품에서 요구되는 안전 로직, OTA 업데이트, HMAC 서명 검증 등은 추가 개발이 필요합니다.  
이 저장소를 기반으로 자신만의 펌웨어를 확장해보세요!