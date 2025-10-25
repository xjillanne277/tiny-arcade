#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// === DISPLAY SETUP ===
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define SDA_PIN 8
#define SCL_PIN 9

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// === D-PAD PINS ===
#define BTN_UP     13
#define BTN_DOWN   14
#define BTN_LEFT   12
#define BTN_RIGHT  11

// === JOYSTICK PINS ===
#define JOY_X 5
#define JOY_Y 4
#define JOY_SW 10

// === BALL STATE ===
float ballX = SCREEN_WIDTH / 2;
float ballY = SCREEN_HEIGHT / 2;
float ballR = 5;
float ballScale = 1.0;
unsigned long jumpTime = 0;
bool jumping = false;

// === CONSTANTS ===
const float JOY_DEADZONE = 0.05;
const float JOY_SPEED = 1.5;
const int   DPAD_STEP = 2;
const unsigned long JUMP_DURATION = 300; // ms

void setup() {
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("SSD1306 failed to start");
    while (1);
  }
  display.clearDisplay();
  display.display();

  pinMode(BTN_UP, INPUT_PULLUP);
  pinMode(BTN_DOWN, INPUT_PULLUP);
  pinMode(BTN_LEFT, INPUT_PULLUP);
  pinMode(BTN_RIGHT, INPUT_PULLUP);

  pinMode(JOY_SW, INPUT_PULLUP);
}

void loop() {
  // === READ DPAD ===
  bool up    = digitalRead(BTN_UP)    == LOW;
  bool down  = digitalRead(BTN_DOWN)  == LOW;
  bool left  = digitalRead(BTN_LEFT)  == LOW;
  bool right = digitalRead(BTN_RIGHT) == LOW;

  // === READ JOYSTICK ===
  int xRaw = analogRead(JOY_X);
  int yRaw = analogRead(JOY_Y);
  bool joyPressed = digitalRead(JOY_SW) == LOW;

  // Normalize joystick values to −1…+1
  float xNorm = (xRaw - 2048) / 2048.0;
  float yNorm = (2048 - yRaw) / 2048.0; // invert Y again so UP = move up
  if (fabs(xNorm) < JOY_DEADZONE) xNorm = 0;
  if (fabs(yNorm) < JOY_DEADZONE) yNorm = 0;

  // === MOVE BALL ===
  // D-pad (works fine)
  if (up)    ballY -= DPAD_STEP;
  if (down)  ballY += DPAD_STEP;
  if (left)  ballX += DPAD_STEP;   // left = left
  if (right) ballX -= DPAD_STEP;   // right = right

  // Joystick (invert X for matching screen, Y now fixed)
  ballX -= xNorm * JOY_SPEED;
  ballY -= yNorm * JOY_SPEED; // subtract because display Y grows downward

  // Clamp to screen bounds
  if (ballX < ballR) ballX = ballR;
  if (ballX > SCREEN_WIDTH - ballR) ballX = SCREEN_WIDTH - ballR;
  if (ballY < ballR) ballY = ballR;
  if (ballY > SCREEN_HEIGHT - ballR) ballY = SCREEN_HEIGHT - ballR;

  // === JUMP ANIMATION ===
  if (joyPressed && !jumping) {
    jumping = true;
    jumpTime = millis();
  }
  if (jumping) {
    unsigned long t = millis() - jumpTime;
    float phase = (float)t / JUMP_DURATION;
    if (phase >= 1.0) {
      jumping = false;
      ballScale = 1.0;
    } else {
      ballScale = 1.0 + 0.5 * (phase < 0.5 ? phase * 2 : (1 - phase) * 2);
    }
  }

  // === DRAW ===
  display.clearDisplay();
  int r = (int)(ballR * ballScale);
  display.fillCircle((int)ballX, (int)ballY, r, SSD1306_WHITE);
  display.display();

  delay(20); // ~50 fps
}

