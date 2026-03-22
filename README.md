# Block Breaker C3 (Sound & Optimization Edition)

![게임 화면 1](screenshot/screenshot1.png)
![게임 화면 2](screenshot/screenshot2.webp)
![게임 화면 3](screenshot/screenshot3.webp)

ESP32-C3 기반의 **로터리 엔코더 제어 블록 깨기 게임**입니다. 사운드 피드백 강화와 점프선 정리를 위한 최적화된 핀 배치를 특징으로 합니다.

## 🚀 프로젝트 개요
이 프로젝트는 ESP32-C3 MCU와 1.3인치 OLED(SH1106), EC11 로터리 엔코더, 패시브 부저를 결합하여 만든 클래식 아케이드 게임입니다. 게임 플레이 중 발생하는 모든 이벤트(충돌, 승리, 패배, 입력)를 사운드로 피드백하여 몰입감을 극대화했습니다.

## 🛠 하드웨어 구성
- **MCU**: ESP32-C3 (DevKitM-1 등)
- **Display**: 1.3" OLED (SH1106 I2C, 128x64 해상도)
- **Controller**: EC11 로터리 엔코더 (Push 버튼 포함)
- **Sound**: Passive Buzzer (7번 핀)

## 📍 배선 정보 (Pin Map)
배선의 간소함을 위해 3번~10번 핀 사이로 집중 배치되었습니다.

| 부품 | 핀 이름 | ESP32-C3 GPIO | 비고 |
| :--- | :--- | :--- | :--- |
| **OLED** | SDA | **GPIO 5** | I2C Data |
| **OLED** | SCL | **GPIO 6** | I2C Clock |
| **Encoder** | A (CLK) | **GPIO 3** | Interrupt 필수 |
| **Encoder** | B (DT) | **GPIO 4** | Interrupt 필수 |
| **Encoder** | Switch (SW) | **GPIO 10** | Push to Start |
| **Buzzer** | Positive (+) | **GPIO 7** | Passive Buzzer |

## 💻 주요 기술 로직

### 1. 로터리 엔코더 (Interrupt Service Routine)
- `CHANGE` 인터럽트를 활용하여 노브의 회전 방향을 실시간으로 감지합니다.
- 조작 지연을 방지하기 위해 패들이 화면 끝에 닿으면 엔코더 카운트값이 더 이상 증가/감소하지 않도록 **Clamping** 처리가 적용되었습니다.

### 2. 사운드 시스템 (Sound Engine)
- `tone()` 함수를 기반으로 비차단 효과음을 구현했습니다.
- **클릭 효과음**: 노브 회전 시마다 5ms의 아주 짧은 `100Hz` 사운드를 출력하여 물리적인 타격감을 제공합니다.
- **멜로디 시스템**: `playMelody()` 함수를 통해 시작, 패배, 승리 시 각기 다른 화음을 연주합니다.

### 3. 게임 엔진 및 물리
- **화면 모드**: 보드 방향에 맞춘 `U8G2_R0` (조정 가능) 가로형 랜드스케이프 모드.
- **충돌 판정**: 벽면(3방향), 패들, 벽돌과의 충돌을 물리 수식으로 계산하여 공의 궤적을 변경합니다.
- **승리 조건**: 모든 벽돌 객체(`bricks[ROWS][COLS]`)가 `false`가 되면 승리 사운드와 함께 게임이 초기화됩니다.

## ⚙️ 설정 및 빌드
- **Framework**: Arduino ESP32
- **IDE**: PlatformIO
- **Library Dependency**: 
  - `olikraus/U8g2@^2.35.19` (디스플레이 제어)
  - `Wire` (I2C 통신)

```ini
; platformio.ini 설정 예시
[env:esp32-c3-devkitm-1]
platform = espressif32
board = esp32-c3-devkitm-1
framework = arduino
monitor_speed = 115200
lib_deps = olikraus/U8g2@^2.35.19
```

## 📜 라이선스
본 프로젝트는 교육 및 취미 목적으로 작성되었습니다. 자유롭게 수정 및 배포가 가능합니다.
