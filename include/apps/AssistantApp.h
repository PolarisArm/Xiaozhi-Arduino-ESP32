#pragma once
#include <Arduino.h>
#include <string>
#include <vector>
#include <Xiaozhi.h>
#include "../App.h"
#include "../face/Face.h"
#include "../face/Emotions.h"

// The Xiaozhi voice assistant, drawn with U8g2 on the 128x64 OLED.
//
// Xiaozhi runs in its own FreeRTOS tasks and only writes its state (status, emotion, chat text,
// popups) into DeskDisplay. This app READS that state about 10 times a second and draws it from
// the Arduino loop, so the OLED / I2C bus is only ever touched by one task.
//
//   single click   start / stop the conversation   (talk, then it answers; click again to stop)
//   double click   volume: 20 -> 40 -> 60 -> 80 -> 100 -> 20 ...
//   triple click   reconnect WiFi
//   long press     open the menu (like every app)
//
// Two views:
//   face view  nothing to read: the Buddy eyes show Xiaozhi's emotion, status text at the bottom
//   text view  Xiaozhi / you said something: header (status + small face) and word-wrapped text
//              that scrolls by itself when it is longer than the screen
// A popup (volume, "Reconnecting Wi-Fi...", ...) is a bar at the bottom.
class AssistantApp : public App {
 public:
  AssistantApp() { _face.snap(preset(E_IDLE).look); }

  void onEnter() override {
    _lastActivity = millis();
    _nextBlink = _lastActivity + 2000;
  }

  void onButton(Btn e) override {
    _lastActivity = millis();
    if (_emo == E_SLEEP || _emo == E_SLEEPY) { _emo = E_IDLE; _emoUntil = 0; }   // a press wakes it
    if (!Xiaozhi.isReady()) { toast("Starting..."); return; }
    switch (e) {
      case B_SINGLE: Xiaozhi.toggleChat(); break;
      case B_DOUBLE: nextVolume(); break;
      case B_TRIPLE: Xiaozhi.enterWifiConfig(); break;
      default: break;
    }
  }

  void update(unsigned long now) override {
    if (now - _lastStep < 33) return;                 // animation at ~30 Hz
    _lastStep = now;

    // ---- read Xiaozhi's state (a few times per second is plenty) ----
    if (now - _lastPoll >= 100) {
      _lastPoll = now;
      DeskDisplay* dd = DeskDisplay::Instance();
      if (dd) dd->GetState(_st);
      _devState = Xiaozhi.isReady() ? Xiaozhi.getState() : kDeviceStateStarting;
      _voice = Xiaozhi.isReady() && Xiaozhi.isVoiceDetected();

      if (_st.emotion_version != _seenEmotion) {      // Xiaozhi changed the emotion
        _seenEmotion = _st.emotion_version;
        setEmotion(emoFromName(_st.emotion), now);
        _lastActivity = now;
      }
      if (_st.chat_version != _seenChat) {            // new chat text: restart the scrolling
        _seenChat = _st.chat_version;
        _wrapDirty = true;
        _textSince = now;
        _lastActivity = now;
      }
      if (_devState != _lastDevState) { _lastDevState = _devState; _lastActivity = now; }
    }

    // ---- timed emotions end, then it gets sleepy when nobody talks to it ----
    if (_emoUntil && timeReached(now, _emoUntil)) { _emo = E_IDLE; _emoUntil = 0; }
    if (_emo == E_IDLE && _devState == kDeviceStateIdle && _st.chat_text.empty()) {
      unsigned long quiet = now - _lastActivity;
      if (quiet > 90000UL)      _emo = E_SLEEP;
      else if (quiet > 45000UL) _emo = E_SLEEPY;
    } else if ((_emo == E_SLEEP || _emo == E_SLEEPY) && (_devState != kDeviceStateIdle || !_st.chat_text.empty())) {
      _emo = E_IDLE;
    }

    updateBlink(now);
    if (timeReached(now, _nextGlance)) {              // the pupils wander
      _glX = random(-80, 81) / 100.0f;
      _glY = random(-40, 41) / 100.0f;
      _nextGlance = now + random(1200, 3500);
    }
    _face.step(targetLook(now), 0.28f, 0.2f);
  }

  void draw(U8G2& d, unsigned long now) override {
    bool hasText = !_st.chat_text.empty();
    if (hasText) drawTextView(d, now);
    else         drawFaceView(d, now);

    if (!_st.notification.empty()) drawToast(d, now, _st.notification);
    else if (!_localToast.empty() && !timeReached(now, _localToastUntil)) drawToast(d, now, _localToast);

    if (_devState == kDeviceStateListening) {         // mic indicator: small dot, big while it hears a voice
      d.setDrawColor(1);
      if (_voice) d.drawDisc(123, 4, 3); else d.drawCircle(123, 4, 2);
    }
  }

 private:
  Face _face;
  DeskDisplay::State _st;
  DeviceState _devState = kDeviceStateStarting, _lastDevState = kDeviceStateStarting;
  bool _voice = false;

  uint32_t _seenEmotion = 0, _seenChat = 0;
  unsigned long _lastStep = 0, _lastPoll = 0, _lastActivity = 0, _textSince = 0;

  // emotion
  Emo _emo = E_IDLE;
  unsigned long _emoUntil = 0;

  // blink + glance
  unsigned long _nextBlink = 2500, _blinkStart = 0, _blinkDur = 150, _nextGlance = 0;
  float _glX = 0, _glY = 0;

  // chat text (word-wrapped lines, rebuilt when the text changes)
  std::vector<std::string> _lines;
  bool _wrapDirty = true;

  // local popups (volume)
  std::string _localToast;
  unsigned long _localToastUntil = 0;

  static const int TEXT_TOP = 12;                     // text area: y 12..63 (header above)
  static const int LINE_H = 10;                       // 6x10 font
  static const int TEXT_W = 126;                      // usable width in pixels

  // ---------------------------------------------------------------- Xiaozhi emotion -> face
  // Xiaozhi sends these names: neutral happy laughing funny sad angry crying loving embarrassed
  // surprised shocked thinking winking cool relaxed delicious kissy confident sleepy silly confused
  // plus icon names for alerts (microchip_ai, triangle_exclamation, circle_xmark, cloud_slash...).
  static Emo emoFromName(const std::string& n) {
    if (n == "happy" || n == "laughing" || n == "funny" || n == "cool" || n == "relaxed" ||
        n == "delicious" || n == "confident")                       return E_HAPPY;
    if (n == "loving" || n == "kissy")                              return E_LOVE;
    if (n == "winking")                                             return E_WINK;
    if (n == "sad" || n == "crying" || n == "cloud_slash" || n == "circle_xmark") return E_SAD;
    if (n == "angry")                                               return E_ANGRY;
    if (n == "surprised" || n == "shocked")                         return E_OOH;
    if (n == "thinking" || n == "confused" || n == "microchip_ai")  return E_THINK;
    if (n == "embarrassed" || n == "triangle_exclamation")          return E_SCARED;
    if (n == "silly")                                               return E_DIZZY;
    if (n == "sleepy")                                              return E_SLEEPY;
    return E_IDLE;                                                  // neutral and anything unknown
  }

  void setEmotion(Emo e, unsigned long now) {
    _emo = e;
    Preset p = preset(e);
    _emoUntil = p.timed ? now + p.ms : 0;
  }

  Look targetLook(unsigned long now) {
    Preset p = preset(_emo);
    Look L = p.look;
    if (p.glance) {                                   // the normal face
      L.lookX = _glX;
      L.lookY = _glY;
      if (_devState == kDeviceStateListening) {       // listening: looks straight at you, eyes a bit wider
        L.lookX = 0; L.lookY = 0; L.eyeH += 3; L.eyeW += 1;
      } else if (_devState == kDeviceStateConnecting || _devState == kDeviceStateStarting) {
        L.lookX = 0.9f; L.lookY = -1.0f;              // waiting: looks up and away
      }
    }
    if (_emo == E_DIZZY) { L.offX = 3 * sinf(now / 300.0f); L.offY = 2 * cosf(now / 300.0f); }
    return L;
  }

  void startBlink(unsigned long now, unsigned long dur) { _blinkStart = now; _blinkDur = dur; }
  void updateBlink(unsigned long now) {
    if (_blinkStart && timeReached(now, _blinkStart + _blinkDur)) _blinkStart = 0;
    if (!_blinkStart && timeReached(now, _nextBlink) && _emo != E_SLEEP) {
      bool sleepy = (_emo == E_SLEEPY);
      startBlink(now, sleepy ? 450 : 150);
      _nextBlink = now + (sleepy ? random(1500, 3000) : random(2000, 5000));
    }
  }
  float blinkAmt(unsigned long now) const {
    if (!_blinkStart || !timeReached(now, _blinkStart)) return 0;
    unsigned long t = now - _blinkStart;
    if (t >= _blinkDur) return 0;
    return 1.0f - fabsf(1.0f - 2.0f * (float)t / _blinkDur);
  }

  // ---------------------------------------------------------------- volume
  void nextVolume() {
    int v = Xiaozhi.getVolume();
    int n = 20;
    for (int lv = 20; lv <= 100; lv += 20) if (lv > v) { n = lv; break; }
    Xiaozhi.setVolume(n);
    toast(std::string("Volume: ") + std::to_string(n));
  }

  void toast(const std::string& s) { _localToast = s; _localToastUntil = millis() + 1500; }

  // ---------------------------------------------------------------- text helpers
  // The OLED font only has Latin letters. Common typographic characters are turned into plain
  // ASCII, any other character (Chinese, emoji...) becomes a single '?'.
  static std::string foldAscii(const std::string& in) {
    std::string out;
    size_t i = 0, n = in.size();
    while (i < n) {
      unsigned char c = (unsigned char)in[i];
      if (c < 0x80) { out += (c == '\t' || c == '\r') ? ' ' : (char)c; i++; continue; }
      int len = (c >= 0xF0) ? 4 : (c >= 0xE0) ? 3 : (c >= 0xC0) ? 2 : 1;
      uint32_t cp = (len == 4) ? (c & 0x07) : (len == 3) ? (c & 0x0F) : (len == 2) ? (c & 0x1F) : 0;
      for (int k = 1; k < len && i + k < n; k++) cp = (cp << 6) | ((unsigned char)in[i + k] & 0x3F);
      i += len;
      switch (cp) {
        case 0x2018: case 0x2019: out += '\''; break;
        case 0x201C: case 0x201D: out += '"';  break;
        case 0x2013: case 0x2014: out += '-';  break;
        case 0x2026:              out += "..."; break;
        case 0x00A0:              out += ' ';  break;
        default:
          if (cp >= 0x00C0 && cp <= 0x00FF) out += '?';          // accented letters: font has none in this set
          else if (out.empty() || out.back() != '?') out += '?';
      }
    }
    return out;
  }

  // Word-wrap to TEXT_W pixels with the font that is currently set on d.
  void wrapText(U8G2& d, const std::string& text) {
    _lines.clear();
    std::string para;
    for (size_t i = 0; i <= text.size(); i++) {
      if (i == text.size() || text[i] == '\n') { wrapParagraph(d, para); para.clear(); }
      else para += text[i];
    }
    if (_lines.empty()) _lines.push_back("");
  }

  void wrapParagraph(U8G2& d, const std::string& p) {
    std::string cur, word;
    for (size_t i = 0; i <= p.size(); i++) {
      if (i < p.size() && p[i] != ' ') { word += p[i]; continue; }
      if (word.empty()) continue;
      std::string test = cur.empty() ? word : cur + " " + word;
      if ((int)d.getStrWidth(test.c_str()) <= TEXT_W) {
        cur = test;
      } else {
        if (!cur.empty()) _lines.push_back(cur);
        cur = word;
        while ((int)d.getStrWidth(cur.c_str()) > TEXT_W && cur.size() > 1) {   // a word wider than the screen
          size_t k = cur.size();
          while (k > 1 && (int)d.getStrWidth(cur.substr(0, k).c_str()) > TEXT_W) k--;
          _lines.push_back(cur.substr(0, k));
          cur = cur.substr(k);
        }
      }
      word.clear();
    }
    if (!cur.empty()) _lines.push_back(cur);
  }

  // ---------------------------------------------------------------- face view
  void drawFaceView(U8G2& d, unsigned long now) {
    std::string status = foldAscii(_st.status);
    if (!Xiaozhi.isReady() && status.empty()) status = "Starting";
    uint8_t fx = preset(_emo).fx;
    _face.draw(d, now, blinkAmt(now), 0, fx, status.empty() ? nullptr : status.c_str());
  }

  // ---------------------------------------------------------------- text view
  void drawTextView(U8G2& d, unsigned long now) {
    // header: status on the left, small face on the right, a line under it
    d.setFont(u8g2_font_6x10_tf);
    std::string status = foldAscii(_st.status);
    if (status.size() > 16) status.resize(16);
    d.drawStr(0, 9, status.c_str());
    miniFace(d, 108, 5, _emo);
    d.drawHLine(0, 11, 128);

    // body
    d.setFont(u8g2_font_6x10_tf);
    if (_wrapDirty) {
      std::string t = foldAscii(_st.chat_text);
      if (_st.chat_role == "user") t = "> " + t;      // what you said
      wrapText(d, t);
      _wrapDirty = false;
    }

    int visible = (64 - TEXT_TOP) / LINE_H;           // 5 lines
    int total = (int)_lines.size();
    int maxScroll = (total > visible) ? (total - visible) * LINE_H : 0;
    int scroll = 0;
    if (maxScroll > 0) {                              // long text: wait 1.5 s, then scroll slowly
      long t = (long)(now - _textSince) - 1500;
      if (t > 0) scroll = (int)min((long)maxScroll, t * LINE_H / 1800);
    }

    d.setClipWindow(0, TEXT_TOP, 127, 63);
    for (int i = 0; i < total; i++) {
      int y = TEXT_TOP + 8 + i * LINE_H - scroll;     // baseline
      if (y < TEXT_TOP || y > 64 + LINE_H) continue;
      d.drawStr(0, y, _lines[i].c_str());
    }
    d.setMaxClipWindow();
  }

  // small face in a 20 x 9 box centered on (cx, cy): same emotions as the big one, simplified
  void miniFace(U8G2& d, int cx, int cy, Emo e) {
    int lx = cx - 8, rx = cx + 3;                     // left edge of each eye
    switch (e) {
      case E_HAPPY: case E_WINK:
        for (int i = 0; i < 2; i++) { int x = (i ? rx : lx) + 2; d.drawLine(x - 2, cy + 2, x, cy - 1); d.drawLine(x, cy - 1, x + 2, cy + 2); }
        break;
      case E_LOVE:
        for (int i = 0; i < 2; i++) { int x = (i ? rx : lx) + 2; d.drawDisc(x - 1, cy - 1, 1); d.drawDisc(x + 2, cy - 1, 1); d.drawTriangle(x - 2, cy, x + 3, cy, x, cy + 3); }
        break;
      case E_SAD:
        d.drawRBox(lx, cy - 1, 5, 5, 1); d.drawRBox(rx, cy - 1, 5, 5, 1);
        d.drawLine(lx, cy - 3, lx + 5, cy - 1); d.drawLine(rx + 5, cy - 3, rx, cy - 1);
        break;
      case E_ANGRY:
        d.drawRBox(lx, cy - 1, 5, 5, 1); d.drawRBox(rx, cy - 1, 5, 5, 1);
        d.drawLine(lx, cy - 3, lx + 5, cy - 1); d.drawLine(rx, cy - 1, rx + 5, cy - 3);
        d.drawLine(lx + 5, cy - 3, lx + 5, cy - 3);
        break;
      case E_SLEEP: case E_SLEEPY: case E_YAWN: case E_SQUINT:
        d.drawHLine(lx, cy + 1, 6); d.drawHLine(rx, cy + 1, 6);
        break;
      case E_DIZZY:
        for (int i = 0; i < 2; i++) { int x = i ? rx : lx; d.drawLine(x, cy - 2, x + 4, cy + 2); d.drawLine(x + 4, cy - 2, x, cy + 2); }
        break;
      case E_OOH: case E_SCARED:
        d.drawRBox(lx - 1, cy - 4, 7, 9, 2); d.drawRBox(rx - 1, cy - 4, 7, 9, 2);
        break;
      case E_THINK:
        d.drawRBox(lx, cy - 4, 5, 6, 2); d.drawRBox(rx, cy - 4, 5, 6, 2);
        d.drawPixel(rx + 9, cy - 4);
        break;
      default:                                        // normal
        d.drawRBox(lx, cy - 3, 5, 7, 2); d.drawRBox(rx, cy - 3, 5, 7, 2);
        break;
    }
  }

  // ---------------------------------------------------------------- popup bar at the bottom
  void drawToast(U8G2& d, unsigned long now, const std::string& raw) {
    std::string s = foldAscii(raw);
    d.setFont(u8g2_font_6x10_tf);
    d.setDrawColor(1);
    d.drawBox(0, 52, 128, 12);
    d.setDrawColor(0);
    int w = d.getStrWidth(s.c_str());
    if (w <= 124) {
      d.drawStr((128 - w) / 2, 61, s.c_str());
    } else {                                          // too long: marquee
      int span = w + 24;
      int x = 2 - (int)((now / 30) % span);
      d.drawStr(x, 61, s.c_str());
      d.drawStr(x + span, 61, s.c_str());
    }
    d.setDrawColor(1);
  }
};
