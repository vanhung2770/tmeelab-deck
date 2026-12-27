<div align="center">
  <img src="companion/brand/mascot_192.png" alt="TMEElab Deck Logo" width="110" style="border-radius: 24px;" />
  <h1>TMEElab. Deck</h1>
  <p><strong>Biến bo mạch ESP32-CYD (~150k) & Điện thoại/iPad thành Stream Deck không dây siêu mượt cho Windows</strong></p>
  <p><em>Think · Make · Express · Everyday — Một dự án mã nguồn mở từ <a href="https://tmeelab.com">TMEElab</a></em></p>

  <p>
    <img src="https://img.shields.io/static/v1?label=Hardware&message=ESP32-CYD+2.8in&color=0EA5E9&style=for-the-badge" alt="ESP32-CYD" />
    <img src="https://img.shields.io/static/v1?label=Backend&message=Zero-Dep+Node.js&color=22C55E&style=for-the-badge" alt="Zero Dependency Node.js" />
    <img src="https://img.shields.io/static/v1?label=Mobile&message=PWA+iOS+%26+Android&color=F472B6&style=for-the-badge" alt="Mobile PWA" />
    <img src="https://img.shields.io/static/v1?label=License&message=MIT&color=64748B&style=for-the-badge" alt="MIT License" />
  </p>
</div>

---

## Tổng quan sản phẩm

**TMEElab Deck** là hệ sinh thái Stream Deck DIY **3 trong 1** gọn nhẹ, hoàn toàn miễn phí và **không cần cài đặt bất kỳ gói `npm` hay thư viện Electron/Python nặng nề nào**:

1. **ESP32-CYD Touchscreen Deck**: Biến màn hình cảm ứng ESP32-2432S028R (`CYD2USB - ST7789`) thành bàn phím macro có giao diện tiếng Việt sắc nét, hoạt động cả qua **USB Serial** lẫn **Wi-Fi không dây** (tự tìm IP PC qua UDP).
2. **TMEElab Studio (PC App)**: Ứng dụng cấu hình kéo-thả trực quan trên Windows, tự quét toàn bộ ứng dụng cài sẵn trên máy, tự trích xuất icon `.exe`, tải ảnh biểu tượng tùy chỉnh và đồng bộ thẳng xuống flash của ESP32 mà **không cần nạp lại code**.
3. **TMEElab Mobile Deck (PWA)**: Quét mã QR từ PC để biến bất kỳ chiếc **iPhone, Android hay iPad** nào thành Stream Deck màn hình lớn — tự thêm/sửa nút và tab **không giới hạn** ngay trên điện thoại!

---

## Tính năng nổi bật

### 1. Phần cứng ESP32-CYD (v5)
- **Giao diện tiếng Việt có dấu mượt mà**: Tích hợp font smooth anti-aliased VLW (`Segoe UI`) hiển thị rõ nét trên màn hình 320×240.
- **Màn hình chờ Standby & Thông báo sẵn sàng**:
  - Khi PC đang tắt hoặc đang khởi động: tự giảm sáng dịu mắt, hiển thị màn hình chờ **TMEElab** kèm trạng thái USB/Wi-Fi.
  - Ngay giây PC khởi động xong: bật sáng 100%, nháy đèn LED xanh lá trên mạch và hiện bảng **`PC ĐÃ SẴN SÀNG!`** rồi tự mở vào lưới nút.
- **Menu `Cài đặt Deck` ngay trên màn hình cảm ứng**:
  - **Tự quét Wi-Fi 2.4GHz & nhập mật khẩu bằng bàn phím cảm ứng QWERTY** trực tiếp trên ESP32 (không cần cắm cáp vào PC).
  - **Chuyển giao diện Sáng / Tối (Light / Dark Mode)** ngay trên mạch, lưu vĩnh viễn vào NVS.
  - **Xoay màn hình 180°**, **Đảo màu (Invert)**, **Hiệu chỉnh cảm ứng 4 góc**, và chỉnh thời gian **Tự ngủ (Auto-Sleep)**.
- **Kết nối kép USB + Wi-Fi thông minh (UDP Auto-Discovery)**:
  - Cắm dây USB là chạy tức thì (`COMx`, độ trễ ~0ms).
  - Rút dây cắm sạc ngoài chạy qua Wi-Fi: tích hợp **UDP Auto-Discovery (cổng `8766`)** giúp ESP32 **tự dò ra đúng IP mới của PC** ngay cả khi router cấp IP động sau mỗi lần tắt/bật máy.
- **Đồng bộ 2 chiều & Tiện ích thực tế**:
  - Thanh trượt âm lượng đồng bộ 2 chiều với Windows CoreAudio.
  - Hiển thị **Đồng hồ PC + % CPU + % RAM** theo thời gian thực trên thanh tiêu đề.
  - Thanh **Action Toast** xác nhận lệnh (`✓ Mở Chrome`, `Đã tắt Mic!`) + nháy LED RGB tích hợp.
  - Nút **Tắt tiếng** & **Tắt Mic** tự động đổi sang **màu đỏ nổi bật** đồng bộ với trạng thái thật trên Windows.
  - Hỗ trợ **thêm/xóa nút** (ô trống), **1–4 Tab tùy biến tên**, **ảnh biểu tượng PNG 32×32** lưu trong `LittleFS`, và **xác nhận 2 lần** cho các nút nguy hiểm (`Khóa PC`, `Tắt PC`).
  - **Tự động giảm sáng / tắt đèn nền** khi không dùng, cú chạm đầu tiên chỉ để đánh thức mà không bấm nhầm nút.

### 2. Ứng dụng cấu hình trên Windows (`TMEElab Studio`)
- **Zero-dependency Node.js**: Chỉ cần Node.js có sẵn, không cần `npm install`, khởi động cực nhanh (~2 giây).
- **Chỉnh sửa trực quan**: Kéo-thả đổi vị trí nút, thêm/xóa nút, đổi màu, chọn 24 icon vector có sẵn, tải ảnh tùy chỉnh (`PNG/JPG/WEBP/SVG`), đổi tên tab và bật/tắt Tab 4.
- **Tự động quét toàn bộ ứng dụng trên máy Windows**: Quét cả ứng dụng Desktop (`.exe`), Electron lẫn Microsoft Store / StartApps, kèm ô tìm kiếm nhanh và nút **1 chạm trích xuất icon từ file `.exe`**.
- **Đa dạng hành động**: Mở ứng dụng, mở URL / Windows URI (`ms-settings:`), gửi tổ hợp phím tắt (Hotkey / Media Keys), lệnh hệ thống (Khóa / Ngủ / Tắt / Khởi động lại PC), điều khiển Loa / Mic.
- **Hỗ trợ chạy ngầm cùng Windows**: Tự khởi động ẩn không hiện cửa sổ dòng lệnh qua `start_background.vbs`.

### 3. Ứng dụng Điện thoại / Máy tính bảng (`TMEElab Mobile Deck PWA`)
- **Kết nối 2 giây qua mã QR offline** hiển thị sẵn trong tab `Điện thoại (App QR)` của TMEElab Studio.
- **Cài đặt chuẩn PWA** ra màn hình chính iPhone (Safari) & Android (Chrome) chạy full-screen như app thật.
- **Cuộn dọc không giới hạn số nút & tạo không giới hạn số Tab** (`Code`, `Học tập`, `Làm việc`, `3D Print`, `Giải trí`...).
- **Tự cài đặt & chỉnh sửa ngay trên điện thoại**: Thêm/xóa/di chuyển nút, tải ảnh từ thư viện ảnh điện thoại, chọn 175+ ứng dụng trên PC, đổi màu/icon/tab ngay trên trình duyệt mobile.
- **Thanh trạng thái PC cỡ lớn tùy biến**: Hiển thị đồng hồ, % CPU, % RAM (kèm thanh tải đổi màu) và nút tắt/bật Mic nhanh — tùy chỉnh kích thước (`Lớn` / `Gọn`) và bật/tắt từng thông số trong phần Cài đặt.

---

## Kiến trúc hệ thống

```mermaid
flowchart LR
    ESP["ESP32-CYD 2.8''<br/>(LovyanGFX + LittleFS + NVS)"]
    MOB["Điện thoại / iPad<br/>(Mobile Deck PWA)"]
    PC["Windows PC Companion<br/>(Node.js Server :8765 + UDP :8766)"]
    WIN["Windows API<br/>(CoreAudio + Win32 Hotkeys + StartApps)"]

    ESP <-->|"USB Serial (115200)<br/>hoặc Wi-Fi HTTP + UDP Discovery"| PC
    MOB <-->|"Wi-Fi LAN HTTP<br/>(QR Code /mobile)"| PC
    PC <-->|"PowerShell / C# In-Memory Bridge"| WIN
```

---

## Yêu cầu phần cứng & Sơ đồ chân (ESP32-CYD)

Dự án được cấu hình sẵn cho bo mạch **ESP32-2432S028R bản 2 cổng USB (`CYD2USB` — Micro-USB + USB-C, màn ST7789 + cảm ứng XPT2046)**:

| Thành phần | Chân GPIO | Ghi chú |
|---|---|---|
| **Màn hình TFT (ST7789 - SPI2/HSPI)** | `SCLK=14`, `MOSI=13`, `MISO=12`, `CS=15`, `DC=2`, `RST=-1` | `40MHz`, `BGR`, `240×320` |
| **Đèn nền (Backlight PWM)** | `GPIO 21` | Điều chỉnh độ sáng & Auto-Sleep |
| **Cảm ứng (XPT2046 - SPI3/VSPI)** | `CLK=25`, `MOSI=32`, `MISO=39`, `CS=33`, `IRQ=36` | Bus tách riêng (`bus_shared = false`) |
| **LED RGB tích hợp (Active LOW)** | `R=4`, `G=16`, `B=17` | Nháy xanh khi sẵn sàng, phản hồi phím |
| **Nút BOOT vật lý** | `GPIO 0` | Giữ 2 giây để hiệu chỉnh cảm ứng 4 góc |

> **Lưu ý cho bản 1 cổng Micro-USB (`ILI9341`):** Trong file [`firmware/tme_deck/lgfx_cyd2usb.h`](firmware/tme_deck/lgfx_cyd2usb.h), chỉ cần đổi `lgfx::Panel_ST7789` thành `lgfx::Panel_ILI9341` là dùng bình thường.

---

## Hướng dẫn cài đặt nhanh

### Bước 1: Yêu cầu trên Windows
- Windows 10 / 11
- [Node.js](https://nodejs.org/) (v18+ trở lên — không cần chạy `npm install`)
- [Arduino IDE 2.x](https://www.arduino.cc/en/software) hoặc [Arduino CLI](https://arduino.github.io/arduino-cli/) để nạp firmware cho ESP32 *(nếu chỉ dùng bản Mobile Deck trên điện thoại thì có thể bỏ qua Bước 2!)*

### Bước 2: Nạp firmware lên ESP32-CYD
1. Cài board package **`esp32` (Espressif Systems)** và 2 thư viện:
   - `LovyanGFX`
   - `ArduinoJson` (v7+)
2. Mở [`firmware/tme_deck/tme_deck.ino`](firmware/tme_deck/tme_deck.ino), chọn:
   - **Board:** `ESP32 Dev Module`
   - **Partition Scheme:** `Huge APP (3MB No OTA/1MB SPIFFS)` *(quan trọng để đủ bộ nhớ cho font tiếng Việt & LittleFS)*
   - **Port:** Cổng COM của ESP32 (ví dụ `COM4`)
3. Hoặc nạp nhanh bằng `arduino-cli`:
   ```powershell
   arduino-cli core install esp32:esp32
   arduino-cli lib install "LovyanGFX" "ArduinoJson"
   arduino-cli compile --fqbn esp32:esp32:esp32:PartitionScheme=huge_app firmware/tme_deck
   arduino-cli upload -p COM4 --fqbn esp32:esp32:esp32:PartitionScheme=huge_app firmware/tme_deck
   ```

### Bước 3: Chạy TMEElab Studio trên Windows
1. Mở thư mục `companion/` và bấm đúp vào **[`TMEElab Studio.bat`](companion/TMEElab%20Studio.bat)**.
   - Lần chạy đầu tiên server sẽ tự tạo `config.json` từ `config.example.json` và tự kết nối với ESP32 qua USB.
2. *(Tùy chọn)* Để tự khởi động ngầm cùng Windows: tạo shortcut của [`companion/start_background.vbs`](companion/start_background.vbs) (chạy qua `wscript.exe`) đặt vào thư mục `shell:startup`.

### Bước 4: Dùng không dây (Wi-Fi ESP32 & Điện thoại Mobile Deck)
1. **Mở cổng Windows Firewall (chỉ làm 1 lần):** Chuột phải vào [`companion/allow_wifi_firewall.bat`](companion/allow_wifi_firewall.bat) → chọn **Run as administrator** để mở **TCP `8765`** và **UDP `8766`** cho mạng Private.
2. **Kết nối Wi-Fi cho ESP32-CYD:**
   - Cách 1: Chạm **`Cài đặt`** ngay trên màn hình ESP32 → **`Kết nối Wi-Fi (2.4GHz)`** → chọn mạng và nhập mật khẩu bằng bàn phím cảm ứng.
   - Cách 2: Vào tab **`Không dây (Wi-Fi)`** trong **TMEElab Studio** trên PC và bấm gửi xuống ESP32.
   - Rút cáp khỏi PC, cắm ESP32 vào củ sạc/pin dự phòng bất kỳ — mạch sẽ tự dò tìm PC qua UDP!
3. **Kết nối Điện thoại / iPad:**
   - Trong **TMEElab Studio**, mở tab **`Điện thoại (App QR)`** → dùng camera điện thoại quét mã QR → chọn **Thêm vào màn hình chính** (Safari trên iOS / Chrome trên Android).

---

## Cấu trúc thư mục

```text
esp32-cyd-stream-deck/
├── firmware/
│   └── tme_deck/
│       ├── tme_deck.ino         # Firmware chính ESP32-CYD (v5)
│       ├── lgfx_cyd2usb.h       # Cấu hình LovyanGFX cho CYD2USB (ST7789 + XPT2046)
│       ├── icons.h              # 24 icon vector vẽ trực tiếp bằng LovyanGFX
│       ├── fonts_vn.h           # Font mượt anti-aliased VLW hỗ trợ đầy đủ tiếng Việt
│       └── tmeelab_logo.h       # Ảnh mascot thương hiệu TMEElab (PROGMEM JPEG)
├── companion/
│   ├── server.js                # Server Node.js thuần (HTTP :8765 + UDP :8766 + Serial)
│   ├── dashboard.html           # Giao diện TMEElab Studio trên PC
│   ├── mobile.html              # Ứng dụng Mobile Deck PWA (tùy chỉnh & cuộn không giới hạn)
│   ├── qrcode.js                # Bộ sinh mã QR thuần JS chạy 100% offline
│   ├── win_helper.ps1           # Bridge Win32 CoreAudio, CPU/RAM, Hotkey & App Launcher
│   ├── serial_bridge.ps1        # Bridge USB Serial tự động tìm & kết nối lại cổng COM
│   ├── scan_apps.ps1            # Quét toàn bộ ứng dụng Desktop & Microsoft Store trên máy
│   ├── extract_icon.ps1         # Trích xuất icon PNG từ file .exe
│   ├── config.example.json      # File cấu hình nút mặc định mẫu
│   ├── TMEElab Studio.bat       # Mở ứng dụng TMEElab Studio dạng cửa sổ desktop
│   ├── start_background.vbs     # Chạy ngầm ẩn cửa sổ CMD (dùng cho Windows Startup)
│   ├── allow_wifi_firewall.bat  # Mở nhanh cổng TCP 8765 + UDP 8766 trên Windows Firewall
│   └── brand/                   # Logo, favicon & icon PWA 192×192
├── .gitignore
├── LICENSE
└── README.md
```

---

## Khắc phục sự cố nhanh (FAQ)

| Vấn đề | Cách xử lý |
|---|---|
| **Chạm màn hình ESP32 bị lệch / ngược chiều** | Giữ nút vật lý **`BOOT`** trên bo mạch 2 giây (hoặc vào `Cài đặt Deck → Hiệu chỉnh cảm ứng`) rồi chạm lần lượt 4 góc màn hình. |
| **Màu màn hình bị âm bản / xoay ngược 180°** | Mở `Cài đặt Deck` ngay trên màn hình (hoặc tab `Màn hình` trong Studio) → bấm **`Đảo màu`** hoặc **`Xoay màn hình 180°`**. |
| **ESP32 không thấy mạng Wi-Fi** | ESP32 chỉ hỗ trợ sóng **2.4GHz**, hãy chọn tên mạng không có đuôi `_5G`. |
| **Điện thoại hoặc ESP32 Wi-Fi không kết nối được PC** | Kiểm tra PC & thiết bị dùng chung router/mạng LAN, và đã chuột phải chạy `allow_wifi_firewall.bat` bằng quyền **Administrator**. |

---

## Giấy phép & Liên hệ

Phát hành theo giấy phép **MIT License** — thoải mái sử dụng, tùy biến, fork và chia sẻ cho cộng đồng!

- **Website:** [tmeelab.com](https://tmeelab.com)
- **Email:** contact@tmeelab.com
