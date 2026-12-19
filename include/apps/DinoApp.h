#pragma once
#include <Preferences.h>
#include "../App.h"

// Dino runner. Click = jump (instant, no click-counting delay), hold = menu.
// Ready screen: click to start. Dead: click to retry. Coming back from the menu pauses the game.
//
// Tuning (all in the "game constants" block below): jump height/length, speed ramp, spacing,
// when birds appear, night mode on/off.
//
// Sprites are the original bitmaps (1 bit per pixel, MSB first, rows padded to whole bytes).
// blitScaled() draws them scaled down to DINO_W x DINO_H / CACTUS sizes (see game constants),
// so no Adafruit library is needed. Hitboxes follow those sizes automatically.

static const uint8_t DINO_BMP[] PROGMEM = {   // 25x26
  0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0xfe, 0x00, 0x00, 0x06, 0xff, 0x00, 0x00, 0x0e, 0xff, 0x00,
  0x00, 0x0f, 0xff, 0x00, 0x00, 0x0f, 0xff, 0x00, 0x00, 0x0f, 0xff, 0x00, 0x00, 0x0f, 0xc0, 0x00,
  0x00, 0x0f, 0xfc, 0x00, 0x40, 0x0f, 0xc0, 0x00, 0x40, 0x1f, 0x80, 0x00, 0x40, 0x7f, 0x80, 0x00,
  0x60, 0xff, 0xe0, 0x00, 0x71, 0xff, 0xa0, 0x00, 0x7f, 0xff, 0x80, 0x00, 0x7f, 0xff, 0x80, 0x00,
  0x7f, 0xff, 0x80, 0x00, 0x3f, 0xff, 0x00, 0x00, 0x1f, 0xff, 0x00, 0x00, 0x0f, 0xfe, 0x00, 0x00,
  0x03, 0xfc, 0x00, 0x00, 0x01, 0xdc, 0x00, 0x00, 0x01, 0x8c, 0x00, 0x00, 0x01, 0x8c, 0x00, 0x00,
  0x01, 0x0c, 0x00, 0x00, 0x01, 0x8e, 0x00, 0x00
};
static const uint8_t TREE1_BMP[] PROGMEM = {  // 11x23
  0x1e, 0x00, 0x1f, 0x00, 0x1f, 0x40, 0x1f, 0xe0, 0x1f, 0xe0, 0xdf, 0xe0, 0xff, 0xe0, 0xff, 0xe0,
  0xff, 0xe0, 0xff, 0xe0, 0xff, 0xe0, 0xff, 0xe0, 0xff, 0xc0, 0xff, 0x00, 0xff, 0x00, 0x7f, 0x00,
  0x1f, 0x00, 0x1f, 0x00, 0x1f, 0x00, 0x1f, 0x00, 0x1f, 0x00, 0x1f, 0x00, 0x1f, 0x00
};
static const uint8_t TREE2_BMP[] PROGMEM = {  // 22x23
  0x1e, 0x01, 0xe0, 0x1f, 0x03, 0xe0, 0x1f, 0x4f, 0xe8, 0x1f, 0xff, 0xfc, 0x1f, 0xff, 0xfc, 0xdf,
  0xff, 0xfc, 0xff, 0xff, 0xfc, 0xff, 0xff, 0xfc, 0xff, 0xff, 0xfc, 0xff, 0xff, 0xfc, 0xff, 0xff,
  0xfc, 0xff, 0xef, 0xfc, 0xff, 0x83, 0xfc, 0xff, 0x03, 0xfc, 0xff, 0x03, 0xf8, 0x7f, 0x03, 0xe0,
  0x1f, 0x03, 0xe0, 0x1f, 0x03, 0xe0, 0x1f, 0x03, 0xe0, 0x1f, 0x03, 0xe0, 0x1f, 0x03, 0xe0, 0x1f,
  0x03, 0xe0, 0x1f, 0x03, 0xe0
};

class DinoApp : public App {
 public:
  DinoApp() {
    _cloudX[0] = 95; _cloudY[0] = 10;
    _cloudX[1] = 35; _cloudY[1] = 16;
  }

  bool wantsRawPress() override { return true; }

  void onEnter() override {
    loadHi();
    if (_state == G_PLAY) _state = G_PAUSED;     // came back from the menu mid-game
  }

  void onButton(Btn e) override {
    if (e != B_PRESS) return;
    unsigned long now = millis();
    switch (_state) {
      case G_READY:  startGame(now); jump(); break;
      case G_PLAY:   if (_onGround) jump(); else _buf = 4; break;   // buffered jump just before landing
      case G_PAUSED: _state = G_PLAY; _lastStep = now; break;
      case G_DEAD:   if (now - _deadAt > 700) { startGame(now); jump(); } break;
    }
  }

  void update(unsigned long now) override {
    if (now - _lastStep < 33) return;            // game logic at ~30 steps per second
    _lastStep = now;
    if (_state == G_PLAY) step(now);
  }

  void draw(U8G2& d, unsigned long now) override {
    bool night = NIGHT_MODE && _state != G_READY && ((_score / 700) % 2 == 1);
    int fg = night ? 0 : 1, bg = night ? 1 : 0;
    if (night) { d.setDrawColor(1); d.drawBox(0, 0, 128, 64); }
    d.setDrawColor(fg);

    for (int i = 0; i < 2; i++) cloud(d, (int)_cloudX[i], _cloudY[i]);
    d.drawHLine(0, GY, 128);
    if (_state != G_READY) groundTexture(d);

    for (int i = 0; i < MAX_OBS; i++) {
      if (!_obs[i].on) continue;
      int x = (int)_obs[i].x;
      if (_obs[i].type == 0)      blitScaled(d, x, GY - CACTUS_H + 1, TREE1_BMP, 11, 23, CACTUS1_W, CACTUS_H, 0);
      else if (_obs[i].type == 1) blitScaled(d, x, GY - CACTUS_H + 1, TREE2_BMP, 22, 23, CACTUS2_W, CACTUS_H, 0);
      else                        bird(d, x, BIRD_Y, ((_tick / 5) & 1) != 0);
    }

    int legs = 0;                                   // 0 both, 1 hide left, 2 hide right
    if (_state == G_PLAY && _onGround) legs = ((_tick / 4) & 1) ? 1 : 2;
    blitScaled(d, DX, GY - DINO_H + 1 - (int)_jy, DINO_BMP, 25, 26, DINO_W, DINO_H, legs);

    hud(d, now);

    if (_state == G_READY) {
      d.setFont(u8g2_font_7x13B_tr);
      drawCentered(d, 22, "DINO RUN");
      d.setFont(u8g2_font_5x7_tr);
      if ((now / 600) % 2 == 0) d.drawStr(50, 42, "click to start");
      drawCentered(d, 61, "click:jump  hold:menu");
    } else if (_state == G_PAUSED) {
      panel(d, bg, fg, 24, 18, 80, 28);
      d.setFont(u8g2_font_7x13B_tr);
      drawCentered(d, 33, "PAUSED");
      d.setFont(u8g2_font_5x7_tr);
      drawCentered(d, 42, "click to resume");
    } else if (_state == G_DEAD) {
      panel(d, bg, fg, 14, 12, 100, 40);
      d.setFont(u8g2_font_7x13B_tr);
      drawCentered(d, 27, "GAME OVER");
      d.setFont(u8g2_font_5x7_tr);
      char buf[28];
      if (_newHi) snprintf(buf, sizeof(buf), "NEW HIGH SCORE!");
      else        snprintf(buf, sizeof(buf), "SCORE %d  HI %d", _score, _hi);
      drawCentered(d, 38, buf);
      if (now - _deadAt > 700 && (now / 500) % 2 == 0) drawCentered(d, 47, "click to retry");
    }
    d.setDrawColor(1);
  }

 private:
  // ---- game constants (tweak here) ----
  static const bool NIGHT_MODE = true;          // invert the screen every 700 points
  static constexpr float GRAV   = 0.30f;        // jump: peak ~22 px, ~24 steps in the air
  static constexpr float JUMP_V = 3.6f;         // (longer hang time = easier timing at low speed)
  static constexpr float SPEED0 = 2.0f;         // px per step at the start
  static constexpr float SPEED_PER_POINT = 0.0026f;
  static constexpr float SPEED_MAX = 4.6f;
  static const int BIRD_FROM_SCORE = 250;       // birds appear after this score
  static const int GY = 54;                     // ground line
  static const int DX = 10;                     // dino x
  static const int BIRD_Y = 23;                 // birds fly over a standing dino: do NOT jump
  // sizes on screen in pixels (the original bitmaps are scaled to these; smaller = easier)
  static const int DINO_W = 18, DINO_H = 19;
  static const int CACTUS_H = 16, CACTUS1_W = 8, CACTUS2_W = 15;
  static const int MAX_OBS = 4;

  enum GState { G_READY, G_PLAY, G_PAUSED, G_DEAD };
  struct Obs { float x = 0; uint8_t type = 0; bool on = false; };   // 0 small cactus, 1 big cactus, 2 bird

  GState _state = G_READY;
  Obs _obs[MAX_OBS];
  float _dist = 0, _speed = SPEED0, _jy = 0, _vy = 0, _untilSpawn = 0;
  float _cloudX[2];
  int _cloudY[2];
  int _score = 0, _hi = 0, _lastHundred = 0, _buf = 0, _tick = 0;
  bool _onGround = true, _newHi = false, _hiLoaded = false;
  unsigned long _lastStep = 0, _deadAt = 0, _blinkUntil = 0;
  Preferences _prefs;

  // ---- game logic ----
  void loadHi() {
    if (_hiLoaded) return;
    _prefs.begin("dino", false);
    _hi = (int)_prefs.getUInt("hi", 0);
    _hiLoaded = true;
  }

  void startGame(unsigned long now) {
    for (int i = 0; i < MAX_OBS; i++) _obs[i].on = false;
    _dist = 0; _score = 0; _speed = SPEED0; _jy = 0; _vy = 0; _onGround = true;
    _buf = 0; _tick = 0; _lastHundred = 0; _blinkUntil = 0; _newHi = false;
    _untilSpawn = 70;
    _lastStep = now;
    _state = G_PLAY;
  }

  void jump() { _vy = JUMP_V; _onGround = false; _buf = 0; }

  static int obsW(int type) { return type == 0 ? CACTUS1_W : (type == 1 ? CACTUS2_W : 14); }

  void spawn() {
    int r = random(0, 100);
    int type = (_score >= BIRD_FROM_SCORE && r < 25) ? 2 : (r < 62 ? 0 : 1);
    for (int i = 0; i < MAX_OBS; i++) {
      if (!_obs[i].on) { _obs[i].on = true; _obs[i].x = 128; _obs[i].type = type; break; }
    }
    // distance until the next one: its own width + room to land and jump again (grows with speed)
    _untilSpawn = obsW(type) + 24 * _speed * 0.8f + 36 + random(0, 50);
  }

  static bool overlap(int a0, int b0, int a1, int b1, int c0, int d0, int c1, int d1) {
    return a0 <= c1 && a1 >= c0 && b0 <= d1 && b1 >= d0;
  }

  bool collides() {
    int dy = GY - DINO_H + 1 - (int)_jy;                   // sprite top
    for (int i = 0; i < MAX_OBS; i++) {
      if (!_obs[i].on) continue;
      int ox = (int)_obs[i].x, x0, y0, x1, y1;
      if (_obs[i].type == 2) { x0 = ox + 1; x1 = ox + 12; y0 = BIRD_Y + 1; y1 = BIRD_Y + 7; }
      else {
        int w = (_obs[i].type == 0) ? CACTUS1_W : CACTUS2_W;
        x0 = ox + 2; x1 = ox + w - 3; y0 = GY - CACTUS_H + 5; y1 = GY;   // smaller than the sprite: near misses are forgiven
      }
      // head, then body (a bit smaller than the sprite, so near misses are forgiven)
      if (overlap(DX + DINO_W / 2, dy + 1, DX + DINO_W - 3, dy + DINO_H * 2 / 5, x0, y0, x1, y1)) return true;
      if (overlap(DX + 3, dy + DINO_H * 2 / 5, DX + DINO_W * 2 / 3, dy + DINO_H - 2, x0, y0, x1, y1)) return true;
    }
    return false;
  }

  void die(unsigned long now) {
    _state = G_DEAD;
    _deadAt = now;
    if (_score > _hi) {
      _hi = _score;
      _newHi = true;
      if (_hiLoaded) _prefs.putUInt("hi", (uint32_t)_hi);
    }
  }

  void step(unsigned long now) {
    _speed = SPEED0 + _score * SPEED_PER_POINT;
    if (_speed > SPEED_MAX) _speed = SPEED_MAX;
    _dist += _speed;
    _score = (int)(_dist / 8);
    if (_score / 100 > _lastHundred) { _lastHundred = _score / 100; _blinkUntil = now + 800; }
    _tick++;

    if (!_onGround) {                                      // jump physics
      _jy += _vy;
      _vy -= GRAV;
      if (_jy <= 0) {
        _jy = 0; _vy = 0; _onGround = true;
        if (_buf > 0) jump();
      }
    }
    if (_buf > 0) _buf--;

    for (int i = 0; i < MAX_OBS; i++) {                    // obstacles
      if (!_obs[i].on) continue;
      _obs[i].x -= _speed;
      if (_obs[i].x < -24) _obs[i].on = false;
    }
    _untilSpawn -= _speed;
    if (_untilSpawn <= 0) spawn();

    for (int i = 0; i < 2; i++) {                          // clouds
      _cloudX[i] -= _speed * 0.25f;
      if (_cloudX[i] < -18) _cloudX[i] = 128 + random(0, 40);
    }

    if (collides()) die(now);
  }

  // ---- drawing helpers ----
  // Draws a 1-bit MSB-first bitmap (rows padded to whole bytes) scaled to dw x dh.
  // Each target pixel looks at the source pixels it covers and is on if >= 40% of them are set.
  // legs (dino only): 1 hides the left foot, 2 hides the right foot (running animation).
  static void blitScaled(U8G2& d, int x, int y, const uint8_t* bmp, int w, int h, int dw, int dh, int legs) {
    int bpr = (w + 7) / 8;
    for (int dr = 0; dr < dh; dr++) {
      int r0 = dr * h / dh, r1 = ((dr + 1) * h + dh - 1) / dh;
      int run = -1;
      for (int dc = 0; dc <= dw; dc++) {
        bool on = false;
        if (dc < dw) {
          int c0 = dc * w / dw, c1 = ((dc + 1) * w + dw - 1) / dw;
          int cnt = 0, area = (r1 - r0) * (c1 - c0);
          for (int r = r0; r < r1; r++)
            for (int c = c0; c < c1; c++)
              if (pgm_read_byte(&bmp[r * bpr + (c >> 3)]) & (0x80 >> (c & 7))) cnt++;
          on = cnt * 5 >= area * 2;
          if (legs && dr >= dh - 3) {
            if (legs == 1 && dc <= 7) on = false;
            if (legs == 2 && dc >= 8) on = false;
          }
        }
        if (on) { if (run < 0) run = dc; }
        else if (run >= 0) { d.drawHLine(x + run, y + dr, dc - run); run = -1; }
      }
    }
  }

  static void bird(U8G2& d, int x, int y, bool wingUp) {
    d.drawTriangle(x, y + 4, x + 5, y + 2, x + 5, y + 5);          // beak and head
    d.drawRBox(x + 4, y + 2, 9, 4, 1);                             // body
    d.drawBox(x + 12, y + 3, 2, 1);                                // tail
    if (wingUp) d.drawTriangle(x + 5, y + 2, x + 10, y + 2, x + 9, y - 3);
    else        d.drawTriangle(x + 5, y + 5, x + 10, y + 5, x + 9, y + 9);
  }

  static void cloud(U8G2& d, int x, int y) {
    d.drawHLine(x + 5, y, 5);
    d.drawHLine(x + 2, y + 1, 11);
    d.drawHLine(x, y + 3, 16);
  }

  void groundTexture(U8G2& d) {
    int off = (int)_dist;
    for (int c = off / 12; c <= off / 12 + 11; c++) {
      uint32_t h = (uint32_t)c * 2654435761u;
      h ^= h >> 13;
      if ((h >> 4) % 3 != 0) continue;
      int sx = c * 12 - off + (int)(h % 8);
      d.drawHLine(sx, GY + 3 + (int)((h >> 8) % 5) * 2, 2 + (int)((h >> 12) % 4));
    }
  }

  void panel(U8G2& d, int bg, int fg, int x, int y, int w, int h) {
    d.setDrawColor(bg); d.drawRBox(x, y, w, h, 4);
    d.setDrawColor(fg); d.drawRFrame(x, y, w, h, 4);
  }

  void hud(U8G2& d, unsigned long now) {
    d.setFont(u8g2_font_6x10_tr);
    char buf[24];
    bool blink = (_state == G_PLAY && !timeReached(now, _blinkUntil) && ((now / 120) & 1));
    if (_state == G_READY || blink) {
      if (_hi > 0) snprintf(buf, sizeof(buf), "HI %05d", _hi); else return;
    } else if (_hi > 0) snprintf(buf, sizeof(buf), "HI %05d  %05d", _hi, _score);
    else                snprintf(buf, sizeof(buf), "%05d", _score);
    d.drawStr(127 - d.getStrWidth(buf), 9, buf);
  }
};
