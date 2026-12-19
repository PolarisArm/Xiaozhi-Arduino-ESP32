#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <math.h>
#include "config.h"

// MPU6500 motion sensor, plain I2C register access, no library.
//
// How it works:
//  * The sensor measures 200 times per second and stores every sample in its own FIFO
//    buffer (12 bytes: accel XYZ + gyro XYZ). We read the buffer from loop(), so no sample
//    is lost while the OLED is busy being updated (that takes ~25 ms).
//  * Every sample goes through detect():
//      fall  = total acceleration |a| drops to ~0 g (free fall), then a landing
//      shake = the acceleration, with gravity removed, swings back and forth
//              at least SHAKE_SWINGS times within SHAKE_WINDOW_MS
//  * Events are put in a small queue; main.cpp hands them to the active app (onMotion).

enum MotionEvent {
  MO_NONE,
  MO_FREEFALL,      // it started falling                (arg: 0)
  MO_IMPACT,        // the fall ended with a hit/landing (arg: peak acceleration in g)
  MO_SHAKE_START,   // someone started shaking it        (arg: 0)
  MO_SHAKE_END      // shaking stopped                   (arg: how long it was shaken, ms)
};

class Mpu6500 {
 public:
  // latest values (for the Motion page and for your own code)
  bool found = false;                      // the sensor answered on the I2C bus
  uint8_t whoami = 0;                      // WHO_AM_I register (0x70 for an MPU6500)
  float ax = 0, ay = 0, az = 1;            // acceleration in g
  float gx = 0, gy = 0, gz = 0;            // rotation in degrees per second
  float tempC = 0;                         // chip temperature
  float mag = 1;                           // total acceleration |a| in g (1.00 when still)
  float dyn = 0;                           // acceleration with gravity removed, in g (0 when still)
  float pitch = 0, roll = 0;               // tilt in degrees, from gravity
  bool falling = false, shaking = false;
  int swings = 0;                          // swings counted inside the shake window

  // for the Motion page graph: smallest/largest |a| since the page last reset them
  float magMin = 9, magMax = 0;

  // last event, for the Motion page (use these to tune config.h)
  MotionEvent lastEvent = MO_NONE;
  float lastArg = 0;
  unsigned long lastEventAt = 0;
  int lastFreeMs = 0;                      // how long the last fall lasted, ms

  bool begin() {
    if (!readRegs(MPUREG_WHO_AM_I, &whoami, 1) || whoami == 0x00 || whoami == 0xFF) {
      found = false;
      return false;
    }
    _warmup = 0; _lowCount = 0; _quiet = 0; _fails = 0;   // start detection from scratch
    falling = false;
    clearShake();
    writeReg(MPUREG_PWR_MGMT_1, 0x80);  delay(100);     // reset the chip
    writeReg(MPUREG_PWR_MGMT_1, 0x01);  delay(10);      // wake up, use the gyro clock
    writeReg(MPUREG_SMPLRT_DIV, 4);                     // 1000 / (1 + 4) = 200 samples per second
    writeReg(MPUREG_CONFIG, 0x40 | 0x03);               // FIFO stops when full, gyro filter 41 Hz
    writeReg(MPUREG_GYRO_CONFIG, 0x08);                 // +-500 deg/s  = 65.5 LSB per deg/s
    writeReg(MPUREG_ACCEL_CONFIG, 0x10);                // +-8 g        = 4096 LSB per g
    writeReg(MPUREG_ACCEL_CONFIG2, 0x01);               // accel filter 218 Hz
    resetFifo();
    found = true;
    return true;
  }

  // Call often from loop().
  void update(unsigned long now) {
    _nowMs = now;
    if (!found) {                                    // not there (yet): look again every 5 s, so plugging it in later works
      if (now - _lastTry > 5000) { _lastTry = now; begin(); }
      return;
    }
    if (now - _lastPoll < 10) return;
    _lastPoll = now;

    uint8_t c[2];
    if (!ok(readRegs(MPUREG_FIFO_COUNT_H, c, 2))) return;
    int bytes = ((c[0] & 0x1F) << 8) | c[1];
    if (bytes > 480) { resetFifo(); return; }        // FIFO overflowed, start clean

    int samples = bytes / 12;                        // only whole samples, keeps alignment
    while (samples > 0) {
      int take = samples > 8 ? 8 : samples;          // 8 samples = 96 bytes per I2C read
      uint8_t buf[96];
      if (!ok(readRegs(MPUREG_FIFO_RW, buf, take * 12))) return;
      for (int i = 0; i < take; i++) handleSample(buf + i * 12);
      samples -= take;
    }

    if (now - _lastTemp > 500) {                     // temperature changes slowly
      _lastTemp = now;
      uint8_t t[2];
      if (readRegs(MPUREG_TEMP_OUT_H, t, 2)) tempC = (int16_t)((t[0] << 8) | t[1]) / 333.87f + 21.0f;
    }
  }

  bool nextEvent(MotionEvent& e, float& arg) {
    if (_qHead == _qTail) return false;
    e = _q[_qHead].e;
    arg = _q[_qHead].arg;
    _qHead = (_qHead + 1) & 7;
    return true;
  }

 private:
  // registers (see the MPU6500 register map)
  static const uint8_t MPUREG_SMPLRT_DIV   = 0x19;
  static const uint8_t MPUREG_CONFIG       = 0x1A;
  static const uint8_t MPUREG_GYRO_CONFIG  = 0x1B;
  static const uint8_t MPUREG_ACCEL_CONFIG = 0x1C;
  static const uint8_t MPUREG_ACCEL_CONFIG2= 0x1D;
  static const uint8_t MPUREG_FIFO_EN      = 0x23;
  static const uint8_t MPUREG_TEMP_OUT_H   = 0x41;
  static const uint8_t MPUREG_USER_CTRL    = 0x6A;
  static const uint8_t MPUREG_PWR_MGMT_1   = 0x6B;
  static const uint8_t MPUREG_FIFO_COUNT_H = 0x72;
  static const uint8_t MPUREG_FIFO_RW      = 0x74;
  static const uint8_t MPUREG_WHO_AM_I     = 0x75;

  static const int SAMPLE_MS = 5;                    // 200 samples per second

  struct Evt { MotionEvent e; float arg; };
  Evt _q[8] = {};
  uint8_t _qHead = 0, _qTail = 0;

  unsigned long _nowMs = 0, _lastPoll = 0, _lastTemp = 0, _lastTry = 0;
  int _fails = 0;                                    // I2C reads that failed in a row
  unsigned long _clk = 1000;                         // our own clock: +5 ms per sample
  int _warmup = 0;                                   // ignore the first samples after start

  // fall
  int _lowCount = 0, _highCount = 0, _fallSamples = 0, _needLow = 0, _quiet = 0;
  float _peak = 0, _lowMin = 0, _lowMax = 0;

  // shake
  float _lp[3] = {0, 0, 1};                          // gravity estimate (slow low-pass of accel)
  float _dir[3] = {0, 0, 0};                         // direction of the last strong swing
  bool _haveDir = false;
  unsigned long _rev[8] = {0, 0, 0, 0, 0, 0, 0, 0};  // times of the last direction changes
  uint8_t _revHead = 0;
  unsigned long _lastRev = 0, _lastStrong = 0, _shakeStart = 0;

  // counts failed reads; after 30 in a row (~0.3 s) the sensor is treated as unplugged
  bool ok(bool success) {
    if (success) { _fails = 0; return true; }
    if (++_fails >= 30) { found = false; falling = false; clearShake(); }
    return false;
  }

  bool writeReg(uint8_t reg, uint8_t val) {
    Wire.beginTransmission((uint8_t)MPU_ADDR);
    Wire.write(reg);
    Wire.write(val);
    return Wire.endTransmission() == 0;
  }

  bool readRegs(uint8_t reg, uint8_t* out, uint8_t n) {
    Wire.beginTransmission((uint8_t)MPU_ADDR);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return false;   // repeated start
    if (Wire.requestFrom((uint8_t)MPU_ADDR, (uint8_t)n) != n) return false;
    for (uint8_t i = 0; i < n; i++) out[i] = Wire.read();
    return true;
  }

  void resetFifo() {
    writeReg(MPUREG_FIFO_EN, 0x00);
    writeReg(MPUREG_USER_CTRL, 0x04);                // reset the FIFO
    delay(1);
    writeReg(MPUREG_USER_CTRL, 0x40);                // FIFO on
    writeReg(MPUREG_FIFO_EN, 0x78);                  // accel XYZ + gyro XYZ go into the FIFO
  }

  void push(MotionEvent e, float arg) {
    lastEvent = e; lastArg = arg; lastEventAt = _nowMs;
    uint8_t next = (_qTail + 1) & 7;
    if (next == _qHead) return;                      // queue full, drop
    _q[_qTail].e = e;
    _q[_qTail].arg = arg;
    _qTail = next;
  }

  // one 12 byte sample: ax ay az gx gy gz, each a big-endian signed 16 bit number
  void handleSample(const uint8_t* b) {
    ax = (int16_t)((b[0] << 8) | b[1])   / 4096.0f;
    ay = (int16_t)((b[2] << 8) | b[3])   / 4096.0f;
    az = (int16_t)((b[4] << 8) | b[5])   / 4096.0f;
    gx = (int16_t)((b[6] << 8) | b[7])   / 65.5f;
    gy = (int16_t)((b[8] << 8) | b[9])   / 65.5f;
    gz = (int16_t)((b[10] << 8) | b[11]) / 65.5f;
    mag = sqrtf(ax * ax + ay * ay + az * az);
    roll  = atan2f(ay, az) * 57.29578f;
    pitch = atan2f(-ax, sqrtf(ay * ay + az * az)) * 57.29578f;
    if (mag < magMin) magMin = mag;
    if (mag > magMax) magMax = mag;
    _clk += SAMPLE_MS;

    if (_warmup < 100) {                             // first half second: settle
      _lp[0] = ax; _lp[1] = ay; _lp[2] = az;
      _warmup++;
      return;
    }

    // gravity removed: what is left is movement (a still sensor gives ~0, any offset or tilt is cancelled)
    float hx = ax - _lp[0], hy = ay - _lp[1], hz = az - _lp[2];
    dyn = sqrtf(hx * hx + hy * hy + hz * hz);
    if (!falling && mag > 0.5f) {                    // the gravity estimate follows tilt slowly, but not during a fall
      _lp[0] += hx * 0.01f; _lp[1] += hy * 0.01f; _lp[2] += hz * 0.01f;
    }
    detect(hx, hy, hz);
  }

  void clearShake() {
    shaking = false;
    swings = 0;
    _haveDir = false;
    for (int i = 0; i < 8; i++) _rev[i] = 0;
  }

  // a direction change of the swing, at most one per 50 ms (faster is the sensor ringing after a knock)
  void addReversal() {
    if (_clk - _lastRev < 50) return;
    _lastRev = _clk;
    _rev[_revHead] = _clk;
    _revHead = (_revHead + 1) & 7;
  }

  void detect(float hx, float hy, float hz) {
    // ---------- fall: free fall (|a| near 0), then a landing ----------
    if (!falling) {
      if (mag < FREEFALL_G) {
        // a real free fall is flat (|a| stays near 0); a shake only dips through that range for a moment
        if (_lowCount == 0) _lowMin = _lowMax = mag;
        if (mag < _lowMin) _lowMin = mag;
        if (mag > _lowMax) _lowMax = mag;
        if (_lowMax - _lowMin > 0.25f) { _lowCount = 1; _lowMin = _lowMax = mag; }   // too wobbly, start over
        else                           _lowCount++;
      } else {
        _lowCount = 0;
      }
      _needLow = shaking ? 30 : FREEFALL_MS / SAMPLE_MS;     // while shaking, a dip needs to last longer
      if (_lowCount >= _needLow) {
        falling = true;
        _fallSamples = 0;
        _highCount = 0;
        _peak = mag;
        clearShake();                                         // a fall is not a shake
        push(MO_FREEFALL, 0);
      }
    } else {
      _fallSamples++;
      if (mag > _peak) _peak = mag;
      _highCount = (mag > 0.8f) ? _highCount + 1 : 0;        // gravity is back
      bool hit  = (mag > IMPACT_G);                          // hard landing
      bool soft = (_highCount >= 4);                         // soft landing, or caught
      if (hit || soft) {
        falling = false;
        _lowCount = 0;
        _quiet = 1500 / SAMPLE_MS;                           // ignore shaking for 1.5 s (the bounce)
        lastFreeMs = (_needLow + _fallSamples) * SAMPLE_MS;
        push(MO_IMPACT, _peak);
      } else if (_fallSamples > 1500 / SAMPLE_MS) {          // no landing for 1.5 s, give up
        falling = false;
        _lowCount = 0;
      }
    }

    // ---------- shake: strong swings that keep changing direction ----------
    if (_quiet > 0) {
      _quiet--;
      if (_quiet == 0) { _lp[0] = ax; _lp[1] = ay; _lp[2] = az; }   // gravity estimate starts fresh
    }
    if (falling || _quiet > 0) { clearShake(); return; }

    if (dyn > SHAKE_G) {
      if (_haveDir && (hx * _dir[0] + hy * _dir[1] + hz * _dir[2]) < 0) addReversal();
      _dir[0] = hx; _dir[1] = hy; _dir[2] = hz;
      _haveDir = true;
      _lastStrong = _clk;
    } else if (_haveDir && _clk - _lastStrong > 300) {
      _haveDir = false;                                      // quiet for a while, forget the direction
    }

    swings = 0;
    unsigned long oldest = _clk;
    for (int i = 0; i < 8; i++) {
      if (_rev[i] && _clk - _rev[i] <= SHAKE_WINDOW_MS) {
        swings++;
        if (_rev[i] < oldest) oldest = _rev[i];
      }
    }
    if (!shaking) {
      if (swings >= SHAKE_SWINGS) { shaking = true; _shakeStart = oldest; push(MO_SHAKE_START, 0); }
    } else if (_clk - _lastRev > SHAKE_HOLD_MS) {
      shaking = false;
      float ms = (float)(_lastRev - _shakeStart);
      push(MO_SHAKE_END, ms);
      clearShake();
    }
  }
};

extern Mpu6500 mpu;   // defined in main.cpp
