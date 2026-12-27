$ErrorActionPreference = 'SilentlyContinue'
[Console]::InputEncoding  = [System.Text.Encoding]::UTF8
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

Add-Type -TypeDefinition @"
using System;
using System.Runtime.InteropServices;

public static class TmeWinApi {
    [DllImport("user32.dll")]
    public static extern void keybd_event(byte bVk, byte bScan, uint dwFlags, UIntPtr dwExtraInfo);

    [DllImport("user32.dll")]
    public static extern bool LockWorkStation();

    [DllImport("powrprof.dll", SetLastError = true)]
    public static extern bool SetSuspendState(bool hibernate, bool forceCritical, bool disableWakeEvent);

    [DllImport("kernel32.dll", SetLastError = true)]
    private static extern bool GetSystemTimes(out long idleTime, out long kernelTime, out long userTime);

    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Auto)]
    private class MEMORYSTATUSEX {
        public uint dwLength = (uint)Marshal.SizeOf(typeof(MEMORYSTATUSEX));
        public uint dwMemoryLoad;
        public ulong ullTotalPhys;
        public ulong ullAvailPhys;
        public ulong ullTotalPageFile;
        public ulong ullAvailPageFile;
        public ulong ullTotalVirtual;
        public ulong ullAvailVirtual;
        public ulong ullAvailExtendedVirtual;
    }

    [DllImport("kernel32.dll", CharSet = CharSet.Auto, SetLastError = true)]
    private static extern bool GlobalMemoryStatusEx([In, Out] MEMORYSTATUSEX lpBuffer);

    private static long prevIdle = 0, prevKernel = 0, prevUser = 0;
    private static bool hasPrevCpu = false;

    public static int GetCpuPercent() {
        long idle, kernel, user;
        if (!GetSystemTimes(out idle, out kernel, out user)) return 0;
        if (!hasPrevCpu) {
            prevIdle = idle; prevKernel = kernel; prevUser = user;
            hasPrevCpu = true;
            return 0;
        }
        long dIdle = idle - prevIdle;
        long dKernel = kernel - prevKernel;
        long dUser = user - prevUser;
        prevIdle = idle; prevKernel = kernel; prevUser = user;
        long total = dKernel + dUser;
        if (total <= 0) return 0;
        int pct = (int)Math.Round((total - dIdle) * 100.0 / total);
        return Math.Max(0, Math.Min(100, pct));
    }

    public static int GetRamPercent() {
        var mem = new MEMORYSTATUSEX();
        if (!GlobalMemoryStatusEx(mem)) return 0;
        return (int)mem.dwMemoryLoad;
    }

    private const uint KEYEVENTF_KEYUP = 0x0002;

    public static void SendCombo(byte[] keys) {
        foreach (byte k in keys) {
            keybd_event(k, 0, 0, UIntPtr.Zero);
        }
        System.Threading.Thread.Sleep(25);
        for (int i = keys.Length - 1; i >= 0; i--) {
            keybd_event(keys[i], 0, KEYEVENTF_KEYUP, UIntPtr.Zero);
        }
    }

    [ComImport]
    [Guid("BCDE0395-E52F-467C-8E3D-C4579291692E")]
    private class MMDeviceEnumeratorComObject { }

    [Guid("A95664D2-9614-4F35-A746-DE8DB63617E6"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    private interface IMMDeviceEnumerator {
        int NotImpl1();
        [PreserveSig]
        int GetDefaultAudioEndpoint(int dataFlow, int role, out IMMDevice ppDevice);
    }

    [Guid("D666063F-1587-4E43-81F1-B948E807363F"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    private interface IMMDevice {
        [PreserveSig]
        int Activate(ref Guid iid, int dwClsCtx, IntPtr pActivationParams, [MarshalAs(UnmanagedType.IUnknown)] out object ppInterface);
    }

    [Guid("5CDF2C82-841E-4546-9722-0CF74078229A"), InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]
    private interface IAudioEndpointVolume {
        int RegisterControlChangeNotify(IntPtr pNotify);
        int UnregisterControlChangeNotify(IntPtr pNotify);
        int GetChannelCount(out int pnChannelCount);
        int SetMasterVolumeLevel(float fLevelDB, Guid pguidEventContext);
        int SetMasterVolumeLevelScalar(float fLevel, Guid pguidEventContext);
        int GetMasterVolumeLevel(out float pfLevelDB);
        int GetMasterVolumeLevelScalar(out float pfLevel);
        int SetChannelVolumeLevel(uint nChannel, float fLevelDB, Guid pguidEventContext);
        int SetChannelVolumeLevelScalar(uint nChannel, float fLevel, Guid pguidEventContext);
        int GetChannelVolumeLevel(uint nChannel, out float pfLevelDB);
        int GetChannelVolumeLevelScalar(uint nChannel, out float pfLevel);
        int SetMute([MarshalAs(UnmanagedType.Bool)] bool bMute, Guid pguidEventContext);
        int GetMute([MarshalAs(UnmanagedType.Bool)] out bool pbMute);
    }

    private static IAudioEndpointVolume GetEndpoint(int dataFlow) {
        var enumerator = (IMMDeviceEnumerator)(new MMDeviceEnumeratorComObject());
        IMMDevice device;
        int hr = enumerator.GetDefaultAudioEndpoint(dataFlow, 1, out device);
        if (hr != 0 || device == null) return null;
        Guid iid = typeof(IAudioEndpointVolume).GUID;
        object ep;
        hr = device.Activate(ref iid, 23, IntPtr.Zero, out ep);
        if (hr != 0 || ep == null) return null;
        return (IAudioEndpointVolume)ep;
    }

    public static int GetVolume() {
        var ep = GetEndpoint(0);
        if (ep == null) return 50;
        float level;
        ep.GetMasterVolumeLevelScalar(out level);
        return (int)Math.Round(level * 100.0f);
    }

    public static bool GetMute() {
        var ep = GetEndpoint(0);
        if (ep == null) return false;
        bool m;
        ep.GetMute(out m);
        return m;
    }

    public static bool GetMicMute() {
        var ep = GetEndpoint(1);
        if (ep == null) return false;
        bool m;
        ep.GetMute(out m);
        return m;
    }

    public static void SetVolume(int pct) {
        var ep = GetEndpoint(0);
        if (ep == null) return;
        float scalar = Math.Max(0.0f, Math.Min(1.0f, pct / 100.0f));
        ep.SetMasterVolumeLevelScalar(scalar, Guid.Empty);
        if (pct > 0) ep.SetMute(false, Guid.Empty);
    }

    public static bool ToggleMute() {
        var ep = GetEndpoint(0);
        if (ep == null) return false;
        bool m;
        ep.GetMute(out m);
        ep.SetMute(!m, Guid.Empty);
        return !m;
    }

    public static bool ToggleMicMute() {
        var ep = GetEndpoint(1);
        if (ep == null) return false;
        bool m;
        ep.GetMute(out m);
        ep.SetMute(!m, Guid.Empty);
        return !m;
    }
}
"@

$VK = @{
    'LWIN'             = 0x5B; 'WIN' = 0x5B
    'LSHIFT'           = 0xA0; 'SHIFT' = 0xA0
    'LCONTROL'         = 0xA2; 'CTRL' = 0xA2
    'LMENU'            = 0xA4; 'ALT' = 0xA4
    'TAB'              = 0x09; 'ENTER' = 0x0D; 'ESC' = 0x1B; 'SPACE' = 0x20
    'MEDIA_NEXT'       = 0xB0; 'MEDIA_PREV' = 0xB1; 'MEDIA_PLAY_PAUSE' = 0xB3
    'OEM_2'            = 0xBF; 'OEM_3' = 0xC0
    'F1'  = 0x70; 'F2'  = 0x71; 'F3'  = 0x72; 'F4'  = 0x73
    'F5'  = 0x74; 'F6'  = 0x75; 'F7'  = 0x76; 'F8'  = 0x77
    'F9'  = 0x78; 'F10' = 0x79; 'F11' = 0x7A; 'F12' = 0x7B
}

function Launch-App([string]$target) {
    if ($target.StartsWith('appfolder:')) {
        $appId = $target.Substring(10)
        Start-Process 'explorer.exe' -ArgumentList "shell:AppsFolder\$appId"
        return
    }
    switch ($target.ToLower()) {
        'chrome' {
            $paths = @(
                "$env:ProgramFiles\Google\Chrome\Application\chrome.exe",
                "${env:ProgramFiles(x86)}\Google\Chrome\Application\chrome.exe",
                "$env:LOCALAPPDATA\Google\Chrome\Application\chrome.exe"
            )
            foreach ($p in $paths) { if (Test-Path $p) { Start-Process $p; return } }
            Start-Process 'chrome'
        }
        'vscode' {
            $paths = @(
                "$env:LOCALAPPDATA\Programs\Microsoft VS Code\Code.exe",
                "$env:ProgramFiles\Microsoft VS Code\Code.exe"
            )
            foreach ($p in $paths) { if (Test-Path $p) { Start-Process $p; return } }
            Start-Process 'code'
        }
        'terminal' {
            if (Get-Command wt.exe -ErrorAction SilentlyContinue) { Start-Process 'wt.exe' }
            else { Start-Process 'powershell.exe' }
        }
        'discord' {
            $upd = "$env:LOCALAPPDATA\Discord\Update.exe"
            if (Test-Path $upd) { Start-Process $upd -ArgumentList '--processStart Discord.exe' }
            else { Start-Process 'discord:' }
        }
        'obs' {
            $p = "$env:ProgramFiles\obs-studio\bin\64bit\obs64.exe"
            if (Test-Path $p) { Start-Process $p -WorkingDirectory (Split-Path $p) }
            else { Start-Process 'obs64.exe' }
        }
        default {
            Start-Process $target
        }
    }
}

# Warm up CPU baseline
[void][TmeWinApi]::GetCpuPercent()

Write-Output '{"ready":true}'
[Console]::Out.Flush()

while ($true) {
    $line = [Console]::In.ReadLine()
    if ($null -eq $line) { break }
    $line = $line.Trim()
    if ($line.Length -eq 0) { continue }

    try {
        $req = $line | ConvertFrom-Json
        $op = $req.op
        $res = @{ ok = $true; op = $op }

        switch ($op) {
            'get_telemetry' {
                $res.volume   = [TmeWinApi]::GetVolume()
                $res.muted    = [TmeWinApi]::GetMute()
                $res.micMuted = [TmeWinApi]::GetMicMute()
                $res.cpu      = [TmeWinApi]::GetCpuPercent()
                $res.ram      = [TmeWinApi]::GetRamPercent()
            }
            'set_volume' {
                [TmeWinApi]::SetVolume([int]$req.value)
                $res.volume   = [TmeWinApi]::GetVolume()
                $res.muted    = [TmeWinApi]::GetMute()
                $res.micMuted = [TmeWinApi]::GetMicMute()
            }
            'toggle_mute' {
                $res.muted    = [TmeWinApi]::ToggleMute()
                $res.volume   = [TmeWinApi]::GetVolume()
                $res.micMuted = [TmeWinApi]::GetMicMute()
            }
            'toggle_mic' {
                $res.micMuted = [TmeWinApi]::ToggleMicMute()
                $res.volume   = [TmeWinApi]::GetVolume()
                $res.muted    = [TmeWinApi]::GetMute()
            }
            'hotkey' {
                $bytes = New-Object byte[] $req.keys.Count
                for ($i = 0; $i -lt $req.keys.Count; $i++) {
                    $kName = ([string]$req.keys[$i]).ToUpper().Trim()
                    if ($VK.ContainsKey($kName)) {
                        $bytes[$i] = [byte]$VK[$kName]
                    } elseif ($kName.Length -eq 1) {
                        $bytes[$i] = [byte][char]$kName
                    }
                }
                [TmeWinApi]::SendCombo($bytes)
            }
            'app' {
                Launch-App ([string]$req.target)
            }
            'url' {
                Start-Process ([string]$req.target)
            }
            'system' {
                switch ($req.cmd) {
                    'lock'     { [void][TmeWinApi]::LockWorkStation() }
                    'shutdown' { Start-Process 'shutdown.exe' -ArgumentList '/s /t 3' -NoNewWindow }
                    'restart'  { Start-Process 'shutdown.exe' -ArgumentList '/r /t 3' -NoNewWindow }
                    'sleep'    { [void][TmeWinApi]::SetSuspendState($false, $false, $false) }
                }
            }
        }
        Write-Output ($res | ConvertTo-Json -Compress)
        [Console]::Out.Flush()
    } catch {
        $err = @{ ok = $false; error = $_.Exception.Message } | ConvertTo-Json -Compress
        Write-Output $err
        [Console]::Out.Flush()
    }
}
