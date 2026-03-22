#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h>

/**
 * 프로젝트: Block Breaker C3 (사운드 에디션)
 * 부품: ESP32-C3 + 1.3" OLED(SH1106) + EC11 로터리 엔코더 + 패시브 부저
 * 연결: 
 *   OLED SDA -> GPIO 5
 *   OLED SCL -> GPIO 6
 *   Encoder A -> GPIO 3
 *   Encoder B -> GPIO 4
 *   Encoder PUSH -> GPIO 10
 *   Passive Buzzer (+) -> GPIO 7
 */

// 1. 디스플레이 인스턴스 (1.3인치 SH1106 I2C, 보드 방향에 맞춘 가로형 정방향)
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, /* reset=*/ U8X8_PIN_NONE, /* clock=*/ 6, /* data=*/ 5);

// 2. 핀 설정 (3번~10번 핀 집중 배치)
const int ENC_A = 3;
const int ENC_B = 4;
const int PUSH_PIN = 10;
const int BUZZER_PIN = 7;

// 3. 엔코더 설정 (인터럽트 방식)
volatile long encoderCount = 0;
void IRAM_ATTR encoderISR() {
  static uint8_t old_AB = 0;
  old_AB <<= 2;
  old_AB |= (digitalRead(ENC_A) << 1) | digitalRead(ENC_B);
  const int8_t enc_states[] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};
  encoderCount += enc_states[old_AB & 0x0f];
}

// 4. 효과음 재생 함수 (기존 tone 방식 활용)
void playSfx(int freq, int ms) {
  tone(BUZZER_PIN, freq, ms);
}

// 4.1 멜로디 재생용 구조체 (간단한 배열 기반)
void playMelody(int freqs[], int durs[], int count) {
  for(int i = 0; i < count; i++) {
    if(freqs[i] > 0) tone(BUZZER_PIN, freqs[i], durs[i]);
    else noTone(BUZZER_PIN);
    delay(durs[i] + 20); // 음 사이 간격
  }
}

// 5. 게임 변수 (가로형 128x64 전용 게임 월드 복구)
const int WORLD_W = 128;
const int WORLD_H = 64;

int paddleX = 52;
const int paddleW = 24; 
const int paddleH = 4;

float ballX = 64, ballY = 40;
float ballDX = 1.6, ballDY = -1.6;
const int ballSize = 2;

bool gameStarted = false;
int score = 0;
int highScore = 0;

const int ROWS = 3; 
const int COLS = 8; 
bool bricks[ROWS][COLS];

void initBricks() {
  for(int i=0; i<ROWS; i++) {
    for(int j=0; j<COLS; j++) bricks[i][j] = true;
  }
}

void setup() {
  Serial.begin(115200);
  
  // OLED 시작
  u8g2.begin();
  u8g2.setFontMode(1);
  u8g2.setBitmapMode(1);

  // 엔코더 및 부저 핀 설정
  pinMode(ENC_A, INPUT_PULLUP);
  pinMode(ENC_B, INPUT_PULLUP);
  pinMode(PUSH_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);
  
  attachInterrupt(digitalPinToInterrupt(ENC_A), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENC_B), encoderISR, CHANGE);
  
  initBricks();
}

void drawGame() {
  u8g2.clearBuffer();

  // [메인 화면: 가로형(128x64) 전체 게임 화면]
  u8g2.drawFrame(0, 0, WORLD_W, WORLD_H);
  u8g2.drawBox(paddleX, 58, paddleW, paddleH);
  u8g2.drawDisc((int)ballX, (int)ballY, ballSize, U8G2_DRAW_ALL);
  
  for(int i=0; i<ROWS; i++) {
    for(int j=0; j<COLS; j++) {
      if(bricks[i][j]) {
        u8g2.drawBox(j * 15 + 4, i * 6 + 7, 12, 4);
      }
    }
  }
  
  u8g2.setFont(u8g2_font_u8glib_4_tf);
  u8g2.setCursor(5, 5); u8g2.print("SCORE: "); u8g2.print(score);
  u8g2.setCursor(80, 5); u8g2.print("HI: "); u8g2.print(highScore);

  if(!gameStarted) {
    u8g2.setFont(u8g2_font_6x10_tf);
    u8g2.drawStr(25, 30, "BLOCK BREAKER");
    u8g2.drawStr(25, 45, "> PUSH TO START <");
  }
  
  u8g2.sendBuffer();
}

void updateGame() {
  if(!gameStarted) {
    if(digitalRead(PUSH_PIN) == LOW) {
      // 시작 효과음 (도-미-솔)
      playSfx(523, 100); delay(100);
      playSfx(659, 100); delay(100);
      playSfx(783, 150);
      
      gameStarted = true;
      ballX = 64; ballY = 50;
      ballDX = 1.6; ballDY = -1.6;
      score = 0;
      encoderCount = 0;
      initBricks();
    }
    return;
  }
  
  // 1. 패들 이동 (가로형 128px 월드 기준 복구)
  if (encoderCount < -25) encoderCount = -25;
  if (encoderCount > 25) encoderCount = 25;

  static long lastCount = 0;
  if(encoderCount != lastCount) {
    playSfx(100, 5);
    lastCount = encoderCount;
  }

  // 128px 가로 화면에서 패들 이동
  paddleX = 52 + (encoderCount * 2);
  if(paddleX < 1) paddleX = 1;
  if(paddleX > WORLD_W - paddleW - 1) paddleX = WORLD_W - paddleW - 1;
  
  // 2. 공 물리 연산
  ballX += ballDX;
  ballY += ballDY;
  
  // 3. 벽면 충돌 (128px 랜드스케이프 기준)
  if(ballX <= 2 || ballX >= WORLD_W - 2) {
    ballDX *= -1;
    playSfx(400, 10);
  }
  if(ballY <= 2) {
    ballDY *= -1;
    playSfx(400, 10);
  }
  
  // 4. 패들 충돌 (WORLD_H=64 기준 하단)
  if(ballY >= 58 && ballX >= paddleX && ballX <= paddleX + paddleW) {
    ballDY *= -1;
    ballY = 57; 
    ballDX = (ballX - (paddleX + paddleW/2.0)) / 3.0;
    playSfx(600, 20);
  }
  
  // 5. 벽돌 충돌 검사 (가로형 좌표 대응)
  int row = (int)(ballY - 7) / 6;
  int col = (int)(ballX - 4) / 15;
  if(row >= 0 && row < ROWS && col >= 0 && col < COLS) {
    if(bricks[row][col]) {
      bricks[row][col] = false;
      ballDY *= -1;
      score += 10;
      if(score > highScore) highScore = score;
      playSfx(1200, 20);
      
      // 승리 확인
      bool allCleared = true;
      for(int i=0; i<ROWS; i++) {
        for(int j=0; j<COLS; j++) {
          if(bricks[i][j]) { allCleared = false; break; }
        }
        if(!allCleared) break;
      }
      
      if(allCleared) {
        int mF[] = {523, 659, 783, 1046};
        int mD[] = {150, 150, 150, 400};
        playMelody(mF, mD, 4);
        gameStarted = false;
        initBricks();
      }
    }
  }
  
  // 6. 게임 오버
  if(ballY > WORLD_H) {
    playSfx(783, 150); delay(150);
    playSfx(659, 150); delay(150);
    playSfx(523, 300);
    
    gameStarted = false;
    encoderCount = 0;
    delay(500);
  }
}

void loop() {
  updateGame();
  drawGame();
  delay(10);
}
