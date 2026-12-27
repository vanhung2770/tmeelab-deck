#pragma once
#include <LovyanGFX.hpp>
#include <math.h>

enum IconId : uint8_t {
  // Home
  ICON_CHROME = 0,
  ICON_CHATGPT,
  ICON_CAMERA,
  ICON_LOCK,
  ICON_FOLDER,
  ICON_TASKMGR,
  ICON_SETTINGS,
  ICON_POWER,
  // Media
  ICON_PLAYPAUSE,
  ICON_PREV,
  ICON_NEXT,
  ICON_MUTE,
  ICON_YOUTUBE,
  ICON_SPOTIFY,
  ICON_MIC_MUTE,
  ICON_MIXER,
  // Coding
  ICON_VSCODE,
  ICON_TERMINAL,
  ICON_GITHUB,
  ICON_FORMAT,
  ICON_COMMENT,
  ICON_SEARCH,
  ICON_RUN,
  ICON_DEVTOOLS
};

// Draw sleek minimalist white line icons centered at (cx, cy)
inline void drawDeckIcon(lgfx::LovyanGFX& g, IconId id, int cx, int cy, uint32_t col = 0xFFFFFF) {
  switch (id) {
    case ICON_CHROME: {
      g.drawCircle(cx, cy, 10, col);
      g.drawCircle(cx, cy, 9, col);
      g.drawCircle(cx, cy, 4, col);
      // 3 tangent spokes
      g.drawLine(cx, cy - 4, cx + 9, cy - 4, col);
      g.drawLine(cx - 3, cy + 2, cx - 8, cy - 6, col);
      g.drawLine(cx + 3, cy + 2, cx - 2, cy + 10, col);
      break;
    }
    case ICON_CHATGPT: {
      // 4-point sparkle star + tiny star (matches mockup)
      g.drawLine(cx, cy - 10, cx + 2, cy - 2, col);
      g.drawLine(cx + 2, cy - 2, cx + 10, cy, col);
      g.drawLine(cx + 10, cy, cx + 2, cy + 2, col);
      g.drawLine(cx + 2, cy + 2, cx, cy + 10, col);
      g.drawLine(cx, cy + 10, cx - 2, cy + 2, col);
      g.drawLine(cx - 2, cy + 2, cx - 10, cy, col);
      g.drawLine(cx - 10, cy, cx - 2, cy - 2, col);
      g.drawLine(cx - 2, cy - 2, cx, cy - 10, col);
      // Tiny sparkle top-right
      g.drawLine(cx + 8, cy - 9, cx + 8, cy - 5, col);
      g.drawLine(cx + 6, cy - 7, cx + 10, cy - 7, col);
      break;
    }
    case ICON_CAMERA: {
      g.drawRoundRect(cx - 10, cy - 6, 20, 14, 3, col);
      g.drawRoundRect(cx - 9, cy - 5, 18, 12, 2, col);
      g.drawLine(cx - 4, cy - 8, cx + 4, cy - 8, col);
      g.drawLine(cx - 5, cy - 6, cx - 4, cy - 8, col);
      g.drawLine(cx + 5, cy - 6, cx + 4, cy - 8, col);
      g.drawCircle(cx, cy + 1, 4, col);
      break;
    }
    case ICON_LOCK: {
      g.drawRoundRect(cx - 8, cy - 2, 16, 11, 2, col);
      g.drawRoundRect(cx - 7, cy - 1, 14, 9, 2, col);
      g.drawArc(cx, cy - 2, 5, 4, 180, 360, col);
      g.drawLine(cx - 5, cy - 5, cx - 5, cy - 2, col);
      g.drawLine(cx + 5, cy - 5, cx + 5, cy - 2, col);
      g.fillCircle(cx, cy + 3, 1, col);
      g.drawLine(cx, cy + 4, cx, cy + 6, col);
      break;
    }
    case ICON_FOLDER: {
      // Folder outline with top-left tab
      g.drawRoundRect(cx - 10, cy - 5, 20, 14, 2, col);
      g.drawLine(cx - 10, cy - 5, cx - 10, cy - 8, col);
      g.drawLine(cx - 10, cy - 8, cx - 2, cy - 8, col);
      g.drawLine(cx - 2, cy - 8, cx + 1, cy - 5, col);
      break;
    }
    case ICON_TASKMGR: {
      g.drawRoundRect(cx - 10, cy - 8, 20, 16, 3, col);
      // Pulse line inside
      g.drawLine(cx - 7, cy + 1, cx - 4, cy + 1, col);
      g.drawLine(cx - 4, cy + 1, cx - 1, cy - 4, col);
      g.drawLine(cx - 1, cy - 4, cx + 2, cy + 4, col);
      g.drawLine(cx + 2, cy + 4, cx + 5, cy - 1, col);
      g.drawLine(cx + 5, cy - 1, cx + 7, cy - 1, col);
      break;
    }
    case ICON_SETTINGS: {
      g.drawCircle(cx, cy, 6, col);
      g.drawCircle(cx, cy, 3, col);
      for (int i = 0; i < 8; i++) {
        float a = i * 3.1415926f / 4.0f;
        int x1 = cx + (int)roundf(cosf(a) * 6.5f);
        int y1 = cy + (int)roundf(sinf(a) * 6.5f);
        int x2 = cx + (int)roundf(cosf(a) * 9.5f);
        int y2 = cy + (int)roundf(sinf(a) * 9.5f);
        g.drawWideLine(x1, y1, x2, y2, 2, col);
      }
      break;
    }
    case ICON_POWER: {
      g.drawArc(cx, cy + 1, 9, 7, 305, 235, col);
      g.drawWideLine(cx, cy - 10, cx, cy - 1, 2, col);
      break;
    }

    // --- MEDIA ICONS ---
    case ICON_PLAYPAUSE: {
      g.fillTriangle(cx - 9, cy - 7, cx - 9, cy + 7, cx + 1, cy, col);
      g.fillRect(cx + 4, cy - 7, 3, 14, col);
      g.fillRect(cx + 9, cy - 7, 3, 14, col);
      break;
    }
    case ICON_PREV: {
      g.fillRect(cx - 9, cy - 7, 3, 14, col);
      g.fillTriangle(cx - 4, cy, cx + 7, cy - 7, cx + 7, cy + 7, col);
      break;
    }
    case ICON_NEXT: {
      g.fillTriangle(cx - 7, cy - 7, cx - 7, cy + 7, cx + 4, cy, col);
      g.fillRect(cx + 6, cy - 7, 3, 14, col);
      break;
    }
    case ICON_MUTE: {
      g.fillRect(cx - 10, cy - 3, 4, 6, col);
      g.fillTriangle(cx - 6, cy - 3, cx - 6, cy + 3, cx, cy - 7, col);
      g.fillTriangle(cx - 6, cy + 3, cx, cy - 7, cx, cy + 7, col);
      g.drawWideLine(cx + 3, cy - 4, cx + 10, cy + 4, 2, col);
      g.drawWideLine(cx + 10, cy - 4, cx + 3, cy + 4, 2, col);
      break;
    }
    case ICON_YOUTUBE: {
      g.drawRoundRect(cx - 11, cy - 7, 22, 14, 4, col);
      g.drawRoundRect(cx - 10, cy - 6, 20, 12, 3, col);
      g.fillTriangle(cx - 3, cy - 4, cx - 3, cy + 4, cx + 5, cy, col);
      break;
    }
    case ICON_SPOTIFY: {
      g.drawCircle(cx, cy, 10, col);
      g.drawArc(cx, cy + 5, 11, 10, 235, 305, col);
      g.drawArc(cx, cy + 6, 8, 7, 235, 305, col);
      g.drawArc(cx, cy + 7, 5, 4, 235, 305, col);
      break;
    }
    case ICON_MIC_MUTE: {
      g.drawRoundRect(cx - 4, cy - 9, 8, 12, 4, col);
      g.drawArc(cx, cy, 7, 6, 0, 180, col);
      g.drawLine(cx, cy + 6, cx, cy + 10, col);
      g.drawLine(cx - 4, cy + 10, cx + 4, cy + 10, col);
      g.drawWideLine(cx - 9, cy - 8, cx + 9, cy + 8, 2, col);
      break;
    }
    case ICON_MIXER: {
      // 3 vertical equalizer sliders
      g.drawLine(cx - 7, cy - 8, cx - 7, cy + 8, col);
      g.fillCircle(cx - 7, cy - 3, 2, col);
      g.drawLine(cx, cy - 8, cx, cy + 8, col);
      g.fillCircle(cx, cy + 3, 2, col);
      g.drawLine(cx + 7, cy - 8, cx + 7, cy + 8, col);
      g.fillCircle(cx + 7, cy - 1, 2, col);
      break;
    }

    // --- CODING ICONS ---
    case ICON_VSCODE: {
      // < />
      g.drawWideLine(cx - 10, cy, cx - 5, cy - 5, 2, col);
      g.drawWideLine(cx - 10, cy, cx - 5, cy + 5, 2, col);
      g.drawWideLine(cx + 10, cy, cx + 5, cy - 5, 2, col);
      g.drawWideLine(cx + 10, cy, cx + 5, cy + 5, 2, col);
      g.drawWideLine(cx - 2, cy + 6, cx + 2, cy - 6, 2, col);
      break;
    }
    case ICON_TERMINAL: {
      g.drawRoundRect(cx - 11, cy - 8, 22, 16, 3, col);
      g.drawWideLine(cx - 7, cy - 3, cx - 3, cy, 2, col);
      g.drawWideLine(cx - 7, cy + 3, cx - 3, cy, 2, col);
      g.drawWideLine(cx, cy + 3, cx + 6, cy + 3, 2, col);
      break;
    }
    case ICON_GITHUB: {
      // Git branch icon
      g.drawCircle(cx - 5, cy - 6, 3, col);
      g.drawCircle(cx - 5, cy + 6, 3, col);
      g.drawCircle(cx + 6, cy - 2, 3, col);
      g.drawWideLine(cx - 5, cy - 3, cx - 5, cy + 3, 2, col);
      g.drawLine(cx - 5, cy + 3, cx + 6, cy + 1, col);
      break;
    }
    case ICON_FORMAT: {
      // Clean indented code lines
      g.drawWideLine(cx - 9, cy - 6, cx + 9, cy - 6, 2, col);
      g.drawWideLine(cx - 5, cy - 2, cx + 9, cy - 2, 2, col);
      g.drawWideLine(cx - 5, cy + 2, cx + 5, cy + 2, 2, col);
      g.drawWideLine(cx - 9, cy + 6, cx + 7, cy + 6, 2, col);
      break;
    }
    case ICON_COMMENT: {
      g.drawRoundRect(cx - 10, cy - 8, 20, 14, 3, col);
      g.drawWideLine(cx - 4, cy + 2, cx - 1, cy - 5, 2, col);
      g.drawWideLine(cx + 1, cy + 2, cx + 4, cy - 5, 2, col);
      break;
    }
    case ICON_SEARCH: {
      g.drawCircle(cx - 2, cy - 2, 6, col);
      g.drawCircle(cx - 2, cy - 2, 5, col);
      g.drawWideLine(cx + 3, cy + 3, cx + 9, cy + 9, 2, col);
      break;
    }
    case ICON_RUN: {
      g.drawCircle(cx, cy, 10, col);
      g.fillTriangle(cx - 3, cy - 5, cx - 3, cy + 5, cx + 6, cy, col);
      break;
    }
    case ICON_DEVTOOLS: {
      g.drawRoundRect(cx - 11, cy - 8, 22, 16, 2, col);
      g.drawLine(cx - 11, cy - 3, cx + 11, cy - 3, col);
      g.drawLine(cx - 6, cy + 1, cx - 2, cy + 5, col);
      g.drawLine(cx - 2, cy + 1, cx - 6, cy + 5, col);
      g.drawLine(cx + 2, cy + 3, cx + 8, cy + 3, col);
      break;
    }
  }
}

// Small header status icons (Wi-Fi & USB)
inline void drawWifiIcon(lgfx::LovyanGFX& g, int cx, int cy, uint32_t col) {
  g.fillCircle(cx, cy + 4, 1, col);
  g.drawArc(cx, cy + 4, 4, 3, 225, 315, col);
  g.drawArc(cx, cy + 4, 7, 6, 225, 315, col);
}

inline void drawUsbIcon(lgfx::LovyanGFX& g, int cx, int cy, uint32_t col) {
  g.drawLine(cx - 6, cy, cx + 6, cy, col);
  g.fillTriangle(cx + 5, cy - 2, cx + 5, cy + 2, cx + 8, cy, col);
  g.fillCircle(cx - 6, cy, 1, col);
  g.drawLine(cx - 2, cy, cx + 1, cy - 3, col);
  g.fillCircle(cx + 2, cy - 3, 1, col);
  g.drawLine(cx, cy, cx + 3, cy + 3, col);
  g.fillRect(cx + 2, cy + 2, 3, 3, col);
}

inline void drawSpeakerSmall(lgfx::LovyanGFX& g, int cx, int cy, bool muted, uint32_t col) {
  g.fillRect(cx - 7, cy - 2, 3, 5, col);
  g.fillTriangle(cx - 4, cy - 2, cx - 4, cy + 2, cx, cy - 5, col);
  g.fillTriangle(cx - 4, cy + 2, cx, cy - 5, cx, cy + 5, col);
  if (muted) {
    g.drawLine(cx + 2, cy - 3, cx + 7, cy + 3, 0xFF5A65);
    g.drawLine(cx + 7, cy - 3, cx + 2, cy + 3, 0xFF5A65);
  } else {
    g.drawArc(cx + 1, cy, 4, 3, 315, 45, col);
    g.drawArc(cx + 1, cy, 7, 6, 315, 45, col);
  }
}
