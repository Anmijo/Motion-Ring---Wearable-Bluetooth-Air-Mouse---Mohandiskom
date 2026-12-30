/*
 * Motion Ring v2 — Drift-Free Wearable Bluetooth Air Mouse
 * Hardware:
 *   - Seeed Studio XIAO ESP32C3 (works with either XIAO_ESP32C3 or ESP32C3 Dev Module)
 *   - MPU6050 (GY-521): VCC -> 3V3, GND -> GND, SDA -> D4 (GPIO6), SCL -> D5 (GPIO7)
 *   - TTP223 Touch:     VCC -> 3V3, GND -> GND, I/O -> D1 (GPIO3)
 *   - 3.7V 300mAh Cell: (+) -> Slide Switch -> BAT+, (-) -> BAT-
 *
 * Controls (Single Touch Sensor):
 *   - Move hand/finger in air     -> Move cursor
 *   - Single quick tap            -> Left click
 *   - Double tap (within 320 ms)  -> Right click
 *   - Hold + tilt wrist up/down   -> Scroll wheel (reels/pages)
 *   - Hold still for 2.5 seconds  -> Manual gyro re-calibration
 */

#include <Wire.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <BleMouse.h>

// -------------------- PIN DEFINITIONS (Raw GPIOs for XIAO ESP32C3) --------------------
constexpr int TOUCH_PIN = 3;   // XIAO D1 = GPIO3
constexpr int I2C_SDA   = 6;   // XIAO D4 = GPIO6
constexpr int I2C_SCL   = 7;   // XIAO D5 = GPIO7

// -------------------- TUNING PARAMETERS --------------------
// Flip to -1.0f or 1.0f if cursor or scroll moves opposite to your hand
constexpr float INVERT_X         = -1.0f;
constexpr float INVERT_Y         =  1.0f;
constexpr float INVERT_SCROLL    =  1.0f;

constexpr float CURSOR_SENS      = 14.0f;   // Higher = faster cursor
constexpr float SCROLL_SENS      =  2.2f;   // Higher = faster scrolling
constexpr float GYRO_DEADZONE    = 0.09f;   // rad/s below this is ignored (stops creep)
constexpr float AUTOZERO_THRESH  = 0.14f;   // rad/s below this tracks out thermal drift
constexpr float AUTOZERO_RATE    = 0.01f;   // How fast bias auto-corrects while still
constexpr float SMOOTHING_ALPHA  = 0.35f;   // 0.1 = smoother/slower, 0.8 = snappier

// Gesture timing (milliseconds)
constexpr unsigned long HOLD_THRESHOLD_MS   = 280;   // Hold longer than this = scroll mode
constexpr unsigned long DOUBLE_TAP_MS       = 320;   // Max gap between taps for right click
constexpr unsigned long RECALIBRATE_HOLD_MS = 2500;  // Hold still this long to re-zero gyro
constexpr unsigned long LOOP_INTERVAL_MS    = 12;    // ~83 Hz BLE HID update rate

// -------------------- OBJECTS & STATE --------------------
Adafruit_MPU6050 mpu;
BleMouse bleMouse("Motion Ring", "DIY", 100);

float gyroOffsetX = 0.0f;
float gyroOffsetY = 0.0f;
float gyroOffsetZ = 0.0f;

float smoothVx = 0.0f;
float smoothVy = 0.0f;
float scrollAccum = 0.0f;

bool lastTouch = false;
unsigned long touchDownTime = 0;
unsigned long lastTapTime = 0;
bool waitingForDoubleTap = false;
bool inScrollMode = false;
bool didRecalibrate = false;
unsigned long lastLoopMs = 0;

// -------------------- CALIBRATION --------------------
void calibrateGyro(int samples = 250) {
  float sumX = 0.0f, sumY = 0.0f, sumZ = 0.0f;
  sensors_event_t a, g, temp;

  for (int i = 0; i < samples; i++) {
    mpu.getEvent(&a, &g, &temp);
    sumX += g.gyro.x;
    sumY += g.gyro.y;
    sumZ += g.gyro.z;
    delay(4);
  }
  gyroOffsetX = sumX / samples;
  gyroOffsetY = sumY / samples;
  gyroOffsetZ = sumZ / samples;
  smoothVx = 0.0f;
  smoothVy = 0.0f;
}

void setup() {
  Serial.begin(115200);
  pinMode(TOUCH_PIN, INPUT);

  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(400000);

  if (!mpu.begin()) {
    Serial.println("MPU6050 not found! Check 3V3, GND, D4 (GPIO6), D5 (GPIO7).");
    while (true) {
      delay(500);
    }
  }

  mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  Serial.println("Keep ring still — calibrating gyro...");
  delay(500);
  calibrateGyro(250);
  Serial.println("Calibration done. Starting Bluetooth HID...");

  bleMouse.begin();
}

void loop() {
  unsigned long now = millis();
  if (now - lastLoopMs < LOOP_INTERVAL_MS) return;
  lastLoopMs = now;

  if (!bleMouse.isConnected()) return;

  // 1. Read IMU & remove zero-rate offset
  sensors_event_t a, g, temp;
  mpu.getEvent(&a, &g, &temp);

  // Typical flat mounting: Z = yaw (left/right), Y = pitch (up/down)
  // Swap g.gyro.y / g.gyro.x if your GY-521 is rotated 90 degrees
  float yawRate   = g.gyro.z - gyroOffsetZ;
  float pitchRate = g.gyro.y - gyroOffsetY;

  // Auto-track slow thermal gyro drift whenever the ring is mostly still
  if (fabsf(yawRate) < AUTOZERO_THRESH && fabsf(pitchRate) < AUTOZERO_THRESH) {
    gyroOffsetZ += yawRate   * AUTOZERO_RATE;
    gyroOffsetY += pitchRate * AUTOZERO_RATE;
  }

  // Apply deadzone to eliminate jitter and slow creep
  if (fabsf(yawRate)   < GYRO_DEADZONE) yawRate   = 0.0f;
  if (fabsf(pitchRate) < GYRO_DEADZONE) pitchRate = 0.0f;

  // Exponential smoothing + clean zero-snap
  smoothVx = SMOOTHING_ALPHA * (yawRate * INVERT_X)   + (1.0f - SMOOTHING_ALPHA) * smoothVx;
  smoothVy = SMOOTHING_ALPHA * (pitchRate * INVERT_Y) + (1.0f - SMOOTHING_ALPHA) * smoothVy;

  if (yawRate == 0.0f && fabsf(smoothVx) < 0.05f)   smoothVx = 0.0f;
  if (pitchRate == 0.0f && fabsf(smoothVy) < 0.05f) smoothVy = 0.0f;

  // 2. Read TTP223 Touch Sensor (active HIGH)
  bool touch = (digitalRead(TOUCH_PIN) == HIGH);

  if (touch && !lastTouch) {
    touchDownTime = now;
    inScrollMode = false;
    didRecalibrate = false;
  }
  else if (touch && lastTouch) {
    unsigned long heldFor = now - touchDownTime;

    if (heldFor >= HOLD_THRESHOLD_MS) {
      inScrollMode = true;
      waitingForDoubleTap = false;

      if (!didRecalibrate && heldFor >= RECALIBRATE_HOLD_MS &&
          fabsf(yawRate) < 0.08f && fabsf(pitchRate) < 0.08f) {
        calibrateGyro(150);
        didRecalibrate = true;
        Serial.println("Gyro re-calibrated.");
      }
    }
  }
  else if (!touch && lastTouch) {
    unsigned long pressDuration = now - touchDownTime;
    if (!inScrollMode && pressDuration < HOLD_THRESHOLD_MS) {
      if (waitingForDoubleTap && (now - lastTapTime) <= DOUBLE_TAP_MS) {
        bleMouse.click(MOUSE_RIGHT);
        waitingForDoubleTap = false;
      } else {
        waitingForDoubleTap = true;
        lastTapTime = now;
      }
    }
    inScrollMode = false;
    scrollAccum = 0.0f;
  }

  lastTouch = touch;

  // Fire single left-click if double-tap window expired
  if (waitingForDoubleTap && (now - lastTapTime) > DOUBLE_TAP_MS) {
    bleMouse.click(MOUSE_LEFT);
    waitingForDoubleTap = false;
  }

  // 3. Send BLE HID Cursor or Scroll report
  if (inScrollMode) {
    scrollAccum += smoothVy * SCROLL_SENS * INVERT_SCROLL;
    int8_t wheel = (int8_t)scrollAccum;
    if (wheel != 0) {
      bleMouse.move(0, 0, wheel);
      scrollAccum -= wheel;
    }
  } else {
    int8_t dx = (int8_t)constrain(roundf(smoothVx * CURSOR_SENS), -127, 127);
    int8_t dy = (int8_t)constrain(roundf(smoothVy * CURSOR_SENS), -127, 127);
    if (dx != 0 || dy != 0) {
      bleMouse.move(dx, dy);
    }
  }
}
