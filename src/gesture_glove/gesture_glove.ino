/*
  ESP32 Gesture Glove - Gesture to Speech
  ----------------------------------------
  5 flex sensors + MPU6050 detect hand gestures. Each gesture plays a
  pre-recorded phrase from an SD card through a DFPlayer Mini -> amplifier -> speaker.
  An OLED shows live finger bend, mode and the last phrase spoken.

  Libraries (install via Library Manager):
    - Adafruit SSD1306, Adafruit GFX Library, Adafruit BusIO
    - Adafruit MPU6050, Adafruit Unified Sensor
    - DFRobotDFPlayerMini
  Board: "ESP32 Dev Module"
*/

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <DFRobotDFPlayerMini.h>
#include "config.h"
#include "gestures.h"

Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);
Adafruit_MPU6050 mpu;
HardwareSerial dfSerial(2);
DFRobotDFPlayerMini player;

// Calibration values (ADC) for each finger
int flatVal[5];
int fistVal[5];

// Live state
bool  bent[5]    = {false, false, false, false, false};
float bendT[5]   = {0, 0, 0, 0, 0};   // 0.0 = flat, 1.0 = fully bent
int   rawVal[5]  = {0, 0, 0, 0, 0};
bool  mpuOk      = false;
bool  modeB      = false;
float pitchDeg   = 0;

// Gesture trigger state
int  lastCandidate  = -1;
unsigned long candidateSince = 0;
int  lastPlayedTrack = -1;
bool armed = true;
unsigned long lastPlayMs = 0;
const char* lastPhrase = "";

unsigned long lastDisplayMs = 0;
unsigned long lastDebugMs = 0;

// ---------------- Display helpers ----------------
void showMessage(const char* l1, const char* l2 = nullptr, uint8_t size = 1) {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(size);
  display.setCursor(0, 8);
  display.println(l1);
  if (l2) {
    display.setTextSize(1);
    display.setCursor(0, 8 + 8 * size + 6);
    display.println(l2);
  }
  display.display();
}

void countdown(const char* l1, const char* l2, int secs) {
  for (int s = secs; s >= 1; s--) {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(0, 0);
    display.println(l1);
    display.setCursor(0, 12);
    display.println(l2);
    display.setTextSize(4);
    display.setCursor(52, 28);
    display.print(s);
    display.display();
    delay(1000);
  }
}

// ---------------- Flex sensors ----------------
int readFlex(uint8_t i) {
  long sum = 0;
  for (int k = 0; k < ADC_SAMPLES; k++) sum += analogRead(FLEX_PINS[i]);
  return sum / ADC_SAMPLES;
}

void captureAverage(int out[5], unsigned long durationMs) {
  long sum[5] = {0, 0, 0, 0, 0};
  int count = 0;
  unsigned long start = millis();
  while (millis() - start < durationMs) {
    for (int i = 0; i < 5; i++) sum[i] += readFlex(i);
    count++;
    delay(10);
  }
  for (int i = 0; i < 5; i++) out[i] = sum[i] / max(count, 1);
}

void runCalibration() {
  bool ok = false;
  while (!ok) {
    countdown("CALIBRATION 1/2", "Open hand, fingers flat", 3);
    showMessage("Reading...", "Keep hand open");
    captureAverage(flatVal, 2000);

    countdown("CALIBRATION 2/2", "Make a tight FIST", 3);
    showMessage("Reading...", "Hold the fist");
    captureAverage(fistVal, 2000);

    ok = true;
    for (int i = 0; i < 5; i++) {
      Serial.printf("Finger %d  flat=%d  fist=%d\n", i, flatVal[i], fistVal[i]);
      if (abs(fistVal[i] - flatVal[i]) < MIN_SPAN) {
        ok = false;
        char msg[32];
        snprintf(msg, sizeof(msg), "Finger %d: no change", i + 1);
        showMessage("Calib failed", msg);
        Serial.println(msg);
        delay(2500);
        break;
      }
    }
  }
  showMessage("Calibrated!", "Glove ready");
  delay(1000);
}

void updateFingers() {
  for (int i = 0; i < 5; i++) {
    rawVal[i] = readFlex(i);
    float span = (float)(fistVal[i] - flatVal[i]);
    float t = (float)(rawVal[i] - flatVal[i]) / span;  // works for either sensor direction
    bendT[i] = constrain(t, 0.0f, 1.0f);
    if (t > 0.5f + BEND_HYST) bent[i] = true;
    else if (t < 0.5f - BEND_HYST) bent[i] = false;
  }
}

// ---------------- Orientation (MPU6050) ----------------
void updateOrientation() {
  if (!mpuOk) { modeB = false; return; }
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);
  float p = atan2(-a.acceleration.x,
                  sqrt(a.acceleration.y * a.acceleration.y + a.acceleration.z * a.acceleration.z)) * 180.0f / PI;
  pitchDeg = 0.8f * pitchDeg + 0.2f * p;  // low-pass filter
  if (!modeB && fabs(pitchDeg) > PITCH_ON_DEG) modeB = true;
  else if (modeB && fabs(pitchDeg) < PITCH_OFF_DEG) modeB = false;
}

// ---------------- Gesture logic ----------------
int classify() {
  uint8_t mask = 0;
  for (int i = 0; i < 5; i++) if (bent[i]) mask |= (1 << i);
  for (int g = 0; g < GESTURE_COUNT; g++) if (GESTURES[g].pattern == mask) return g;
  return -1;
}

void speak(int track, const char* phrase) {
  player.playMp3Folder(track);   // plays /mp3/000X.mp3
  lastPhrase = phrase;
  lastPlayMs = millis();
  lastPlayedTrack = track;
  armed = false;
  Serial.printf("SPEAK track %d: %s\n", track, phrase);
}

void handleGesture() {
  int idx = classify();
  int track = (idx < 0) ? -1 : (modeB ? GESTURE_COUNT : 0) + idx + 1;
  unsigned long now = millis();

  if (track != lastCandidate) { lastCandidate = track; candidateSince = now; }
  if (track != lastPlayedTrack) armed = true;   // re-arm after the gesture changes
  if (track < 0) return;

  if (armed && (now - candidateSince >= HOLD_MS) && (now - lastPlayMs >= COOLDOWN_MS)) {
    speak(track, modeB ? GESTURES[idx].phraseB : GESTURES[idx].phraseA);
  }
}

// ---------------- UI ----------------
void updateDisplay() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  if (millis() - lastPlayMs < 2000 && lastPhrase[0] != '\0') {
    display.setTextSize(2);
    display.setCursor(0, 10);
    display.println(lastPhrase);
    display.display();
    return;
  }

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(modeB ? "MODE B (up)" : "MODE A (level)");

  const char* names[5] = {"T", "I", "M", "R", "P"};
  for (int i = 0; i < 5; i++) {
    int x = 6 + i * 24;
    int h = (int)(bendT[i] * 30);
    display.drawRect(x, 14, 16, 32, SSD1306_WHITE);
    if (bent[i]) display.fillRect(x, 14 + 32 - h - 1, 16, h + 1, SSD1306_WHITE);
    else         display.fillRect(x + 6, 14 + 32 - h - 1, 4, h + 1, SSD1306_WHITE);
    display.setCursor(x + 5, 50);
    display.print(names[i]);
  }
  display.setCursor(0, 57);
  display.print(lastPhrase);
  display.display();
}

// ---------------- Setup / loop ----------------
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\nESP32 Gesture Glove starting...");

  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(400000);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED not found! Check wiring / address.");
    while (true) delay(1000);
  }
  showMessage("Gesture Glove", "Starting...", 2);

  mpuOk = mpu.begin(0x68, &Wire);
  if (mpuOk) {
    mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
  } else {
    Serial.println("MPU6050 not found - running in Mode A only.");
    showMessage("MPU6050 missing", "Mode A only");
    delay(1500);
  }

  dfSerial.begin(9600, SERIAL_8N1, DF_RX_PIN, DF_TX_PIN);
  delay(1000);
  while (!player.begin(dfSerial, true, true)) {
    Serial.println("DFPlayer error: check wiring and SD card (FAT32).");
    showMessage("DFPlayer/SD error", "Check wiring & card");
    delay(2000);
  }
  player.setTimeOut(500);
  player.volume(DF_VOLUME);
  player.EQ(DFPLAYER_EQ_NORMAL);
  player.outputDevice(DFPLAYER_DEVICE_SD);
  Serial.println("DFPlayer ready.");

  runCalibration();
}

void loop() {
  updateFingers();
  updateOrientation();
  handleGesture();

  if (millis() - lastDisplayMs > 100) { lastDisplayMs = millis(); updateDisplay(); }

  if (player.available()) { player.readType(); player.read(); }  // drain DFPlayer messages

#if DEBUG_SERIAL
  if (millis() - lastDebugMs > 500) {
    lastDebugMs = millis();
    Serial.printf("raw: %4d %4d %4d %4d %4d | bent: %d%d%d%d%d | pitch: %.1f | mode %c\n",
                  rawVal[0], rawVal[1], rawVal[2], rawVal[3], rawVal[4],
                  bent[0], bent[1], bent[2], bent[3], bent[4], pitchDeg, modeB ? 'B' : 'A');
  }
#endif
  delay(10);
}
