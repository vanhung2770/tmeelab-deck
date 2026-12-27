param(
    [string]$PortName = "AUTO",
    [int]$BaudRate = 115200
)

$ErrorActionPreference = 'SilentlyContinue'
[Console]::InputEncoding  = [System.Text.Encoding]::UTF8
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

Add-Type -TypeDefinition @"
using System;
using System.IO.Ports;
using System.Collections.Concurrent;
using System.Text;
using System.Threading;

public class TmeSerialBridge {
    private static ConcurrentQueue<string> txQueue = new ConcurrentQueue<string>();
    private static volatile bool stdinClosed = false;

    private static string JsonEscape(string s) {
        if (s == null) return "";
        return s.Replace("\\", "\\\\").Replace("\"", "\\\"").Replace("\r", "").Replace("\n", "");
    }

    public static void StartStdinReader() {
        Thread t = new Thread(() => {
            try {
                string line;
                while ((line = Console.In.ReadLine()) != null) {
                    txQueue.Enqueue(line);
                }
            } catch {}
            stdinClosed = true;
        });
        t.IsBackground = true;
        t.Start();
    }

    public static bool IsStdinClosed() {
        return stdinClosed;
    }

    public static void RunPort(string portName, int baud) {
        using (var sp = new SerialPort(portName, baud, Parity.None, 8, StopBits.One)) {
            sp.DtrEnable = false;
            sp.RtsEnable = false;
            sp.ReadTimeout = 50;
            sp.WriteTimeout = 300;
            sp.Encoding = Encoding.UTF8;
            sp.Open();

            Console.WriteLine("{\"bridge\":\"connected\",\"port\":\"" + JsonEscape(portName) + "\"}");
            Console.Out.Flush();

            var rxBuf = new StringBuilder();
            while (!stdinClosed && sp.IsOpen) {
                string outLine;
                while (txQueue.TryDequeue(out outLine)) {
                    sp.WriteLine(outLine);
                }

                if (sp.BytesToRead > 0) {
                    rxBuf.Append(sp.ReadExisting());
                    string cur = rxBuf.ToString();
                    int idx;
                    while ((idx = cur.IndexOf('\n')) >= 0) {
                        string msg = cur.Substring(0, idx).Trim();
                        cur = cur.Substring(idx + 1);
                        if (msg.Length > 0) {
                            Console.WriteLine("{\"bridge\":\"rx\",\"line\":\"" + JsonEscape(msg) + "\"}");
                            Console.Out.Flush();
                        }
                    }
                    rxBuf.Clear();
                    rxBuf.Append(cur);
                } else {
                    Thread.Sleep(15);
                }
            }
        }
    }
}
"@

function Find-EspPort([string]$preferred) {
    if ($preferred -and $preferred -ne "AUTO") {
        if ([System.IO.Ports.SerialPort]::GetPortNames() -contains $preferred) {
            return $preferred
        }
        return $null
    }
    $dev = Get-CimInstance Win32_PnPEntity | Where-Object { $_.Name -match 'CH340|CP210|USB.*Serial|Espressif|JTAG' -and $_.Name -match '\(COM\d+\)' } | Select-Object -First 1
    if ($dev -and $dev.Name -match '\((COM\d+)\)') {
        return $Matches[1]
    }
    $ports = [System.IO.Ports.SerialPort]::GetPortNames()
    if ($ports.Count -gt 0) { return $ports[0] }
    return $null
}

[TmeSerialBridge]::StartStdinReader()

while (-not [TmeSerialBridge]::IsStdinClosed()) {
    $target = Find-EspPort $PortName
    if (-not $target) {
        Start-Sleep -Milliseconds 1500
        continue
    }
    try {
        [TmeSerialBridge]::RunPort($target, $BaudRate)
    } catch {
        Write-Output ("{""bridge"":""disconnected"",""port"":""$target""}")
        [Console]::Out.Flush()
        Start-Sleep -Milliseconds 1500
    }
}
