@echo off
echo Opening Windows Firewall TCP 8765 + UDP 8766 (Private network) for TMEElab Deck Wi-Fi...
netsh advfirewall firewall delete rule name="TME DECK Studio (TCP 8765)" >nul 2>&1
netsh advfirewall firewall delete rule name="TMEElab Deck (TCP 8765)" >nul 2>&1
netsh advfirewall firewall delete rule name="TMEElab Deck Auto-Discovery (UDP 8766)" >nul 2>&1
netsh advfirewall firewall add rule name="TMEElab Deck (TCP 8765)" dir=in action=allow protocol=TCP localport=8765 profile=private
netsh advfirewall firewall add rule name="TMEElab Deck Auto-Discovery (UDP 8766)" dir=in action=allow protocol=UDP localport=8766 profile=private
if %errorlevel%==0 (
    echo [OK] Da mo cong TCP 8765 va UDP 8766 thanh cong! ESP32 se tu tim PC qua Wi-Fi!
) else (
    echo [!] Hay chuot phai vao file nay va chon "Run as administrator"!
)
pause
