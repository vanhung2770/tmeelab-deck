#include <Arduino.h>
#include <WiFi.h>
#include <WiFiUdp.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <LittleFS.h>
#include <ArduinoJson.h>

#include "lgfx_cyd2usb.h"
#include "fonts_vn.h"
#include "icons.h"
#include "tmeelab_logo.h"

// ============================================================================
// TMEElab DECK v5 - ESP32-CYD (2USB / ST7789)
// - On-device "Cài đặt Deck": Wi-Fi Scanner + Touch QWERTY Keyboard + Light/Dark Theme
// - Clean "TMEElab" branding (no .com) + Mascot Standby Screen + Ready Banner
// - UDP Auto-Discovery (8766), Auto-Sleep, Live Clock/CPU/RAM, Toast, 4 Tabs, PNG icons
// ============================================================================

static LGFX_CYD2USB lcd;
static Preferences prefs;
static WiFiUDP udp;
static bool udpStarted = false;

// CYD Onboard RGB LED pins (Active LOW)
constexpr int LED_R_PIN = 4;
constexpr int LED_G_PIN = 16;
constexpr int LED_B_PIN = 17;

// Brand accents
constexpr uint32_t COL_SKY         = 0x38BDF8;
constexpr uint32_t COL_SKY_DEEP    = 0x0EA5E9;
constexpr uint32_t COL_PINK        = 0xF472B6;
constexpr uint32_t COL_GREEN       = 0x22C55E;
constexpr uint32_t COL_GREEN_BRT   = 0x4ADE80;
constexpr uint32_t COL_TOGGLE_ON   = 0xB91C1C;

// Screen layout (320 x 240)
constexpr int SCREEN_W = 320;
constexpr int SCREEN_H = 240;

constexpr int GRID_X0  = 7;
constexpr int GRID_Y0  = 25;
constexpr int TILE_W   = 73;
constexpr int TILE_H   = 69;
constexpr int TILE_GAP = 5;
constexpr int TILE_R   = 10;

constexpr int SLIDER_Y     = 176;
constexpr int SLIDER_H     = 26;
constexpr int SLIDER_X1    = 34;
constexpr int SLIDER_X2    = 272;
constexpr int SLIDER_CY    = SLIDER_Y + 13;

constexpr int TAB_Y    = 207;
constexpr int TAB_H    = 26;
constexpr int MAX_TABS = 4;

constexpr int BOOT_BTN_PIN = 0;
constexpr uint16_t UDP_DISCOVERY_PORT = 8766;

struct DeckButton {
  char label[28];
  uint32_t color;
  uint8_t icon;
  bool requireConfirm;
  bool enabled;
  bool hasImg;
  uint32_t imgHash;
  uint8_t toggleKind; // 0=none, 1=speaker_mute, 2=mic_mute
};

static uint8_t tabCount = 3;
static char tabNames[MAX_TABS][16] = { "Home", "Media", "Coding", "3D Print" };

static DeckButton buttons[MAX_TABS][8] = {
  {
    { "Chrome",        0x31784F, ICON_CHROME,    false, true, false, 0, 0 },
    { "ChatGPT",       0x2F6B6B, ICON_CHATGPT,   false, true, false, 0, 0 },
    { "Chụp ảnh",      0x3E649E, ICON_CAMERA,    false, true, false, 0, 0 },
    { "Khóa PC",       0x6E4F6E, ICON_LOCK,      true,  true, false, 0, 0 },
    { "File Explorer", 0x9A7B36, ICON_FOLDER,    false, true, false, 0, 0 },
    { "Task Manager",  0x4B6387, ICON_TASKMGR,   false, true, false, 0, 0 },
    { "Settings",      0x586575, ICON_SETTINGS,  false, true, false, 0, 0 },
    { "Tắt PC",        0x8A3B47, ICON_POWER,     true,  true, false, 0, 0 }
  },
  {
    { "Play/Pause",    0x31784F, ICON_PLAYPAUSE, false, true, false, 0, 0 },
    { "Bài trước",     0x2F6B6B, ICON_PREV,      false, true, false, 0, 0 },
    { "Bài tiếp",      0x3E649E, ICON_NEXT,      false, true, false, 0, 0 },
    { "Tắt tiếng",     0x6E4F6E, ICON_MUTE,      false, true, false, 0, 1 },
    { "YouTube",       0x9B353F, ICON_YOUTUBE,   false, true, false, 0, 0 },
    { "Spotify",       0x2A784B, ICON_SPOTIFY,   false, true, false, 0, 0 },
    { "Tắt Mic",       0x4B6387, ICON_MIC_MUTE,  false, true, false, 0, 2 },
    { "Âm thanh",      0x586575, ICON_MIXER,     false, true, false, 0, 0 }
  },
  {
    { "VS Code",       0x2C64A8, ICON_VSCODE,    false, true, false, 0, 0 },
    { "Terminal",      0x2D6D58, ICON_TERMINAL,  false, true, false, 0, 0 },
    { "GitHub",        0x5C4C7E, ICON_GITHUB,    false, true, false, 0, 0 },
    { "Format",        0x2F6B6B, ICON_FORMAT,    false, true, false, 0, 0 },
    { "Comment",       0x9A7B36, ICON_COMMENT,   false, true, false, 0, 0 },
    { "Tìm kiếm",      0x4B6387, ICON_SEARCH,    false, true, false, 0, 0 },
    { "Chạy / F5",     0x31784F, ICON_RUN,       false, true, false, 0, 0 },
    { "DevTools",      0x8A3B47, ICON_DEVTOOLS,  false, true, false, 0, 0 }
  },
  {
    { "Bambu Studio",  0x31784F, ICON_SETTINGS,  false, true,  false, 0, 0 },
    { "TMEElab Web",   0x0EA5E9, ICON_CHATGPT,   false, true,  false, 0, 0 },
    { "Canva",         0x6E4F6E, ICON_CAMERA,    false, true,  false, 0, 0 },
    { "Chụp ảnh",      0x3E649E, ICON_CAMERA,    false, true,  false, 0, 0 },
    { "",              0x1E2837, 0,              false, false, false, 0, 0 },
    { "",              0x1E2837, 0,              false, false, false, 0, 0 },
    { "",              0x1E2837, 0,              false, false, false, 0, 0 },
    { "",              0x1E2837, 0,              false, false, false, 0, 0 }
  }
};

enum ScreenMode : uint8_t {
  MODE_STANDBY = 0,
  MODE_READY_BANNER,
  MODE_DECK,
  MODE_SETTINGS,
  MODE_WIFI_SCAN,
  MODE_KEYBOARD
};

// Runtime State
static ScreenMode screenMode     = MODE_STANDBY;
static ScreenMode settingsReturn = MODE_STANDBY;
static uint32_t   readyUntilMs   = 0;
static int        currentTab     = 0;
static int        currentVolume  = 55;
static bool       isMuted        = false;
static bool       isMicMuted     = false;
static int        pcCpu          = -1;
static int        pcRam          = -1;
static String     pcTimeStr      = "";
static bool       usbConnected   = false;
static bool       wifiServerOk   = false;
static int        wifiFailCount  = 0;
static uint32_t   lastUsbRxMs    = 0;
static uint32_t   lastWifiSyncMs = 0;
static uint32_t   lastUdpAskMs   = 0;
static uint32_t   lastStandbyAnimMs = 0;
static uint8_t    standbyDotStep = 0;
static uint32_t   layoutVersion  = 0;
static bool       fsReady        = false;

// Theme & Sleep Settings
static bool       themeLight     = false; // false=Dark, true=Light (TMEElab #F1F6FC)
static uint8_t    sleepMinutes   = 3;
static bool       sleepOff       = false;
static bool       isSleeping     = false;
static uint32_t   lastActivityMs = 0;
static uint32_t   standbyBoostUntilMs = 0;

// Wi-Fi Scanner & Touch Keyboard state
constexpr int MAX_SCAN_NETS = 16;
static String     scanSsids[MAX_SCAN_NETS];
static int32_t    scanRssis[MAX_SCAN_NETS];
static bool       scanOpen[MAX_SCAN_NETS];
static int        scanCount      = 0;
static int        scanPage       = 0;
static String     kbTargetSsid   = "";
static String     kbInput        = "";
static uint8_t    kbLayer        = 0; // 0=abc, 1=ABC, 2=123

// Toast & LED
static String     toastMsg       = "";
static uint32_t   toastUntilMs   = 0;
static uint32_t   ledOffAtMs     = 0;

// Streaming PNG upload state over Serial
static File       imgUploadFile;
static int        imgUploadTab   = -1;
static int        imgUploadIdx   = -1;

// Safety confirm & press feedback
static int        armedTab       = -1;
static int        armedBtn       = -1;
static uint32_t   armedUntilMs   = 0;
static int        pressedBtn     = -1;
static uint32_t   pressedUntilMs = 0;

// Slider drag & touch debounce
static bool       draggingSlider = false;
static uint32_t   lastVolSendMs  = 0;
static bool       volDirty       = false;
static bool       wasTouching    = false;
static uint32_t   lastTapMs      = 0;

// Saved Settings
static String     wifiSsid       = "";
static String     wifiPass       = "";
static String     pcHost         = "";
static uint16_t   pcPort         = 8765;
static uint8_t    dispRotation   = 1;
static bool       dispInvert     = false;
static bool       hasTouchCal    = false;
static uint16_t   touchCalData[8] = {0};

static String serialLine;

// ============================================================================
// Theme Palette Helpers (Dark / Light)
// ============================================================================
inline uint32_t thBg()       { return themeLight ? 0xF1F6FC : 0x0D131D; }
inline uint32_t thCard()     { return themeLight ? 0xFFFFFF : 0x131C2B; }
inline uint32_t thCardAlt()  { return themeLight ? 0xE2ECF7 : 0x172233; }
inline uint32_t thBorder()   { return themeLight ? 0xCBD5E1 : 0x263852; }
inline uint32_t thText()     { return themeLight ? 0x0F172A : 0xE6EEF8; }
inline uint32_t thMuted()    { return themeLight ? 0x475569 : 0x94A3B8; }
inline uint32_t thEmptyBg()  { return themeLight ? 0xE2E8F0 : 0x131B28; }
inline uint32_t thEmptyBd()  { return themeLight ? 0xCBD5E1 : 0x1F2C40; }
inline uint32_t thTrack()    { return themeLight ? 0xCBD5E1 : 0x1E293B; }
inline uint32_t thTrackFill(){ return themeLight ? 0x0EA5E9 : 0x38BDF8; }
inline uint32_t thKnob()     { return themeLight ? 0x0F172A : 0xFFFFFF; }
inline uint32_t thIconDim()  { return themeLight ? 0x94A3B8 : 0x475569; }
inline uint32_t thTabActBg() { return themeLight ? 0x0EA5E9 : 0xBDE2FF; }
inline uint32_t thTabActBd() { return themeLight ? 0x0284C7 : 0xFFFFFF; }
inline uint32_t thTabActTx() { return themeLight ? 0xFFFFFF : 0x0D131D; }
inline uint32_t thTabInBg()  { return themeLight ? 0xE2E8F0 : 0x1E2837; }
inline uint32_t thTabInBd()  { return themeLight ? 0xCBD5E1 : 0x2F3E54; }
inline uint32_t thTabInTx()  { return themeLight ? 0x334155 : 0xDCE6F2; }

// Forward declarations
void drawStandbyScreen();
void drawStandbyStatusArea();
void drawReadyBanner();
void drawFullDeckUI();
void drawHeader();
void drawGrid();
void drawTile(int idx, bool pressed);
void drawVolumeBar();
void drawTabs();
void drawSettingsScreen();
void drawWifiScanScreen();
void drawKeyboardScreen();
void drawKeyboardInputBox();
void startWifiScanUI();
void runTouchCalibration();
void showToast(const String& msg, uint32_t durationMs = 1600);
void sendHelloSerial();

// ============================================================================
// Helpers & RGB LED
// ============================================================================
bool isPcOnline() { return usbConnected || wifiServerOk; }

bool isInSettingsUi() {
  return screenMode == MODE_SETTINGS || screenMode == MODE_WIFI_SCAN || screenMode == MODE_KEYBOARD;
}

void setRgbLed(bool r, bool g, bool b, uint32_t durationMs = 0) {
  digitalWrite(LED_R_PIN, r ? LOW : HIGH);
  digitalWrite(LED_G_PIN, g ? LOW : HIGH);
  digitalWrite(LED_B_PIN, b ? LOW : HIGH);
  ledOffAtMs = durationMs > 0 ? (millis() + durationMs) : 0;
}

uint32_t brightenColor(uint32_t rgb, int delta) {
  int r = constrain(((rgb >> 16) & 0xFF) + delta, 0, 255);
  int g = constrain(((rgb >> 8)  & 0xFF) + delta, 0, 255);
  int b = constrain(( rgb        & 0xFF) + delta, 0, 255);
  return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

uint32_t blendColor(uint32_t c1, uint32_t c2, float t) {
  int r = (int)(((c1 >> 16) & 0xFF) * (1.0f - t) + ((c2 >> 16) & 0xFF) * t);
  int g = (int)(((c1 >> 8)  & 0xFF) * (1.0f - t) + ((c2 >> 8)  & 0xFF) * t);
  int b = (int)(( c1        & 0xFF) * (1.0f - t) + ( c2        & 0xFF) * t);
  return ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

uint32_t parseHexColor(const char* hex, uint32_t fallback) {
  if (!hex || !hex[0]) return fallback;
  if (hex[0] == '#') hex++;
  char* endp = nullptr;
  unsigned long val = strtoul(hex, &endp, 16);
  if (endp == hex) return fallback;
  return (uint32_t)(val & 0xFFFFFF);
}

String iconPath(int tab, int idx) {
  return "/ic_" + String(tab) + "_" + String(idx) + ".png";
}

int b64Val(char c) {
  if (c >= 'A' && c <= 'Z') return c - 'A';
  if (c >= 'a' && c <= 'z') return c - 'a' + 26;
  if (c >= '0' && c <= '9') return c - '0' + 52;
  if (c == '+') return 62;
  if (c == '/') return 63;
  return -1;
}

size_t decodeBase64(const char* in, uint8_t* out, size_t maxOut) {
  size_t len = 0;
  int val = 0, valb = -8;
  for (const char* p = in; *p; p++) {
    if (*p == '=') break;
    int d = b64Val(*p);
    if (d < 0) continue;
    val = (val << 6) + d;
    valb += 6;
    if (valb >= 0) {
      if (len < maxOut) out[len++] = (uint8_t)((val >> valb) & 0xFF);
      valb -= 8;
    }
  }
  return len;
}

// ============================================================================
// NVS & LittleFS Persistence
// ============================================================================
void loadSettings() {
  prefs.begin("tmedecker", true);
  wifiSsid      = prefs.getString("ssid", "");
  wifiPass      = prefs.getString("pass", "");
  pcHost        = prefs.getString("host", "");
  pcPort        = prefs.getUShort("port", 8765);
  dispRotation  = prefs.getUChar("rot", 1);
  dispInvert    = prefs.getBool("inv", false);
  hasTouchCal   = prefs.getBool("hasCal", false);
  layoutVersion = prefs.getULong("lver", 0);
  sleepMinutes  = prefs.getUChar("slpMin", 3);
  sleepOff      = prefs.getBool("slpOff", false);
  themeLight    = prefs.getBool("light", false);
  if (hasTouchCal) prefs.getBytes("cal", touchCalData, sizeof(touchCalData));
  prefs.end();
}

void saveWifiSettings() {
  prefs.begin("tmedecker", false);
  prefs.putString("ssid", wifiSsid);
  prefs.putString("pass", wifiPass);
  prefs.putString("host", pcHost);
  prefs.putUShort("port", pcPort);
  prefs.end();
}

void saveDisplaySettings() {
  prefs.begin("tmedecker", false);
  prefs.putUChar("rot", dispRotation);
  prefs.putBool("inv", dispInvert);
  prefs.putUChar("slpMin", sleepMinutes);
  prefs.putBool("slpOff", sleepOff);
  prefs.putBool("light", themeLight);
  prefs.end();
}

void saveTouchCal() {
  prefs.begin("tmedecker", false);
  prefs.putBool("hasCal", true);
  prefs.putBytes("cal", touchCalData, sizeof(touchCalData));
  prefs.end();
  hasTouchCal = true;
}

void saveLayoutToFS() {
  if (!fsReady) return;
  File f = LittleFS.open("/layout4.bin", "w");
  if (!f) return;
  uint32_t magic = 0x544D4534;
  f.write((uint8_t*)&magic, sizeof(magic));
  f.write((uint8_t*)&layoutVersion, sizeof(layoutVersion));
  f.write((uint8_t*)&tabCount, sizeof(tabCount));
  f.write((uint8_t*)tabNames, sizeof(tabNames));
  f.write((uint8_t*)buttons, sizeof(buttons));
  f.close();

  prefs.begin("tmedecker", false);
  prefs.putULong("lver", layoutVersion);
  prefs.end();
}

void loadLayoutFromFS() {
  if (!fsReady || !LittleFS.exists("/layout4.bin")) return;
  File f = LittleFS.open("/layout4.bin", "r");
  if (!f) return;
  uint32_t magic = 0, ver = 0;
  uint8_t tc = 3;
  if (f.read((uint8_t*)&magic, sizeof(magic)) == sizeof(magic) && magic == 0x544D4534) {
    if (f.read((uint8_t*)&ver, sizeof(ver)) == sizeof(ver) &&
        f.read((uint8_t*)&tc, sizeof(tc)) == sizeof(tc)) {
      char tmpNames[MAX_TABS][16];
      DeckButton tmpBtns[MAX_TABS][8];
      if (f.read((uint8_t*)tmpNames, sizeof(tmpNames)) == sizeof(tmpNames) &&
          f.read((uint8_t*)tmpBtns, sizeof(tmpBtns)) == sizeof(tmpBtns)) {
        tabCount = constrain(tc, 1, MAX_TABS);
        memcpy(tabNames, tmpNames, sizeof(tabNames));
        memcpy(buttons, tmpBtns, sizeof(buttons));
        layoutVersion = ver;
      }
    }
  }
  f.close();
}

// ============================================================================
// Wi-Fi & UDP Auto-Discovery
// ============================================================================
void connectWifiIfConfigured() {
  if (wifiSsid.length() == 0) {
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    udpStarted = false;
    return;
  }
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(wifiSsid.c_str(), wifiPass.c_str());
}

void pollUdpDiscovery() {
  if (WiFi.status() != WL_CONNECTED) {
    udpStarted = false;
    return;
  }
  if (!udpStarted) udpStarted = udp.begin(UDP_DISCOVERY_PORT);
  if (!udpStarted) return;

  int pktSize = udp.parsePacket();
  if (pktSize > 0) {
    char buf[96];
    int n = udp.read(buf, sizeof(buf) - 1);
    if (n > 0) {
      buf[n] = '\0';
      String msg(buf);
      msg.trim();
      if (msg.startsWith("TMEELAB_HERE|") || msg.startsWith("TMEELAB_PC|")) {
        int bar = msg.indexOf('|');
        uint16_t p = (bar > 0) ? (uint16_t)msg.substring(bar + 1).toInt() : 8765;
        if (p == 0) p = 8765;
        String newHost = udp.remoteIP().toString();
        if (newHost.length() > 0 && (newHost != pcHost || p != pcPort)) {
          pcHost = newHost;
          pcPort = p;
          saveWifiSettings();
          wifiFailCount = 0;
          if (screenMode == MODE_STANDBY) drawStandbyStatusArea();
        }
        lastWifiSyncMs = 0;
      }
    }
  }

  if (!usbConnected && !wifiServerOk && (millis() - lastUdpAskMs > 2500)) {
    lastUdpAskMs = millis();
    IPAddress bcast(255, 255, 255, 255);
    udp.beginPacket(bcast, UDP_DISCOVERY_PORT);
    udp.print("TMEELAB_DISCOVER");
    udp.endPacket();
  }
}

// ============================================================================
// Screen Mode Transitions
// ============================================================================
void wakeDisplay() {
  lastActivityMs = millis();
  if (isSleeping) {
    isSleeping = false;
    lcd.setBrightness(230);
  }
}

void enterReadyBanner() {
  isSleeping = false;
  lastActivityMs = millis();
  lcd.setBrightness(230);
  screenMode = MODE_READY_BANNER;
  readyUntilMs = millis() + 1350;
  setRgbLed(false, true, false, 500);
  drawReadyBanner();
}

void enterStandbyMode() {
  if (screenMode == MODE_STANDBY) return;
  screenMode = MODE_STANDBY;
  isSleeping = false;
  toastMsg = "";
  armedTab = -1; armedBtn = -1; pressedBtn = -1;
  lcd.setBrightness(95);
  drawStandbyScreen();
}

void openDeckSettings() {
  wakeDisplay();
  settingsReturn = isPcOnline() ? MODE_DECK : MODE_STANDBY;
  screenMode = MODE_SETTINGS;
  lcd.setBrightness(230);
  drawSettingsScreen();
}

void closeDeckSettings() {
  if (isPcOnline()) {
    screenMode = MODE_DECK;
    lcd.setBrightness(230);
    lastActivityMs = millis();
    drawFullDeckUI();
  } else {
    screenMode = MODE_STANDBY;
    lcd.setBrightness(95);
    drawStandbyScreen();
  }
}

void checkConnectionTransition() {
  if (isInSettingsUi()) return; // Don't kick user out of Settings / Keyboard!
  bool online = isPcOnline();
  if (online && screenMode == MODE_STANDBY) {
    enterReadyBanner();
  } else if (!online && screenMode != MODE_STANDBY) {
    enterStandbyMode();
  }
}

// ============================================================================
// UI Drawing: Standby & Ready Banner (TMEElab Branding, Light & Dark)
// ============================================================================
void drawBrandGradientBar(int y, int h) {
  for (int x = 0; x < SCREEN_W; x += 2) {
    float t = (float)x / (float)SCREEN_W;
    lcd.fillRect(x, y, 2, h, blendColor(COL_SKY_DEEP, COL_PINK, t));
  }
}

void drawStandbyStatusArea() {
  if (screenMode != MODE_STANDBY) return;
  uint32_t bg = thBg(), card = thCard(), bd = thBorder();
  lcd.startWrite();

  // Animated status pill on right
  lcd.fillRoundRect(118, 118, 184, 34, 9, card);
  lcd.drawRoundRect(118, 118, 184, 34, 9, bd);

  for (int i = 0; i < 3; i++) {
    uint32_t dc = (i == (standbyDotStep % 3)) ? COL_SKY_DEEP : ((i == ((standbyDotStep + 1) % 3)) ? COL_PINK : bd);
    lcd.fillCircle(132 + i * 9, 135, 3, dc);
  }

  lcd.loadFont(font_vn_12);
  lcd.setTextDatum(middle_left);
  lcd.setTextColor(thText(), card);
  const char* stText = (WiFi.status() == WL_CONNECTED) ? "Đang tìm PC qua Wi-Fi..." : "Đang chờ kết nối PC...";
  lcd.drawString(stText, 160, 135);

  // Bottom bar
  lcd.fillRect(0, 198, SCREEN_W, 42, bg);
  lcd.drawFastHLine(14, 198, SCREEN_W - 28, bd);

  uint32_t pillBg = thCardAlt();
  lcd.fillRoundRect(14, 208, 108, 22, 6, pillBg);
  drawUsbIcon(lcd, 27, 219, thIconDim());
  lcd.setTextColor(thMuted(), pillBg);
  lcd.drawString("USB: Chờ PC", 40, 219);

  lcd.fillRoundRect(128, 208, 178, 22, 6, pillBg);
  bool wOn = (WiFi.status() == WL_CONNECTED);
  drawWifiIcon(lcd, 141, 219, wOn ? COL_SKY_DEEP : thIconDim());
  lcd.setTextColor(wOn ? (themeLight ? 0x0369A1 : 0x7DD3FC) : thMuted(), pillBg);
  String wLabel = wOn ? ("Wi-Fi: " + WiFi.localIP().toString()) : (wifiSsid.length() > 0 ? "Wi-Fi: Đang kết nối..." : "Chạm Cài đặt để vào Wi-Fi");
  lcd.drawString(wLabel, 154, 219);

  lcd.endWrite();
}

void drawStandbyScreen() {
  uint32_t bg = thBg();
  lcd.startWrite();
  lcd.fillScreen(bg);
  drawBrandGradientBar(0, 3);

  // Top-left: clean "TMEElab" (no .com!)
  lcd.loadFont(font_vn_14);
  lcd.setTextDatum(middle_left);
  lcd.setTextColor(thText(), bg);
  lcd.drawString("TMEElab", 12, 20);
  int tw0 = lcd.textWidth("TMEElab");
  lcd.fillCircle(12 + tw0 + 4, 23, 2, COL_PINK);

  // Top-right: tappable "Cài đặt" button
  uint32_t setBg = thCardAlt();
  lcd.fillRoundRect(232, 9, 76, 22, 7, setBg);
  lcd.drawRoundRect(232, 9, 76, 22, 7, thBorder());
  lcd.loadFont(font_vn_12);
  lcd.setTextDatum(middle_center);
  lcd.setTextColor(thText(), setBg);
  lcd.drawString("Cài đặt", 270, 20);

  // Mascot Avatar card on left (x=20, y=58, 84x84)
  lcd.fillRoundRect(17, 55, 90, 90, 17, 0x0D131D);
  lcd.drawJpg(TMEELAB_LOGO_JPG, TMEELAB_LOGO_LEN, 20, 58);
  lcd.drawRoundRect(17, 55, 90, 90, 17, COL_SKY_DEEP);
  lcd.drawRoundRect(18, 56, 88, 88, 16, COL_PINK);

  // Brand title on right
  lcd.loadFont(font_vn_20);
  lcd.setTextDatum(middle_left);
  lcd.setTextColor(thText(), bg);
  lcd.drawString("TMEElab", 118, 72);
  int tw = lcd.textWidth("TMEElab");
  lcd.fillCircle(118 + tw + 5, 78, 3, COL_PINK);

  lcd.loadFont(font_vn_12);
  lcd.setTextColor(themeLight ? 0x0284C7 : 0x7DD3FC, bg);
  lcd.drawString("Think · Make · Express", 118, 97);

  lcd.endWrite();
  drawStandbyStatusArea();
}

void drawReadyBanner() {
  uint32_t bg = thBg(), card = thCard();
  lcd.startWrite();
  lcd.fillScreen(bg);
  drawBrandGradientBar(0, 4);

  lcd.fillRoundRect(22, 34, 276, 172, 16, card);
  lcd.drawRoundRect(22, 34, 276, 172, 16, COL_GREEN);
  lcd.drawRoundRect(23, 35, 274, 170, 15, COL_GREEN);

  uint32_t chkBg = themeLight ? 0xDCFCE7 : 0x14532D;
  uint32_t chkCol = themeLight ? 0x16A34A : COL_GREEN_BRT;
  lcd.fillCircle(SCREEN_W / 2, 78, 22, chkBg);
  lcd.drawCircle(SCREEN_W / 2, 78, 22, chkCol);
  lcd.drawWideLine(SCREEN_W / 2 - 9, 78, SCREEN_W / 2 - 2, 85, 3, chkCol);
  lcd.drawWideLine(SCREEN_W / 2 - 2, 85, SCREEN_W / 2 + 10, 70, 3, chkCol);

  lcd.loadFont(font_vn_20);
  lcd.setTextDatum(middle_center);
  lcd.setTextColor(chkCol, card);
  lcd.drawString("PC ĐÃ SẴN SÀNG!", SCREEN_W / 2, 126);

  lcd.loadFont(font_vn_12);
  lcd.setTextColor(thText(), card);
  String via = usbConnected ? "Đã kết nối qua USB • Có thể thao tác ngay" : ("Wi-Fi (" + pcHost + ") • Sẵn sàng!");
  lcd.drawString(via, SCREEN_W / 2, 156);

  lcd.setTextColor(COL_PINK, card);
  lcd.drawString("TMEElab Deck", SCREEN_W / 2, 180);

  lcd.endWrite();
}

// ============================================================================
// UI Drawing: On-Device "Cài đặt Deck" (Settings + Wi-Fi Scan + Keyboard)
// ============================================================================
void drawSettingsScreen() {
  uint32_t bg = thBg(), card = thCard(), bd = thBorder(), txt = thText(), mut = thMuted();
  lcd.startWrite();
  lcd.fillScreen(bg);
  drawBrandGradientBar(0, 3);

  // Header
  lcd.loadFont(font_vn_14);
  lcd.setTextDatum(middle_left);
  lcd.setTextColor(txt, bg);
  lcd.drawString("Cài đặt Deck", 12, 19);

  // Back button
  uint32_t backBg = thCardAlt();
  lcd.fillRoundRect(232, 8, 76, 23, 7, backBg);
  lcd.drawRoundRect(232, 8, 76, 23, 7, bd);
  lcd.loadFont(font_vn_12);
  lcd.setTextDatum(middle_center);
  lcd.setTextColor(txt, backBg);
  lcd.drawString("← Quay lại", 270, 19);

  // Row 1 (y=40, h=42): Wi-Fi setup
  lcd.fillRoundRect(12, 40, 296, 42, 10, card);
  lcd.drawRoundRect(12, 40, 296, 42, 10, COL_SKY_DEEP);
  drawWifiIcon(lcd, 30, 61, (WiFi.status() == WL_CONNECTED) ? COL_SKY_DEEP : mut);
  lcd.loadFont(font_vn_14);
  lcd.setTextDatum(middle_left);
  lcd.setTextColor(txt, card);
  lcd.drawString("Kết nối Wi-Fi (2.4GHz)", 46, 53);
  lcd.loadFont(font_vn_12);
  lcd.setTextColor(mut, card);
  String wSub = (WiFi.status() == WL_CONNECTED)
    ? (wifiSsid + " • " + WiFi.localIP().toString())
    : (wifiSsid.length() > 0 ? (wifiSsid + " (chưa kết nối)") : "Chạm để quét & nhập mật khẩu");
  lcd.drawString(wSub, 46, 71);
  lcd.setTextDatum(middle_right);
  lcd.setTextColor(COL_SKY_DEEP, card);
  lcd.drawString("Chọn ›", 298, 61);

  // Row 2 (y=90, h=42): Light / Dark Theme toggle
  lcd.fillRoundRect(12, 90, 296, 42, 10, card);
  lcd.drawRoundRect(12, 90, 296, 42, 10, bd);
  lcd.loadFont(font_vn_14);
  lcd.setTextDatum(middle_left);
  lcd.setTextColor(txt, card);
  lcd.drawString("Giao diện Sáng / Tối", 24, 103);
  lcd.loadFont(font_vn_12);
  lcd.setTextColor(mut, card);
  lcd.drawString(themeLight ? "Đang dùng: Chế độ Sáng (TMEElab)" : "Đang dùng: Chế độ Tối", 24, 121);

  uint32_t pillC = themeLight ? COL_SKY_DEEP : 0x334155;
  lcd.fillRoundRect(236, 99, 62, 24, 12, pillC);
  lcd.setTextDatum(middle_center);
  lcd.setTextColor(0xFFFFFF, pillC);
  lcd.drawString(themeLight ? "Sáng" : "Tối", 267, 111);

  // Row 3 (y=140, h=40): Two side-by-side buttons: Xoay 180° | Đảo màu
  lcd.fillRoundRect(12, 140, 144, 40, 10, card);
  lcd.drawRoundRect(12, 140, 144, 40, 10, bd);
  lcd.loadFont(font_vn_12);
  lcd.setTextDatum(middle_center);
  lcd.setTextColor(txt, card);
  lcd.drawString("Xoay màn hình 180°", 84, 160);

  lcd.fillRoundRect(164, 140, 144, 40, 10, card);
  lcd.drawRoundRect(164, 140, 144, 40, 10, bd);
  lcd.drawString(dispInvert ? "Đảo màu: Bật" : "Đảo màu: Tắt", 236, 160);

  // Row 4 (y=188, h=40): Hiệu chỉnh cảm ứng | Chế độ ngủ
  lcd.fillRoundRect(12, 188, 144, 40, 10, card);
  lcd.drawRoundRect(12, 188, 144, 40, 10, bd);
  lcd.setTextColor(txt, card);
  lcd.drawString("Hiệu chỉnh cảm ứng", 84, 208);

  lcd.fillRoundRect(164, 188, 144, 40, 10, card);
  lcd.drawRoundRect(164, 188, 144, 40, 10, bd);
  String slpLbl = (sleepMinutes == 0) ? "Tự ngủ: Tắt" : ("Tự ngủ: " + String(sleepMinutes) + " phút");
  lcd.drawString(slpLbl, 236, 208);

  lcd.endWrite();
}

void startWifiScanUI() {
  screenMode = MODE_WIFI_SCAN;
  uint32_t bg = thBg(), txt = thText();
  lcd.fillScreen(bg);
  drawBrandGradientBar(0, 3);
  lcd.loadFont(font_vn_14);
  lcd.setTextDatum(middle_center);
  lcd.setTextColor(txt, bg);
  lcd.drawString("Đang quét Wi-Fi 2.4GHz...", SCREEN_W / 2, SCREEN_H / 2 - 8);
  lcd.loadFont(font_vn_12);
  lcd.setTextColor(thMuted(), bg);
  lcd.drawString("Vui lòng đợi vài giây", SCREEN_W / 2, SCREEN_H / 2 + 14);

  WiFi.mode(WIFI_STA);
  int n = WiFi.scanNetworks(false, false);
  scanCount = 0;
  for (int i = 0; i < n && scanCount < MAX_SCAN_NETS; i++) {
    String s = WiFi.SSID(i);
    if (s.length() == 0) continue;
    // Deduplicate same SSID keeping strongest RSSI
    bool dup = false;
    for (int j = 0; j < scanCount; j++) {
      if (scanSsids[j] == s) {
        if (WiFi.RSSI(i) > scanRssis[j]) scanRssis[j] = WiFi.RSSI(i);
        dup = true;
        break;
      }
    }
    if (!dup) {
      scanSsids[scanCount] = s;
      scanRssis[scanCount] = WiFi.RSSI(i);
      scanOpen[scanCount]  = (WiFi.encryptionType(i) == WIFI_AUTH_OPEN);
      scanCount++;
    }
  }
  WiFi.scanDelete();
  scanPage = 0;
  drawWifiScanScreen();
}

void drawWifiScanScreen() {
  uint32_t bg = thBg(), card = thCard(), bd = thBorder(), txt = thText(), mut = thMuted();
  lcd.startWrite();
  lcd.fillScreen(bg);
  drawBrandGradientBar(0, 3);

  lcd.loadFont(font_vn_14);
  lcd.setTextDatum(middle_left);
  lcd.setTextColor(txt, bg);
  lcd.drawString("Chọn Wi-Fi 2.4GHz", 12, 19);

  // Buttons top-right: Quét lại | Quay lại
  uint32_t btnBg = thCardAlt();
  lcd.fillRoundRect(162, 8, 66, 22, 6, btnBg);
  lcd.drawRoundRect(162, 8, 66, 22, 6, bd);
  lcd.loadFont(font_vn_12);
  lcd.setTextDatum(middle_center);
  lcd.setTextColor(txt, btnBg);
  lcd.drawString("Quét lại", 195, 19);

  lcd.fillRoundRect(234, 8, 74, 22, 6, btnBg);
  lcd.drawRoundRect(234, 8, 74, 22, 6, bd);
  lcd.drawString("← Cài đặt", 271, 19);

  // List 4 networks per page (y=38..198, each h=36, gap=4)
  int startIdx = scanPage * 4;
  if (scanCount == 0) {
    lcd.setTextDatum(middle_center);
    lcd.setTextColor(mut, bg);
    lcd.drawString("Không tìm thấy mạng Wi-Fi nào!", SCREEN_W / 2, 115);
  } else {
    for (int row = 0; row < 4; row++) {
      int idx = startIdx + row;
      if (idx >= scanCount) break;
      int y = 38 + row * 40;
      bool isCur = (scanSsids[idx] == wifiSsid && WiFi.status() == WL_CONNECTED);
      lcd.fillRoundRect(12, y, 296, 35, 8, card);
      lcd.drawRoundRect(12, y, 296, 35, 8, isCur ? COL_GREEN : bd);

      lcd.loadFont(font_vn_12);
      lcd.setTextDatum(middle_left);
      lcd.setTextColor(txt, card);
      String name = scanSsids[idx];
      if (name.length() > 24) name = name.substring(0, 23) + "...";
      lcd.drawString(name, 22, y + 18);

      // RSSI & Lock badge
      lcd.setTextDatum(middle_right);
      lcd.setTextColor(isCur ? COL_GREEN : mut, card);
      String info = isCur ? "Đang nối" : (String(scanRssis[idx]) + "dBm" + (scanOpen[idx] ? "" : " *"));
      lcd.drawString(info, 298, y + 18);
    }
  }

  // Bottom pagination
  int totalPages = max(1, (scanCount + 3) / 4);
  lcd.fillRoundRect(12, 204, 88, 26, 7, btnBg);
  lcd.drawRoundRect(12, 204, 88, 26, 7, bd);
  lcd.setTextDatum(middle_center);
  lcd.setTextColor(scanPage > 0 ? txt : mut, btnBg);
  lcd.drawString("◀ Trang trước", 56, 217);

  lcd.setTextColor(mut, bg);
  lcd.drawString(String(scanPage + 1) + " / " + String(totalPages), 160, 217);

  lcd.fillRoundRect(220, 204, 88, 26, 7, btnBg);
  lcd.drawRoundRect(220, 204, 88, 26, 7, bd);
  lcd.setTextColor((scanPage + 1 < totalPages) ? txt : mut, btnBg);
  lcd.drawString("Trang sau ▶", 264, 217);

  lcd.endWrite();
}

// Keyboard layouts (3 layers: 0=lower, 1=upper, 2=numbers & symbols)
static const char* KB_ROWS[3][3] = {
  { "qwertyuiop", "asdfghjkl",  "zxcvbnm" },
  { "QWERTYUIOP", "ASDFGHJKL",  "ZXCVBNM" },
  { "1234567890", "!@#$%&*-_.", ",/:;?+=" }
};

void drawKeyboardInputBox() {
  uint32_t card = thCard(), txt = thText();
  lcd.startWrite();
  lcd.fillRoundRect(10, 32, 300, 30, 8, card);
  lcd.drawRoundRect(10, 32, 300, 30, 8, COL_SKY_DEEP);

  lcd.loadFont(font_vn_14);
  lcd.setTextDatum(middle_left);
  lcd.setTextColor(txt, card);
  String shown = kbInput;
  if (shown.length() > 24) shown = "..." + shown.substring(shown.length() - 21);
  lcd.drawString(shown + "_", 18, 47);
  lcd.endWrite();
}

void drawKeyboardScreen() {
  uint32_t bg = thBg(), keyBg = thCardAlt(), bd = thBorder(), txt = thText();
  lcd.startWrite();
  lcd.fillScreen(bg);
  drawBrandGradientBar(0, 3);

  // Top bar: SSID + Cancel
  lcd.loadFont(font_vn_12);
  lcd.setTextDatum(middle_left);
  lcd.setTextColor(txt, bg);
  String hdr = "Mật khẩu: " + kbTargetSsid;
  if (hdr.length() > 28) hdr = hdr.substring(0, 27) + "...";
  lcd.drawString(hdr, 10, 16);

  lcd.fillRoundRect(256, 6, 54, 21, 6, keyBg);
  lcd.drawRoundRect(256, 6, 54, 21, 6, bd);
  lcd.setTextDatum(middle_center);
  lcd.setTextColor(txt, keyBg);
  lcd.drawString("Hủy", 283, 16);

  lcd.endWrite();
  drawKeyboardInputBox();

  lcd.startWrite();
  lcd.loadFont(font_vn_14);
  lcd.setTextDatum(middle_center);

  // Row 0: 10 keys (y=68, h=38)
  const char* r0 = KB_ROWS[kbLayer][0];
  int len0 = strlen(r0);
  for (int i = 0; i < len0; i++) {
    int x = 4 + i * 31 + 2;
    lcd.fillRoundRect(x, 68, 29, 38, 6, keyBg);
    lcd.drawRoundRect(x, 68, 29, 38, 6, bd);
    lcd.setTextColor(txt, keyBg);
    char s[2] = { r0[i], 0 };
    lcd.drawString(s, x + 14, 87);
  }

  // Row 1: 9 or 10 keys (y=110, h=38)
  const char* r1 = KB_ROWS[kbLayer][1];
  int len1 = strlen(r1);
  int step1 = (len1 == 10) ? 31 : 34;
  int kw1 = (len1 == 10) ? 29 : 32;
  int x0_1 = (SCREEN_W - (len1 * step1 - 2)) / 2;
  for (int i = 0; i < len1; i++) {
    int x = x0_1 + i * step1;
    lcd.fillRoundRect(x, 110, kw1, 38, 6, keyBg);
    lcd.drawRoundRect(x, 110, kw1, 38, 6, bd);
    lcd.setTextColor(txt, keyBg);
    char s[2] = { r1[i], 0 };
    lcd.drawString(s, x + kw1 / 2, 129);
  }

  // Row 2 (y=152, h=38): [Shift] + 7 keys + [Backspace]
  uint32_t shBg = (kbLayer == 1) ? COL_SKY_DEEP : keyBg;
  lcd.fillRoundRect(6, 152, 42, 38, 6, shBg);
  lcd.drawRoundRect(6, 152, 42, 38, 6, bd);
  lcd.loadFont(font_vn_12);
  lcd.setTextColor((kbLayer == 1) ? 0xFFFFFF : txt, shBg);
  lcd.drawString(kbLayer == 2 ? "abc" : "HOA", 27, 171);

  const char* r2 = KB_ROWS[kbLayer][2];
  int len2 = strlen(r2);
  lcd.loadFont(font_vn_14);
  for (int i = 0; i < len2; i++) {
    int x = 52 + i * 31;
    lcd.fillRoundRect(x, 152, 29, 38, 6, keyBg);
    lcd.drawRoundRect(x, 152, 29, 38, 6, bd);
    lcd.setTextColor(txt, keyBg);
    char s[2] = { r2[i], 0 };
    lcd.drawString(s, x + 14, 171);
  }

  lcd.fillRoundRect(272, 152, 42, 38, 6, 0x7F1D1D);
  lcd.drawRoundRect(272, 152, 42, 38, 6, 0xDC2626);
  lcd.loadFont(font_vn_12);
  lcd.setTextColor(0xFFFFFF, 0x7F1D1D);
  lcd.drawString("Xóa", 293, 171);

  // Row 3 (y=194, h=38): [123/ABC] | [Space] | [Kết nối]
  lcd.fillRoundRect(6, 194, 68, 38, 6, keyBg);
  lcd.drawRoundRect(6, 194, 68, 38, 6, bd);
  lcd.setTextColor(txt, keyBg);
  lcd.drawString(kbLayer == 2 ? "ABC" : "123#@", 40, 213);

  lcd.fillRoundRect(78, 194, 134, 38, 6, keyBg);
  lcd.drawRoundRect(78, 194, 134, 38, 6, bd);
  lcd.drawString("Cách (Space)", 145, 213);

  lcd.fillRoundRect(216, 194, 98, 38, 6, 0x16A34A);
  lcd.drawRoundRect(216, 194, 98, 38, 6, COL_GREEN_BRT);
  lcd.setTextColor(0xFFFFFF, 0x16A34A);
  lcd.drawString("Kết nối ✓", 265, 213);

  lcd.endWrite();
}

void connectWithEnteredWifi(const String& ssid, const String& pass) {
  wifiSsid = ssid;
  wifiPass = pass;
  saveWifiSettings();

  uint32_t bg = thBg();
  lcd.fillScreen(bg);
  drawBrandGradientBar(0, 3);
  lcd.loadFont(font_vn_14);
  lcd.setTextDatum(middle_center);
  lcd.setTextColor(thText(), bg);
  lcd.drawString("Đang kết nối Wi-Fi...", SCREEN_W / 2, 95);
  lcd.loadFont(font_vn_12);
  lcd.setTextColor(COL_SKY_DEEP, bg);
  lcd.drawString(wifiSsid, SCREEN_W / 2, 122);

  connectWifiIfConfigured();
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 9000) {
    delay(250);
  }

  lcd.fillScreen(bg);
  drawBrandGradientBar(0, 3);
  lcd.loadFont(font_vn_14);
  lcd.setTextDatum(middle_center);
  if (WiFi.status() == WL_CONNECTED) {
    setRgbLed(false, true, false, 400);
    lcd.setTextColor(COL_GREEN, bg);
    lcd.drawString("Đã kết nối Wi-Fi!", SCREEN_W / 2, 96);
    lcd.loadFont(font_vn_12);
    lcd.setTextColor(thText(), bg);
    lcd.drawString("IP: " + WiFi.localIP().toString(), SCREEN_W / 2, 124);
    lcd.setTextColor(thMuted(), bg);
    lcd.drawString("Đang tự tìm máy tính qua mạng LAN...", SCREEN_W / 2, 148);
    if (usbConnected) sendHelloSerial();
  } else {
    setRgbLed(true, false, false, 400);
    lcd.setTextColor(0xEF4444, bg);
    lcd.drawString("Không kết nối được Wi-Fi!", SCREEN_W / 2, 96);
    lcd.loadFont(font_vn_12);
    lcd.setTextColor(thMuted(), bg);
    lcd.drawString("Kiểm tra lại mật khẩu hoặc sóng 2.4GHz", SCREEN_W / 2, 126);
  }
  delay(1400);
  screenMode = MODE_SETTINGS;
  drawSettingsScreen();
}

// ============================================================================
// UI Drawing: Active Deck (supports Dark & Light Theme)
// ============================================================================
void showToast(const String& msg, uint32_t durationMs) {
  toastMsg = msg;
  toastUntilMs = millis() + durationMs;
  if (screenMode == MODE_DECK) drawHeader();
}

void drawHeader() {
  if (screenMode != MODE_DECK) return;
  uint32_t bg = thBg();
  lcd.startWrite();
  lcd.fillRect(0, 0, SCREEN_W, 24, bg);

  // Left (tappable -> Cài đặt Deck): "TMEElab."
  lcd.loadFont(font_vn_14);
  lcd.setTextDatum(middle_left);
  lcd.setTextColor(themeLight ? 0x0F172A : 0xE0F2FE, bg);
  lcd.drawString("TMEElab", 8, 12);
  int bw = lcd.textWidth("TMEElab");
  lcd.fillCircle(8 + bw + 3, 15, 2, COL_PINK);

  // Center: Action Toast OR Live PC Clock + CPU/RAM
  lcd.loadFont(font_vn_12);
  lcd.setTextDatum(middle_center);
  if (toastMsg.length() > 0 && millis() < toastUntilMs) {
    uint32_t tBg = themeLight ? 0xDCFCE7 : 0x0F2E22;
    uint32_t tTx = themeLight ? 0x15803D : 0x86EFAC;
    lcd.fillRoundRect(82, 3, 186, 18, 6, tBg);
    lcd.drawRoundRect(82, 3, 186, 18, 6, COL_GREEN);
    lcd.setTextColor(tTx, tBg);
    lcd.drawString(toastMsg, 175, 12);
  } else {
    String info = "";
    if (pcTimeStr.length() > 0) info += pcTimeStr;
    if (pcCpu >= 0 && pcRam >= 0) {
      if (info.length() > 0) info += "  ";
      info += "C:" + String(pcCpu) + "% R:" + String(pcRam) + "%";
    }
    if (info.length() == 0) info = String(tabNames[currentTab]);
    lcd.setTextColor(thMuted(), bg);
    lcd.drawString(info, 176, 12);
  }

  // Right: USB + Wi-Fi icons
  uint32_t usbCol = usbConnected ? (themeLight ? 0x16A34A : COL_GREEN_BRT) : thIconDim();
  uint32_t wifiCol = thIconDim();
  if (WiFi.status() == WL_CONNECTED) wifiCol = wifiServerOk ? COL_SKY_DEEP : 0xF59E0B;
  drawUsbIcon(lcd, 282, 12, usbCol);
  drawWifiIcon(lcd, 304, 12, wifiCol);
  lcd.endWrite();
}

void getTileRect(int idx, int& x, int& y) {
  int col = idx % 4;
  int row = idx / 4;
  x = GRID_X0 + col * (TILE_W + TILE_GAP);
  y = GRID_Y0 + row * (TILE_H + TILE_GAP);
}

bool drawCustomPng(int tab, int idx, int x, int y) {
  if (!fsReady) return false;
  String p = iconPath(tab, idx);
  if (!LittleFS.exists(p)) return false;
  File f = LittleFS.open(p, "r");
  if (!f) return false;
  size_t sz = f.size();
  if (sz < 24 || sz > 8192) { f.close(); return false; }
  uint8_t* buf = (uint8_t*)malloc(sz);
  if (!buf) { f.close(); return false; }
  size_t rd = f.read(buf, sz);
  f.close();
  bool ok = false;
  if (rd == sz) ok = lcd.drawPng(buf, sz, x, y);
  free(buf);
  return ok;
}

bool isButtonToggleActive(const DeckButton& btn) {
  if (btn.toggleKind == 1) return isMuted;
  if (btn.toggleKind == 2) return isMicMuted;
  return false;
}

void drawTile(int idx, bool pressed) {
  if (screenMode != MODE_DECK || idx < 0 || idx >= 8) return;
  const DeckButton& btn = buttons[currentTab][idx];
  int x, y;
  getTileRect(idx, x, y);

  if (!btn.enabled) {
    lcd.startWrite();
    lcd.fillRoundRect(x, y, TILE_W, TILE_H, TILE_R, thEmptyBg());
    lcd.drawRoundRect(x, y, TILE_W, TILE_H, TILE_R, thEmptyBd());
    lcd.endWrite();
    return;
  }

  bool isArmed = (armedTab == currentTab && armedBtn == idx && millis() < armedUntilMs);
  bool toggleActive = isButtonToggleActive(btn);

  uint32_t bg = btn.color;
  if (toggleActive) bg = COL_TOGGLE_ON;
  if (isArmed) bg = 0xDC2626;
  if (pressed && !btn.hasImg) bg = brightenColor(bg, 35);

  lcd.startWrite();
  lcd.fillRoundRect(x, y, TILE_W, TILE_H, TILE_R, bg);

  bool drewImg = false;
  if (btn.hasImg && !isArmed && !toggleActive) {
    drewImg = drawCustomPng(currentTab, idx, x + (TILE_W - 32) / 2, y + 9);
  }
  if (!drewImg) {
    drawDeckIcon(lcd, (IconId)(btn.icon % 24), x + TILE_W / 2, y + 25, 0xFFFFFF);
  }

  if (pressed || isArmed) {
    uint32_t hiCol = themeLight ? 0x0F172A : 0xFFFFFF;
    lcd.drawRoundRect(x, y, TILE_W, TILE_H, TILE_R, hiCol);
    lcd.drawRoundRect(x + 1, y + 1, TILE_W - 2, TILE_H - 2, TILE_R - 1, hiCol);
  } else if (toggleActive) {
    lcd.drawRoundRect(x, y, TILE_W, TILE_H, TILE_R, 0xFCA5A5);
    lcd.fillCircle(x + TILE_W - 8, y + 8, 3, 0xFCA5A5);
  }

  lcd.loadFont(font_vn_12);
  lcd.setTextDatum(middle_center);
  lcd.setTextColor(0xFFFFFF, bg);
  const char* txt = isArmed ? "Bấm lại!" : btn.label;
  lcd.drawString(txt, x + TILE_W / 2, y + 54);
  lcd.endWrite();
}

void drawGrid() {
  if (screenMode != MODE_DECK) return;
  lcd.startWrite();
  lcd.fillRect(0, GRID_Y0 - 1, SCREEN_W, TILE_H * 2 + TILE_GAP + 4, thBg());
  lcd.endWrite();
  for (int i = 0; i < 8; i++) drawTile(i, false);
}

void drawVolumeBar() {
  if (screenMode != MODE_DECK) return;
  uint32_t bg = thBg();
  lcd.startWrite();
  lcd.fillRect(0, SLIDER_Y, SCREEN_W, SLIDER_H, bg);

  drawSpeakerSmall(lcd, 16, SLIDER_CY, isMuted, isMuted ? 0xEF4444 : thMuted());

  int trackW = SLIDER_X2 - SLIDER_X1;
  lcd.fillRoundRect(SLIDER_X1, SLIDER_CY - 4, trackW, 8, 4, thTrack());

  int vol = constrain(currentVolume, 0, 100);
  int fillW = (trackW * vol) / 100;
  if (fillW > 4) {
    uint32_t fillCol = isMuted ? 0x64748B : thTrackFill();
    lcd.fillRoundRect(SLIDER_X1, SLIDER_CY - 4, fillW, 8, 4, fillCol);
  }

  int knobX = constrain(SLIDER_X1 + fillW, SLIDER_X1 + 6, SLIDER_X2 - 6);
  lcd.fillCircle(knobX, SLIDER_CY, 7, thKnob());
  if (themeLight) lcd.drawCircle(knobX, SLIDER_CY, 7, 0xFFFFFF);

  char buf[8];
  snprintf(buf, sizeof(buf), "%d%%", vol);
  lcd.loadFont(font_vn_12);
  lcd.setTextDatum(middle_right);
  lcd.setTextColor(isMuted ? thMuted() : thText(), bg);
  lcd.drawString(buf, SCREEN_W - 7, SLIDER_CY);
  lcd.endWrite();
}

void getTabLayout(int& tabW, int& gap, int& x0) {
  int n = constrain((int)tabCount, 1, MAX_TABS);
  gap = (n >= 4) ? 6 : 10;
  tabW = (n >= 4) ? 72 : 78;
  int totalW = n * tabW + (n - 1) * gap;
  x0 = (SCREEN_W - totalW) / 2;
}

void drawTabs() {
  if (screenMode != MODE_DECK) return;
  lcd.startWrite();
  lcd.fillRect(0, TAB_Y - 2, SCREEN_W, TAB_H + 6, thBg());

  lcd.loadFont(font_vn_12);
  lcd.setTextDatum(middle_center);

  int tabW, gap, x0;
  getTabLayout(tabW, gap, x0);
  int n = constrain((int)tabCount, 1, MAX_TABS);

  for (int i = 0; i < n; i++) {
    int x = x0 + i * (tabW + gap);
    bool active = (i == currentTab);
    if (active) {
      lcd.fillRoundRect(x, TAB_Y, tabW, TAB_H, 7, thTabActBg());
      lcd.drawRoundRect(x, TAB_Y, tabW, TAB_H, 7, thTabActBd());
      lcd.setTextColor(thTabActTx(), thTabActBg());
    } else {
      lcd.fillRoundRect(x, TAB_Y, tabW, TAB_H, 7, thTabInBg());
      lcd.drawRoundRect(x, TAB_Y, tabW, TAB_H, 7, thTabInBd());
      lcd.setTextColor(thTabInTx(), thTabInBg());
    }
    lcd.drawString(tabNames[i], x + tabW / 2, TAB_Y + TAB_H / 2 + 1);
  }
  lcd.endWrite();
}

void drawFullDeckUI() {
  lcd.fillScreen(thBg());
  drawHeader();
  drawGrid();
  drawVolumeBar();
  drawTabs();
}

// ============================================================================
// Apply Telemetry State
// ============================================================================
void applyPcState(JsonDocument& doc) {
  bool volChanged = false, toggleChanged = false, headerChanged = false;

  if (doc["volume"].is<int>() && !draggingSlider) {
    int nv = constrain((int)doc["volume"], 0, 100);
    if (nv != currentVolume) { currentVolume = nv; volChanged = true; }
  }
  if (doc["muted"].is<bool>()) {
    bool nm = doc["muted"];
    if (nm != isMuted) { isMuted = nm; volChanged = true; toggleChanged = true; }
  }
  if (doc["micMuted"].is<bool>()) {
    bool nmic = doc["micMuted"];
    if (nmic != isMicMuted) { isMicMuted = nmic; toggleChanged = true; }
  }
  if (doc["cpu"].is<int>()) {
    int nc = doc["cpu"];
    if (nc != pcCpu) { pcCpu = nc; headerChanged = true; }
  }
  if (doc["ram"].is<int>()) {
    int nr = doc["ram"];
    if (nr != pcRam) { pcRam = nr; headerChanged = true; }
  }
  if (doc["time"].is<const char*>()) {
    String nt = String((const char*)doc["time"]);
    if (nt != pcTimeStr) { pcTimeStr = nt; headerChanged = true; }
  }

  if (screenMode == MODE_DECK) {
    if (volChanged) drawVolumeBar();
    if (headerChanged && !(toastMsg.length() > 0 && millis() < toastUntilMs)) drawHeader();
    if (toggleChanged) {
      for (int i = 0; i < 8; i++) {
        if (buttons[currentTab][i].enabled && buttons[currentTab][i].toggleKind > 0) drawTile(i, false);
      }
    }
  }
}

// ============================================================================
// Communication: USB Serial + Wi-Fi HTTP
// ============================================================================
void sendHelloSerial() {
  JsonDocument doc;
  doc["type"]       = "hello";
  doc["device"]     = "TMEElab_DECK_V5";
  doc["wifi"]       = (WiFi.status() == WL_CONNECTED);
  doc["ip"]         = (WiFi.status() == WL_CONNECTED) ? WiFi.localIP().toString() : "";
  doc["ssid"]       = wifiSsid;
  doc["host"]       = pcHost;
  doc["port"]       = pcPort;
  doc["rot"]        = dispRotation;
  doc["inv"]        = dispInvert;
  doc["themeLight"] = themeLight;
  doc["sleepMin"]   = sleepMinutes;
  doc["sleepOff"]   = sleepOff;
  doc["layoutVer"]  = layoutVersion;
  serializeJson(doc, Serial);
  Serial.println();
}

void sendJsonPayload(const String& payload) {
  Serial.println(payload);

  if (!usbConnected && WiFi.status() == WL_CONNECTED && pcHost.length() > 0) {
    HTTPClient http;
    String url = "http://" + pcHost + ":" + String(pcPort) + "/api/action";
    http.setTimeout(900);
    if (http.begin(url)) {
      http.addHeader("Content-Type", "application/json");
      int code = http.POST(payload);
      if (code == 200) {
        wifiFailCount = 0;
        if (!wifiServerOk) { wifiServerOk = true; checkConnectionTransition(); }
        String resp = http.getString();
        JsonDocument rdoc;
        if (!deserializeJson(rdoc, resp)) {
          applyPcState(rdoc);
          if (rdoc["toast"].is<const char*>()) showToast(String((const char*)rdoc["toast"]));
        }
      } else {
        wifiFailCount++;
        if (wifiFailCount >= 2 && wifiServerOk) { wifiServerOk = false; checkConnectionTransition(); }
      }
      http.end();
    }
  }
}

void sendSlotAction(int tab, int idx) {
  JsonDocument doc;
  doc["type"] = "slot";
  doc["tab"]  = tab;
  doc["idx"]  = idx;
  String payload;
  serializeJson(doc, payload);
  sendJsonPayload(payload);
}

void sendNamedAction(const char* actionId, int value = -1) {
  JsonDocument doc;
  doc["type"]   = "action";
  doc["action"] = actionId;
  if (value >= 0) doc["value"] = value;
  String payload;
  serializeJson(doc, payload);
  sendJsonPayload(payload);
}

bool downloadIconOverWifi(int tab, int idx) {
  if (!fsReady || WiFi.status() != WL_CONNECTED || pcHost.length() == 0) return false;
  HTTPClient http;
  String url = "http://" + pcHost + ":" + String(pcPort) + "/api/icon/" + String(tab) + "/" + String(idx) + ".png";
  http.setTimeout(1500);
  if (!http.begin(url)) return false;
  int code = http.GET();
  bool ok = false;
  if (code == 200) {
    int len = http.getSize();
    if (len > 20 && len <= 8192) {
      File f = LittleFS.open(iconPath(tab, idx), "w");
      if (f) {
        WiFiClient* stream = http.getStreamPtr();
        uint8_t buf[256];
        int rem = len;
        while (http.connected() && rem > 0) {
          size_t avail = stream->available();
          if (avail) {
            int c = stream->readBytes(buf, min((int)avail, min((int)sizeof(buf), rem)));
            f.write(buf, c);
            rem -= c;
          } else delay(2);
        }
        f.close();
        ok = (rem == 0);
      }
    }
  }
  http.end();
  return ok;
}

void fetchLayoutOverWifi() {
  if (WiFi.status() != WL_CONNECTED || pcHost.length() == 0) return;
  HTTPClient http;
  String url = "http://" + pcHost + ":" + String(pcPort) + "/api/layout?compact=1";
  http.setTimeout(2200);
  if (http.begin(url)) {
    int code = http.GET();
    if (code == 200) {
      String body = http.getString();
      http.end();

      JsonDocument doc;
      if (!deserializeJson(doc, body)) {
        uint32_t ver = doc["layoutVer"] | 0;
        if (doc["tabCount"].is<int>()) {
          tabCount = constrain((int)doc["tabCount"], 1, MAX_TABS);
          if (currentTab >= tabCount) currentTab = 0;
        }
        bool dispChanged = false;
        if (doc["sleepMin"].is<int>()) { sleepMinutes = (uint8_t)constrain((int)doc["sleepMin"], 0, 60); dispChanged = true; }
        if (doc["sleepOff"].is<bool>()) { sleepOff = doc["sleepOff"]; dispChanged = true; }
        if (doc["themeLight"].is<bool>()) { themeLight = doc["themeLight"]; dispChanged = true; }
        if (dispChanged) saveDisplaySettings();

        JsonArray tabs = doc["tabs"].as<JsonArray>();
        for (int t = 0; t < MAX_TABS && t < (int)tabs.size(); t++) {
          const char* tName = tabs[t]["name"] | tabNames[t];
          strncpy(tabNames[t], tName, sizeof(tabNames[t]) - 1);
          tabNames[t][sizeof(tabNames[t]) - 1] = '\0';

          JsonArray btns = tabs[t]["buttons"].as<JsonArray>();
          for (int i = 0; i < 8 && i < (int)btns.size(); i++) {
            JsonObject b = btns[i];
            buttons[t][i].enabled = b["enabled"].is<bool>() ? (bool)b["enabled"] : true;
            const char* lbl = b["label"] | "";
            strncpy(buttons[t][i].label, lbl, sizeof(buttons[t][i].label) - 1);
            buttons[t][i].label[sizeof(buttons[t][i].label) - 1] = '\0';
            if (b["color"].is<const char*>()) buttons[t][i].color = parseHexColor(b["color"], buttons[t][i].color);
            else if (b["color"].is<uint32_t>()) buttons[t][i].color = b["color"];
            buttons[t][i].icon = b["icon"] | buttons[t][i].icon;
            buttons[t][i].requireConfirm = b["confirm"] | false;
            buttons[t][i].toggleKind = b["toggleKind"] | 0;

            bool wantImg = b["hasImg"] | false;
            uint32_t newHash = b["imgHash"] | 0;
            if (wantImg && buttons[t][i].enabled) {
              String p = iconPath(t, i);
              if (newHash != buttons[t][i].imgHash || !LittleFS.exists(p)) {
                if (downloadIconOverWifi(t, i)) { buttons[t][i].hasImg = true; buttons[t][i].imgHash = newHash; }
              } else buttons[t][i].hasImg = true;
            } else {
              buttons[t][i].hasImg = false; buttons[t][i].imgHash = 0;
            }
          }
        }
        layoutVersion = ver;
        saveLayoutToFS();
        if (screenMode == MODE_DECK) drawFullDeckUI();
      }
      return;
    }
    http.end();
  }
}

void syncWifiState() {
  if (usbConnected || WiFi.status() != WL_CONNECTED || pcHost.length() == 0 || isInSettingsUi()) return;

  HTTPClient http;
  String url = "http://" + pcHost + ":" + String(pcPort) + "/api/state";
  http.setTimeout(750);
  if (http.begin(url)) {
    int code = http.GET();
    if (code == 200) {
      wifiFailCount = 0;
      if (!wifiServerOk) { wifiServerOk = true; checkConnectionTransition(); }
      String resp = http.getString();
      JsonDocument rdoc;
      if (!deserializeJson(rdoc, resp)) {
        applyPcState(rdoc);
        if (rdoc["layoutVer"].is<uint32_t>()) {
          uint32_t serverVer = rdoc["layoutVer"];
          if (serverVer != layoutVersion) {
            http.end();
            fetchLayoutOverWifi();
            return;
          }
        }
      }
    } else {
      wifiFailCount++;
      if (wifiFailCount >= 2 && wifiServerOk) { wifiServerOk = false; checkConnectionTransition(); }
    }
    http.end();
  } else {
    wifiFailCount++;
    if (wifiFailCount >= 2 && wifiServerOk) { wifiServerOk = false; checkConnectionTransition(); }
  }
}

void handleSerialCommand(const String& line) {
  if (line.length() < 2 || line[0] != '{') return;
  JsonDocument doc;
  if (deserializeJson(doc, line)) return;

  lastUsbRxMs = millis();
  if (!usbConnected) {
    usbConnected = true;
    checkConnectionTransition();
  }

  const char* cmd = doc["cmd"] | "";

  if (strcmp(cmd, "ping") == 0) {
    sendHelloSerial();
  } else if (strcmp(cmd, "state") == 0) {
    applyPcState(doc);
  } else if (strcmp(cmd, "toast") == 0) {
    const char* m = doc["msg"] | "";
    if (m[0]) showToast(String(m));
  } else if (strcmp(cmd, "set_tabs") == 0) {
    if (doc["tabCount"].is<int>()) {
      tabCount = constrain((int)doc["tabCount"], 1, MAX_TABS);
      if (currentTab >= tabCount) currentTab = 0;
    }
    JsonArray names = doc["names"].as<JsonArray>();
    for (int t = 0; t < MAX_TABS && t < (int)names.size(); t++) {
      const char* nm = names[t] | tabNames[t];
      strncpy(tabNames[t], nm, sizeof(tabNames[t]) - 1);
      tabNames[t][sizeof(tabNames[t]) - 1] = '\0';
    }
    if (screenMode == MODE_DECK) drawTabs();
  } else if (strcmp(cmd, "set_btn") == 0) {
    int t = doc["tab"] | -1;
    int i = doc["idx"] | -1;
    if (t >= 0 && t < MAX_TABS && i >= 0 && i < 8) {
      buttons[t][i].enabled = doc["enabled"].is<bool>() ? (bool)doc["enabled"] : true;
      const char* lbl = doc["label"] | buttons[t][i].label;
      strncpy(buttons[t][i].label, lbl, sizeof(buttons[t][i].label) - 1);
      buttons[t][i].label[sizeof(buttons[t][i].label) - 1] = '\0';
      if (doc["color"].is<const char*>()) buttons[t][i].color = parseHexColor(doc["color"], buttons[t][i].color);
      else if (doc["color"].is<uint32_t>()) buttons[t][i].color = doc["color"];
      if (doc["icon"].is<int>()) buttons[t][i].icon = (uint8_t)((int)doc["icon"]);
      if (doc["confirm"].is<bool>()) buttons[t][i].requireConfirm = doc["confirm"];
      if (doc["toggleKind"].is<int>()) buttons[t][i].toggleKind = (uint8_t)((int)doc["toggleKind"]);
      if (doc["hasImg"].is<bool>()) {
        buttons[t][i].hasImg = doc["hasImg"];
        if (!buttons[t][i].hasImg) {
          buttons[t][i].imgHash = 0;
          if (fsReady && LittleFS.exists(iconPath(t, i))) LittleFS.remove(iconPath(t, i));
        }
      }
      if (t == currentTab && screenMode == MODE_DECK) drawTile(i, false);
    }
  } else if (strcmp(cmd, "img_begin") == 0) {
    int t = doc["tab"] | -1; int i = doc["idx"] | -1;
    if (imgUploadFile) imgUploadFile.close();
    if (fsReady && t >= 0 && t < MAX_TABS && i >= 0 && i < 8) {
      imgUploadTab = t; imgUploadIdx = i;
      imgUploadFile = LittleFS.open(iconPath(t, i), "w");
    }
  } else if (strcmp(cmd, "img_chunk") == 0) {
    const char* b64 = doc["d"] | "";
    if (imgUploadFile && b64[0]) {
      uint8_t dec[220];
      size_t n = decodeBase64(b64, dec, sizeof(dec));
      if (n > 0) imgUploadFile.write(dec, n);
    }
  } else if (strcmp(cmd, "img_end") == 0) {
    if (imgUploadFile) imgUploadFile.close();
    int t = doc["tab"] | imgUploadTab; int i = doc["idx"] | imgUploadIdx;
    uint32_t h = doc["hash"] | 1;
    if (t >= 0 && t < MAX_TABS && i >= 0 && i < 8) {
      buttons[t][i].hasImg = true; buttons[t][i].imgHash = h;
      if (t == currentTab && screenMode == MODE_DECK) drawTile(i, false);
    }
    imgUploadTab = -1; imgUploadIdx = -1;
  } else if (strcmp(cmd, "save_layout") == 0) {
    if (doc["ver"].is<uint32_t>()) layoutVersion = doc["ver"];
    saveLayoutToFS();
    if (screenMode == MODE_DECK) { drawGrid(); drawTabs(); }
    sendHelloSerial();
  } else if (strcmp(cmd, "wifi") == 0) {
    wifiSsid = doc["ssid"] | "";
    wifiPass = doc["pass"] | "";
    pcHost   = doc["host"] | "";
    pcPort   = doc["port"] | 8765;
    saveWifiSettings();
    connectWifiIfConfigured();
    sendHelloSerial();
    if (screenMode == MODE_DECK) drawHeader();
    else if (screenMode == MODE_STANDBY) drawStandbyStatusArea();
  } else if (strcmp(cmd, "display") == 0) {
    if (doc["rot"].is<int>()) { dispRotation = ((int)doc["rot"]) & 3; lcd.setRotation(dispRotation); }
    if (doc["inv"].is<bool>()) { dispInvert = doc["inv"]; lcd.invertDisplay(dispInvert); }
    if (doc["sleepMin"].is<int>()) sleepMinutes = (uint8_t)constrain((int)doc["sleepMin"], 0, 60);
    if (doc["sleepOff"].is<bool>()) sleepOff = doc["sleepOff"];
    if (doc["themeLight"].is<bool>()) themeLight = doc["themeLight"];
    saveDisplaySettings();
    wakeDisplay();
    if (screenMode == MODE_DECK) drawFullDeckUI();
    else if (screenMode == MODE_STANDBY) drawStandbyScreen();
    else if (screenMode == MODE_SETTINGS) drawSettingsScreen();
    sendHelloSerial();
  } else if (strcmp(cmd, "calibrate") == 0) {
    runTouchCalibration();
  }
}

void pollSerial() {
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n') {
      serialLine.trim();
      if (serialLine.length() > 0) handleSerialCommand(serialLine);
      serialLine = "";
    } else if (c != '\r') {
      if (serialLine.length() < 600) serialLine += c;
    }
  }
}

// ============================================================================
// Touch Calibration
// ============================================================================
void runTouchCalibration() {
  wakeDisplay();
  uint32_t bg = thBg();
  lcd.fillScreen(bg);
  lcd.loadFont(font_vn_14);
  lcd.setTextDatum(middle_center);
  lcd.setTextColor(thText(), bg);
  lcd.drawString("Hiệu chỉnh cảm ứng", SCREEN_W / 2, SCREEN_H / 2 - 12);
  lcd.loadFont(font_vn_12);
  lcd.setTextColor(thMuted(), bg);
  lcd.drawString("Chạm lần lượt 4 góc màn hình", SCREEN_W / 2, SCREEN_H / 2 + 12);

  lcd.calibrateTouch(touchCalData, thText(), bg, 18);
  saveTouchCal();
  if (screenMode == MODE_DECK) drawFullDeckUI();
  else if (screenMode == MODE_SETTINGS) drawSettingsScreen();
  else drawStandbyScreen();
}

// ============================================================================
// Touch Handling: Settings, Wi-Fi Scanner, Keyboard & Deck
// ============================================================================
void handleSettingsTap(int tx, int ty) {
  // Back button (top-right)
  if (ty <= 35 && tx >= 220) {
    closeDeckSettings();
    return;
  }
  // Row 1 (y=40..82): Wi-Fi setup
  if (ty >= 40 && ty <= 82) {
    startWifiScanUI();
    return;
  }
  // Row 2 (y=90..132): Toggle Light / Dark Theme
  if (ty >= 90 && ty <= 132) {
    themeLight = !themeLight;
    saveDisplaySettings();
    if (usbConnected) sendHelloSerial();
    drawSettingsScreen();
    return;
  }
  // Row 3 (y=140..180): Xoay 180° | Đảo màu
  if (ty >= 140 && ty <= 180) {
    if (tx < 160) {
      dispRotation = (dispRotation == 1) ? 3 : 1;
      lcd.setRotation(dispRotation);
    } else {
      dispInvert = !dispInvert;
      lcd.invertDisplay(dispInvert);
    }
    saveDisplaySettings();
    if (usbConnected) sendHelloSerial();
    drawSettingsScreen();
    return;
  }
  // Row 4 (y=188..232): Hiệu chỉnh cảm ứng | Chu kỳ Tự ngủ (0->1->3->5->10->0)
  if (ty >= 188 && ty <= 232) {
    if (tx < 160) {
      runTouchCalibration();
    } else {
      if (sleepMinutes == 0) sleepMinutes = 1;
      else if (sleepMinutes == 1) sleepMinutes = 3;
      else if (sleepMinutes == 3) sleepMinutes = 5;
      else if (sleepMinutes == 5) sleepMinutes = 10;
      else sleepMinutes = 0;
      saveDisplaySettings();
      if (usbConnected) sendHelloSerial();
      drawSettingsScreen();
    }
    return;
  }
}

void handleWifiScanTap(int tx, int ty) {
  if (ty <= 34) {
    if (tx >= 230) { screenMode = MODE_SETTINGS; drawSettingsScreen(); }
    else if (tx >= 155) { startWifiScanUI(); }
    return;
  }
  if (ty >= 200) {
    int totalPages = max(1, (scanCount + 3) / 4);
    if (tx < 120 && scanPage > 0) { scanPage--; drawWifiScanScreen(); }
    else if (tx > 200 && scanPage + 1 < totalPages) { scanPage++; drawWifiScanScreen(); }
    return;
  }
  for (int row = 0; row < 4; row++) {
    int y = 38 + row * 40;
    if (ty >= y && ty <= y + 36) {
      int idx = scanPage * 4 + row;
      if (idx < scanCount) {
        if (scanOpen[idx]) {
          connectWithEnteredWifi(scanSsids[idx], "");
        } else {
          kbTargetSsid = scanSsids[idx];
          kbInput = (kbTargetSsid == wifiSsid) ? wifiPass : "";
          kbLayer = 0;
          screenMode = MODE_KEYBOARD;
          drawKeyboardScreen();
        }
      }
      return;
    }
  }
}

void handleKeyboardTap(int tx, int ty) {
  // Cancel top-right
  if (ty <= 30 && tx >= 248) {
    screenMode = MODE_WIFI_SCAN;
    drawWifiScanScreen();
    return;
  }
  // Row 0 (y=68..106)
  if (ty >= 68 && ty <= 106) {
    const char* r0 = KB_ROWS[kbLayer][0];
    int idx = (tx - 6) / 31;
    if (idx >= 0 && idx < (int)strlen(r0) && kbInput.length() < 63) {
      kbInput += r0[idx];
      drawKeyboardInputBox();
    }
    return;
  }
  // Row 1 (y=110..148)
  if (ty >= 110 && ty <= 148) {
    const char* r1 = KB_ROWS[kbLayer][1];
    int len1 = strlen(r1);
    int step1 = (len1 == 10) ? 31 : 34;
    int x0_1 = (SCREEN_W - (len1 * step1 - 2)) / 2;
    int idx = (tx - x0_1) / step1;
    if (tx >= x0_1 && idx >= 0 && idx < len1 && kbInput.length() < 63) {
      kbInput += r1[idx];
      drawKeyboardInputBox();
    }
    return;
  }
  // Row 2 (y=152..190)
  if (ty >= 152 && ty <= 190) {
    if (tx < 50) {
      kbLayer = (kbLayer == 1) ? 0 : (kbLayer == 0 ? 1 : 0);
      drawKeyboardScreen();
      return;
    }
    if (tx >= 270) {
      if (kbInput.length() > 0) {
        kbInput.remove(kbInput.length() - 1);
        drawKeyboardInputBox();
      }
      return;
    }
    const char* r2 = KB_ROWS[kbLayer][2];
    int idx = (tx - 52) / 31;
    if (idx >= 0 && idx < (int)strlen(r2) && kbInput.length() < 63) {
      kbInput += r2[idx];
      drawKeyboardInputBox();
    }
    return;
  }
  // Row 3 (y=194..236)
  if (ty >= 194) {
    if (tx < 76) {
      kbLayer = (kbLayer == 2) ? 0 : 2;
      drawKeyboardScreen();
    } else if (tx < 214) {
      if (kbInput.length() < 63) { kbInput += ' '; drawKeyboardInputBox(); }
    } else {
      connectWithEnteredWifi(kbTargetSsid, kbInput);
    }
    return;
  }
}

void handleSliderTouch(int tx) {
  int newVol = map(constrain(tx, SLIDER_X1, SLIDER_X2), SLIDER_X1, SLIDER_X2, 0, 100);
  if (newVol != currentVolume || isMuted) {
    currentVolume = newVol;
    isMuted = false;
    drawVolumeBar();
    volDirty = true;
    uint32_t now = millis();
    if (now - lastVolSendMs >= 90) {
      sendNamedAction("vol_set", currentVolume);
      lastVolSendMs = now;
      volDirty = false;
    }
  }
}

void handleTap(int tx, int ty) {
  if (screenMode == MODE_SETTINGS) { handleSettingsTap(tx, ty); return; }
  if (screenMode == MODE_WIFI_SCAN) { handleWifiScanTap(tx, ty); return; }
  if (screenMode == MODE_KEYBOARD) { handleKeyboardTap(tx, ty); return; }

  if (screenMode == MODE_STANDBY) {
    // Top-right "Cài đặt" button OR bottom Wi-Fi pill opens Deck Settings!
    if ((ty <= 38 && tx >= 220) || (ty >= 200 && tx >= 125)) {
      openDeckSettings();
      return;
    }
    lcd.setBrightness(195);
    standbyBoostUntilMs = millis() + 4500;
    return;
  }

  if (screenMode == MODE_READY_BANNER) {
    screenMode = MODE_DECK;
    drawFullDeckUI();
    return;
  }

  if (isSleeping) { wakeDisplay(); return; }
  lastActivityMs = millis();

  // Top-left "TMEElab" logo tap -> open "Cài đặt Deck"!
  if (ty <= 24 && tx <= 95) {
    openDeckSettings();
    return;
  }

  // Speaker Mute Icon
  if (ty >= SLIDER_Y - 4 && ty <= SLIDER_Y + SLIDER_H + 2 && tx < SLIDER_X1) {
    isMuted = !isMuted;
    drawVolumeBar();
    setRgbLed(isMuted, !isMuted, false, 120);
    sendNamedAction("media_mute");
    return;
  }

  // Volume Slider Track
  if (ty >= SLIDER_Y - 4 && ty <= SLIDER_Y + SLIDER_H + 2 && tx >= SLIDER_X1 && tx <= SLIDER_X2 + 12) {
    draggingSlider = true;
    handleSliderTouch(tx);
    return;
  }

  // Dynamic Bottom Tabs
  if (ty >= TAB_Y - 4 && ty <= SCREEN_H) {
    int tabW, gap, x0;
    getTabLayout(tabW, gap, x0);
    int n = constrain((int)tabCount, 1, MAX_TABS);
    for (int i = 0; i < n; i++) {
      int bx = x0 + i * (tabW + gap);
      if (tx >= bx - 3 && tx <= bx + tabW + 3) {
        if (currentTab != i) {
          currentTab = i;
          armedTab = -1; armedBtn = -1; pressedBtn = -1;
          drawHeader(); drawGrid(); drawTabs();
        }
        return;
      }
    }
    return;
  }

  // 4x2 Button Grid
  for (int i = 0; i < 8; i++) {
    int bx, by;
    getTileRect(i, bx, by);
    if (tx >= bx && tx <= bx + TILE_W && ty >= by && ty <= by + TILE_H) {
      const DeckButton& btn = buttons[currentTab][i];
      if (!btn.enabled) return;

      if (btn.requireConfirm) {
        bool alreadyArmed = (armedTab == currentTab && armedBtn == i && millis() < armedUntilMs);
        if (!alreadyArmed) {
          armedTab = currentTab; armedBtn = i; armedUntilMs = millis() + 3000;
          setRgbLed(true, false, false, 180);
          drawTile(i, false);
          return;
        } else {
          armedTab = -1; armedBtn = -1;
          drawTile(i, true);
          pressedBtn = i; pressedUntilMs = millis() + 200;
          setRgbLed(false, false, true, 140);
          sendSlotAction(currentTab, i);
          return;
        }
      }

      if (armedTab == currentTab && armedBtn >= 0) {
        int prevArmed = armedBtn;
        armedTab = -1; armedBtn = -1;
        drawTile(prevArmed, false);
      }

      pressedBtn = i; pressedUntilMs = millis() + 160;
      drawTile(i, true);
      setRgbLed(false, false, true, 100);
      sendSlotAction(currentTab, i);
      return;
    }
  }
}

void pollTouch() {
  uint16_t tx = 0, ty = 0;
  bool touching = lcd.getTouch(&tx, &ty);
  uint32_t now = millis();

  if (touching) {
    if (!wasTouching) {
      if (now - lastTapMs > 120) {
        lastTapMs = now;
        handleTap((int)tx, (int)ty);
      }
    } else if (draggingSlider && screenMode == MODE_DECK) {
      lastActivityMs = now;
      handleSliderTouch((int)tx);
    }
    wasTouching = true;
  } else {
    if (draggingSlider) {
      draggingSlider = false;
      if (volDirty) { sendNamedAction("vol_set", currentVolume); volDirty = false; }
    }
    wasTouching = false;
  }
}

void pollBootButton() {
  static uint32_t bootDownMs = 0;
  if (digitalRead(BOOT_BTN_PIN) == LOW) {
    if (bootDownMs == 0) bootDownMs = millis();
    else if (millis() - bootDownMs > 2000) {
      bootDownMs = 0;
      runTouchCalibration();
    }
  } else {
    bootDownMs = 0;
  }
}

// ============================================================================
// Setup & Main Loop
// ============================================================================
void setup() {
  Serial.begin(115200);
  pinMode(BOOT_BTN_PIN, INPUT_PULLUP);
  pinMode(LED_R_PIN, OUTPUT);
  pinMode(LED_G_PIN, OUTPUT);
  pinMode(LED_B_PIN, OUTPUT);
  setRgbLed(false, false, false);

  fsReady = LittleFS.begin(true);
  loadSettings();
  loadLayoutFromFS();

  lcd.init();
  lcd.setRotation(dispRotation);
  lcd.invertDisplay(dispInvert);

  if (hasTouchCal) lcd.setTouchCalibrate(touchCalData);

  connectWifiIfConfigured();

  screenMode = MODE_STANDBY;
  lcd.setBrightness(95);
  drawStandbyScreen();
  sendHelloSerial();
}

void loop() {
  pollSerial();
  pollUdpDiscovery();
  pollTouch();
  pollBootButton();

  uint32_t now = millis();

  if (ledOffAtMs > 0 && now >= ledOffAtMs) setRgbLed(false, false, false);

  if (screenMode == MODE_READY_BANNER && now >= readyUntilMs) {
    screenMode = MODE_DECK;
    lastActivityMs = now;
    drawFullDeckUI();
  }

  if (screenMode == MODE_STANDBY) {
    if (standbyBoostUntilMs > 0 && now >= standbyBoostUntilMs) {
      standbyBoostUntilMs = 0;
      lcd.setBrightness(95);
    }
    if (now - lastStandbyAnimMs > 650) {
      lastStandbyAnimMs = now;
      standbyDotStep++;
      drawStandbyStatusArea();
    }
  }

  if (screenMode == MODE_DECK) {
    if (pressedBtn >= 0 && now >= pressedUntilMs) {
      int b = pressedBtn; pressedBtn = -1; drawTile(b, false);
    }
    if (armedTab >= 0 && now >= armedUntilMs) {
      int prevTab = armedTab, prevBtn = armedBtn;
      armedTab = -1; armedBtn = -1;
      if (prevTab == currentTab) drawTile(prevBtn, false);
    }
    if (toastMsg.length() > 0 && now >= toastUntilMs) {
      toastMsg = "";
      drawHeader();
    }
    if (!isSleeping && sleepMinutes > 0 && (now - lastActivityMs > (uint32_t)sleepMinutes * 60000UL)) {
      isSleeping = true;
      lcd.setBrightness(sleepOff ? 0 : 22);
    }
  }

  if (usbConnected && (now - lastUsbRxMs > 10000)) {
    usbConnected = false;
    checkConnectionTransition();
  }

  static wl_status_t lastWifiSt = WL_IDLE_STATUS;
  wl_status_t curWifiSt = WiFi.status();
  if (curWifiSt != lastWifiSt) {
    lastWifiSt = curWifiSt;
    if (curWifiSt != WL_CONNECTED) { wifiServerOk = false; checkConnectionTransition(); }
    if (screenMode == MODE_DECK) drawHeader();
    else if (screenMode == MODE_STANDBY) drawStandbyStatusArea();
    else if (screenMode == MODE_SETTINGS) drawSettingsScreen();
    if (curWifiSt == WL_CONNECTED && usbConnected) sendHelloSerial();
  }

  if (now - lastWifiSyncMs > 2000) {
    lastWifiSyncMs = now;
    syncWifiState();
  }

  delay(8);
}
