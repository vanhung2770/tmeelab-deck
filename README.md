<div align="center">
  <img src="companion/brand/mascot_192.png" alt="TMEElab Deck Logo" width="110" style="border-radius: 24px;" />
  <h1>TMEElab. Deck</h1>
  <p><strong>Biến bo mạch ESP32-CYD (~150k) & Điện thoại/iPad thành Stream Deck không dây đa nền tảng (Windows · macOS · Linux)</strong></p>
  <p><em>Think · Make · Express · Everyday — Một dự án mã nguồn mở từ <a href="https://tmeelab.com">TMEElab</a></em></p>

  <p>
    <img src="companion/brand/badges/os.svg" alt="OS: Windows, macOS, Linux" />
    <img src="companion/brand/badges/hardware.svg" alt="Hardware: ESP32-CYD 2.8" />
    <img src="companion/brand/badges/backend.svg" alt="Backend: Zero-Dep Node.js" />
    <img src="companion/brand/badges/mobile.svg" alt="Mobile: PWA iOS & Android" />
    <img src="companion/brand/badges/license.svg" alt="License: MIT" />
  </p>
</div>

---

## Tổng quan sản phẩm

**TMEElab Deck** là hệ sinh thái Stream Deck DIY **3 trong 1** đa nền tảng (**Windows, macOS & Linux**), gọn nhẹ, hoàn toàn miễn phí và **không cần cài bất kỳ gói `npm` hay Electron nặng nề nào**:

1. **ESP32-CYD Touchscreen Deck**: Biến màn hình cảm ứng ESP32-2432S028R (`CYD2USB - ST7789`) thành bàn phím macro có giao diện tiếng Việt sắc nét, hoạt động cả qua **USB Serial** lẫn **Wi-Fi không dây** (tự tìm IP máy tính qua UDP).
2. **TMEElab Studio (PC/Mac/Linux App)**: Ứng dụng cấu hình kéo-thả trực quan chạy trong trình duyệt, tự quét toàn bộ ứng dụng cài sẵn trên máy, tự trích xuất icon ứng dụng (`.exe` / `.app` / `.desktop`), tải ảnh biểu tượng tùy chỉnh và đồng bộ thẳng xuống flash của ESP32 mà **không cần nạp lại code**.
3. **TMEElab Mobile Deck (PWA)**: Quét mã QR từ máy tính để biến bất kỳ chiếc **iPhone, Android hay iPad** nào thành Stream Deck màn hình lớn — tự thêm/sửa nút và tab **không giới hạn** ngay trên điện thoại!

---

## Tính năng nổi bật

### 1. Phần cứng ESP32-CYD (v5)
- **Giao diện tiếng Việt có dấu mượt mà**: Tích hợp font smooth anti-aliased VLW hiển thị sắc nét trên màn hình 320×240.
- **Màn hình chờ Standby & Thông báo sẵn sàng**:
  - Khi máy tính đang tắt hoặc đang khởi động: tự giảm sáng dịu mắt, hiển thị màn hình chờ **TMEElab** kèm trạng thái USB/Wi-Fi.
  - Ngay giây máy tính kết nối xong: bật sáng 100%, nháy đèn LED xanh lá trên mạch và hiện bảng **`PC ĐÃ SẴN SÀNG!`** rồi tự mở vào lưới nút.
- **Menu `Cài đặt Deck` ngay trên màn hình cảm ứng**:
  - **Tự quét Wi-Fi 2.4GHz & nhập mật khẩu bằng bàn phím cảm ứng QWERTY** trực tiếp trên ESP32 (không cần cắm cáp vào máy tính).
  - **Chuyển giao diện Sáng / Tối (Light / Dark Mode)** ngay trên mạch, lưu vĩnh viễn vào NVS.
  - **Xoay màn hình 180°**, **Đảo màu (Invert)**, **Hiệu chỉnh cảm ứng 4 góc**, và chỉnh thời gian **Tự ngủ (Auto-Sleep)**.
- **Kết nối kép USB + Wi-Fi thông minh (UDP Auto-Discovery)**:
  - Cắm dây USB là chạy tức thì (`COMx` / `/dev/cu.usbserial*` / `/dev/ttyUSB*`, độ trễ ~0ms).
  - Rút dây cắm sạc ngoài chạy qua Wi-Fi: tích hợp **UDP Auto-Discovery (cổng `8766`)** giúp ESP32 **tự dò ra đúng IP mới của máy tính** ngay cả khi router cấp IP động sau mỗi lần tắt/bật máy.
- **Đồng bộ 2 chiều & Tiện ích thực tế**:
  - Thanh trượt âm lượng đồng bộ 2 chiều với hệ điều hành (Windows CoreAudio / macOS AppleScript / Linux PipeWire·PulseAudio·ALSA).
  - Hiển thị **Đồng hồ + % CPU + % RAM** theo thời gian thực trên thanh tiêu đề.
  - Thanh **Action Toast** xác nhận lệnh (`✓ Mở Chrome`, `Đã tắt Mic!`) + nháy LED RGB tích hợp.
  - Nút **Tắt tiếng** & **Tắt Mic** tự động đổi sang **màu đỏ nổi bật** đồng bộ với trạng thái thật trên máy tính.
  - Hỗ trợ **thêm/xóa nút** (ô trống), **1–4 Tab tùy biến tên**, **ảnh biểu tượng PNG 32×32** lưu trong `LittleFS`, và **xác nhận 2 lần** cho các nút nguy hiểm (`Khóa PC`, `Tắt PC`).
  - **Tự động giảm sáng / tắt đèn nền** khi không dùng, cú chạm đầu tiên chỉ để đánh thức mà không bấm nhầm nút.

### 2. Ứng dụng cấu hình `TMEElab Studio` (Windows · macOS · Linux)
- **Zero-dependency Node.js**: Chỉ cần Node.js có sẵn, không cần `npm install`, khởi động cực nhanh (~2 giây).
- **Chỉnh sửa trực quan**: Kéo-thả đổi vị trí nút, thêm/xóa nút, đổi màu, chọn 24 icon vector có sẵn, tải ảnh tùy chỉnh (`PNG/JPG/WEBP/SVG`), đổi tên tab và bật/tắt Tab 4.
- **Tự động quét ứng dụng trên máy & trích xuất icon**:
  - **Windows:** Quét toàn bộ Start Menu, `.exe` và Microsoft Store / StartApps + trích xuất icon `.exe`.
  - **macOS:** Quét `/Applications`, `/System/Applications`, `~/Applications` + trích xuất icon `.icns` bằng `sips`.
  - **Linux:** Quét `/usr/share/applications/*.desktop` + `~/.local/share/applications/*.desktop` + lấy icon PNG hệ thống.
- **Đa dạng hành động**: Mở ứng dụng, mở URL / Settings, gửi tổ hợp phím tắt (Hotkey / Media Keys), lệnh hệ thống (Khóa / Ngủ / Tắt / Khởi động lại), điều khiển Loa / Mic.

### 3. Ứng dụng Điện thoại / Máy tính bảng (`TMEElab Mobile Deck PWA`)
- **Kết nối 2 giây qua mã QR offline** hiển thị sẵn trong tab `Điện thoại (App QR)` của TMEElab Studio.
- **Cài đặt chuẩn PWA** ra màn hình chính iPhone (Safari) & Android (Chrome) chạy full-screen như app thật.
- **Cuộn dọc không giới hạn số nút & tạo không giới hạn số Tab** (`Code`, `Học tập`, `Làm việc`, `3D Print`, `Giải trí`...).
- **Tự cài đặt & chỉnh sửa ngay trên điện thoại**: Thêm/xóa/di chuyển nút, tải ảnh từ thư viện điện thoại, chọn ứng dụng cài sẵn trên máy tính, đổi màu/icon/tab trực tiếp.
- **Thanh trạng thái máy tính cỡ lớn tùy biến**: Hiển thị đồng hồ, % CPU, % RAM (kèm thanh tải đổi màu) và nút tắt/bật Mic nhanh — tùy chỉnh kích thước (`Lớn` / `Gọn`) và bật/tắt từng thông số trong phần Cài đặt.

---

## Kiến trúc hệ thống

```mermaid
flowchart LR
    ESP["ESP32-CYD 2.8''<br/>(LovyanGFX + LittleFS + NVS)"]
    MOB["Điện thoại / iPad<br/>(Mobile Deck PWA)"]
    PC["Companion Server<br/>(Zero-Dep Node.js :8765 + UDP :8766)"]
    OS["Windows · macOS · Linux<br/>(Audio + Hotkeys + Apps + Telemetry)"]

    ESP <-->|"USB Serial (115200)<br/>hoặc Wi-Fi HTTP + UDP Discovery"| PC
    MOB <-->|"Wi-Fi LAN HTTP<br/>(QR Code /mobile)"| PC
    PC <-->|"Native OS Bridge"| OS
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

### Bước 1: Yêu cầu chung
- [Node.js](https://nodejs.org/) v18+ *(không cần `npm install`)*
- Nếu dùng kèm bo mạch **ESP32-CYD**: [Arduino IDE 2.x](https://www.arduino.cc/en/software) hoặc [Arduino CLI](https://arduino.github.io/arduino-cli/) *(nếu chỉ dùng Mobile Deck trên điện thoại thì bỏ qua Bước 2!)*

### Bước 2: Nạp firmware lên ESP32-CYD
1. Cài board **`esp32` (Espressif Systems)** và 2 thư viện: `LovyanGFX`, `ArduinoJson` (v7+).
2. Mở [`firmware/tme_deck/tme_deck.ino`](firmware/tme_deck/tme_deck.ino), chọn:
   - **Board:** `ESP32 Dev Module`
   - **Partition Scheme:** `Huge APP (3MB No OTA/1MB SPIFFS)`
   - **Port:** Cổng USB của ESP32 (`COMx` trên Windows, `/dev/cu.usbserial*` trên macOS, `/dev/ttyUSB0` trên Linux)
3. Hoặc nạp nhanh bằng `arduino-cli`:
   ```bash
   arduino-cli core install esp32:esp32
   arduino-cli lib install "LovyanGFX" "ArduinoJson"
   arduino-cli compile --fqbn esp32:esp32:esp32:PartitionScheme=huge_app firmware/tme_deck
   arduino-cli upload -p <PORT> --fqbn esp32:esp32:esp32:PartitionScheme=huge_app firmware/tme_deck
   ```

### Bước 3: Chạy TMEElab Studio theo hệ điều hành

#### Windows 10 / 11
1. Bấm đúp **[`companion/TMEElab Studio.bat`](companion/TMEElab%20Studio.bat)**.
2. Để dùng không dây (Wi-Fi ESP32 & Điện thoại): chuột phải [`companion/allow_wifi_firewall.bat`](companion/allow_wifi_firewall.bat) → **Run as administrator** *(1 lần duy nhất để mở TCP `8765` & UDP `8766`)*.
3. *(Tùy chọn)* Tự chạy ẩn khi bật máy: đặt shortcut của [`companion/start_background.vbs`](companion/start_background.vbs) (chạy qua `wscript.exe`) vào `shell:startup`.

#### macOS (MacBook / iMac)
1. Cấp quyền chạy 1 lần trong Terminal rồi bấm đúp **[`companion/TMEElab Studio.command`](companion/TMEElab%20Studio.command)**:
   ```bash
   chmod +x "companion/TMEElab Studio.command" companion/serial_bridge_unix.py
   ```
2. Để nút **Phím tắt (Hotkey)** và **Khóa màn hình** hoạt động trên macOS: vào **System Settings → Privacy & Security → Accessibility** và cấp quyền cho **Terminal** (hoặc Node).
3. *(Lưu ý USB)*: macOS 14+ đã tích hợp sẵn driver CH340; nếu kết nối USB cần `python3` có sẵn của macOS (chế độ Wi-Fi & Mobile Deck hoạt động không cần cáp USB).

#### Linux (Ubuntu / Debian / Arch / Fedora)
1. Chạy launcher:
   ```bash
   chmod +x companion/start_tmeelab.sh companion/serial_bridge_unix.py
   ./companion/start_tmeelab.sh
   ```
2. Công cụ hệ thống tùy chọn để đầy đủ phím tắt & media (tùy distro):
   - Âm lượng: dùng sẵn `wpctl` (PipeWire) / `pactl` (PulseAudio) / `amixer` (ALSA).
   - Phím tắt & Media: cài thêm `xdotool` và `playerctl` (ví dụ `sudo apt install xdotool playerctl`).
   - USB ESP32: thêm user vào nhóm `dialout` (`sudo usermod -aG dialout $USER`) rồi đăng nhập lại.
   - Firewall (`ufw`): `sudo ufw allow 8765/tcp && sudo ufw allow 8766/udp`.

### Bước 4: Kết nối không dây & Điện thoại
- **ESP32-CYD Wi-Fi:** Chạm **`Cài đặt`** ngay trên màn hình ESP32 → **`Kết nối Wi-Fi (2.4GHz)`** → chọn mạng & nhập mật khẩu bằng bàn phím cảm ứng (hoặc gửi từ tab `Không dây (Wi-Fi)` trong Studio). Rút cáp ra cắm sạc bất kỳ — mạch sẽ tự tìm máy tính qua UDP!
- **Điện thoại / iPad:** Trong Studio mở tab **`Điện thoại (App QR)`** → quét mã QR → chọn **Thêm vào màn hình chính**.

---

## Cấu trúc thư mục

```text
tmeelab-deck/
├── firmware/
│   └── tme_deck/
│       ├── tme_deck.ino            # Firmware chính ESP32-CYD (v5)
│       ├── lgfx_cyd2usb.h          # Cấu hình LovyanGFX cho CYD2USB (ST7789 + XPT2046)
│       ├── icons.h                 # 24 icon vector vẽ trực tiếp bằng LovyanGFX
│       ├── fonts_vn.h              # Font mượt anti-aliased VLW hỗ trợ đầy đủ tiếng Việt
│       └── tmeelab_logo.h          # Ảnh mascot thương hiệu TMEElab (PROGMEM JPEG)
├── companion/
│   ├── server.js                   # Server Node.js đa nền tảng (HTTP :8765 + UDP :8766)
│   ├── platform_helper.js          # Native OS bridge cho macOS & Linux (0 gói npm ngoài)
│   ├── dashboard.html              # Giao diện TMEElab Studio trên máy tính
│   ├── mobile.html                 # Ứng dụng Mobile Deck PWA (tùy chỉnh & cuộn vô hạn)
│   ├── qrcode.js                   # Bộ sinh mã QR thuần JS chạy 100% offline
│   ├── win_helper.ps1              # Native OS bridge cho Windows (CoreAudio + Win32)
│   ├── serial_bridge.ps1           # Bridge USB Serial tự kết nối lại cho Windows
│   ├── serial_bridge_unix.py       # Bridge USB Serial stdlib Python cho macOS & Linux
│   ├── scan_apps.ps1               # Quét ứng dụng Windows Desktop & Store
│   ├── extract_icon.ps1            # Trích xuất icon PNG từ file .exe (Windows)
│   ├── config.example.json         # File cấu hình nút mặc định mẫu
│   ├── TMEElab Studio.bat          # Launcher 1 chạm cho Windows
│   ├── start_background.vbs        # Chạy ngầm ẩn cửa sổ CMD (Windows Startup)
│   ├── allow_wifi_firewall.bat     # Mở cổng TCP 8765 + UDP 8766 trên Windows Firewall
│   ├── TMEElab Studio.command      # Launcher 1 chạm cho macOS
│   ├── start_tmeelab.sh            # Launcher 1 chạm cho Linux
│   └── brand/                      # Logo, favicon, icon PWA 192×192 & SVG badges
├── .gitignore
├── LICENSE
└── README.md
```

---

## Khắc phục sự cố nhanh (FAQ)

| Vấn đề | Cách xử lý |
|---|---|
| **Chạm màn hình ESP32 bị lệch / ngược chiều** | Giữ nút vật lý **`BOOT`** trên mạch 2 giây (hoặc vào `Cài đặt Deck → Hiệu chỉnh cảm ứng`) rồi chạm lần lượt 4 góc màn hình. |
| **Màu màn hình bị âm bản / xoay ngược 180°** | Mở `Cài đặt Deck` trên màn hình (hoặc tab `Màn hình` trong Studio) → bấm **`Đảo màu`** hoặc **`Xoay màn hình 180°`**. |
| **ESP32 không thấy mạng Wi-Fi** | ESP32 chỉ hỗ trợ sóng **2.4GHz**, hãy chọn tên mạng không có đuôi `_5G`. |
| **Điện thoại hoặc ESP32 Wi-Fi không kết nối được máy tính** | Kiểm tra thiết bị dùng chung mạng LAN/Wi-Fi và đã mở cổng Firewall **TCP `8765`** & **UDP `8766`**. |

---

## Giấy phép & Liên hệ

Phát hành theo giấy phép **MIT License** — thoải mái sử dụng, tùy biến, fork và chia sẻ cho cộng đồng!

- **Website:** [tmeelab.com](https://tmeelab.com)
- **Email:** contact@tmeelab.com
