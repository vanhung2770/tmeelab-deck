const http = require('http');
const dgram = require('dgram');
const fs = require('fs');
const path = require('path');
const os = require('os');
const crypto = require('crypto');
const { spawn, execFile } = require('child_process');
const IS_WIN = process.platform === 'win32';
const unixHelper = IS_WIN ? null : require('./platform_helper');

const DIR = __dirname;
const CONFIG_PATH = path.join(DIR, 'config.json');
const EXAMPLE_CONFIG_PATH = path.join(DIR, 'config.example.json');
const MOBILE_CONFIG_PATH = path.join(DIR, 'mobile_config.json');
const DASHBOARD_PATH = path.join(DIR, 'dashboard.html');
const MOBILE_PATH = path.join(DIR, 'mobile.html');
const QRCODE_PATH = path.join(DIR, 'qrcode.js');
const ICONS_DIR = path.join(DIR, 'icons');
const BRAND_DIR = path.join(DIR, 'brand');
const UDP_PORT = 8766;

if (!fs.existsSync(ICONS_DIR)) fs.mkdirSync(ICONS_DIR, { recursive: true });

function iconFilePath(tab, idx) {
  return path.join(ICONS_DIR, `ic_${tab}_${idx}.png`);
}

function hashBuffer(buf) {
  const h = crypto.createHash('md5').update(buf).digest();
  return h.readUInt32LE(0);
}

function computeToggleKind(btn) {
  if (!btn || !btn.action || btn.action.type !== 'audio') return 0;
  if (btn.action.cmd === 'toggle_mute') return 1;
  if (btn.action.cmd === 'toggle_mic') return 2;
  return 0;
}

function makeDefaultTab4() {
  return {
    name: '3D Print',
    buttons: [
      { enabled: true,  label: 'TMEElab',   color: '#0EA5E9', icon: 1, confirm: false, hasImg: false, imgHash: 0, action: { type: 'url', target: 'https://tmeelab.com' } },
      { enabled: true,  label: 'Canva',     color: '#6E4F6E', icon: 2, confirm: false, hasImg: false, imgHash: 0, action: { type: 'url', target: 'https://www.canva.com' } },
      { enabled: true,  label: 'Thư mục',   color: '#9A7B36', icon: 4, confirm: false, hasImg: false, imgHash: 0, action: { type: 'app', target: 'explorer.exe' } },
      { enabled: true,  label: 'Chụp ảnh',  color: '#3E649E', icon: 2, confirm: false, hasImg: false, imgHash: 0, action: { type: 'hotkey', keys: ['LWIN', 'LSHIFT', 'S'] } },
      { enabled: false, label: '', color: '#1E2837', icon: 0, confirm: false, hasImg: false, imgHash: 0, action: { type: 'app', target: '' } },
      { enabled: false, label: '', color: '#1E2837', icon: 0, confirm: false, hasImg: false, imgHash: 0, action: { type: 'app', target: '' } },
      { enabled: false, label: '', color: '#1E2837', icon: 0, confirm: false, hasImg: false, imgHash: 0, action: { type: 'app', target: '' } },
      { enabled: false, label: '', color: '#1E2837', icon: 0, confirm: false, hasImg: false, imgHash: 0, action: { type: 'app', target: '' } }
    ]
  };
}

function normalizeConfig(cfg) {
  if (!cfg || !Array.isArray(cfg.tabs)) {
    return { port: 8765, serialPort: 'AUTO', layoutVer: 1, tabCount: 3, sleepMin: 3, sleepOff: false, tabs: [] };
  }
  while (cfg.tabs.length < 4) {
    cfg.tabs.push(makeDefaultTab4());
  }
  if (typeof cfg.tabCount !== 'number') cfg.tabCount = 3;
  cfg.tabCount = Math.max(1, Math.min(4, cfg.tabCount));
  if (typeof cfg.sleepMin !== 'number') cfg.sleepMin = 3;
  if (typeof cfg.sleepOff !== 'boolean') cfg.sleepOff = false;
  if (typeof cfg.themeLight !== 'boolean') cfg.themeLight = false;

  for (let t = 0; t < cfg.tabs.length; t++) {
    const btns = cfg.tabs[t].buttons || [];
    for (let i = 0; i < btns.length; i++) {
      if (typeof btns[i].enabled !== 'boolean') btns[i].enabled = true;
      if (typeof btns[i].hasImg !== 'boolean') btns[i].hasImg = false;
      if (typeof btns[i].imgHash !== 'number') btns[i].imgHash = 0;
    }
  }
  return cfg;
}

function loadConfig() {
  try {
    if (!fs.existsSync(CONFIG_PATH) && fs.existsSync(EXAMPLE_CONFIG_PATH)) {
      fs.copyFileSync(EXAMPLE_CONFIG_PATH, CONFIG_PATH);
    }
    return normalizeConfig(JSON.parse(fs.readFileSync(CONFIG_PATH, 'utf8')));
  } catch (e) {
    console.error('[Config] Failed to load config.json:', e.message);
    return normalizeConfig({});
  }
}

function saveConfig(cfg) {
  fs.writeFileSync(CONFIG_PATH, JSON.stringify(cfg, null, 2), 'utf8');
}

function defaultMobilePrefs() {
  return {
    themeLight: false,
    showStatus: true,
    statusSize: 'large', // 'large' | 'compact'
    showClock: true,
    showCpu: true,
    showRam: true,
    showMic: true,
    columns: 0 // 0 = auto (3 portrait / 4 landscape)
  };
}

function buildMobileFromEspConfig(espCfg) {
  const srcTabs = (espCfg && Array.isArray(espCfg.tabs)) ? espCfg.tabs.slice(0, espCfg.tabCount || 3) : [];
  const tabs = srcTabs.map((t, ti) => ({
    name: t.name || `Tab ${ti + 1}`,
    buttons: (t.buttons || [])
      .filter((b) => b && b.enabled !== false)
      .map((b, bi) => {
        const copy = {
          label: b.label || 'Nút',
          color: b.color || '#3E649E',
          icon: Number(b.icon) || 0,
          confirm: !!b.confirm,
          action: b.action ? JSON.parse(JSON.stringify(b.action)) : { type: 'app', target: '' }
        };
        if (b.rawImg) copy.imgUrl = null, copy.rawImg = b.rawImg;
        else if (b.hasImg && fs.existsSync(iconFilePath(ti, bi))) {
          copy.imgUrl = `/api/icon/${ti}/${bi}.png?v=${b.imgHash || 1}`;
        }
        return copy;
      })
  }));
  return {
    version: 1,
    uiPrefs: defaultMobilePrefs(),
    tabs: tabs.length > 0 ? tabs : [{ name: 'Home', buttons: [] }]
  };
}

function loadMobileConfig() {
  try {
    if (fs.existsSync(MOBILE_CONFIG_PATH)) {
      const parsed = JSON.parse(fs.readFileSync(MOBILE_CONFIG_PATH, 'utf8'));
      parsed.uiPrefs = Object.assign(defaultMobilePrefs(), parsed.uiPrefs || {});
      if (!Array.isArray(parsed.tabs) || parsed.tabs.length === 0) {
        parsed.tabs = [{ name: 'Home', buttons: [] }];
      }
      return parsed;
    }
  } catch (e) {
    console.error('[MobileConfig] Load error:', e.message);
  }
  const init = buildMobileFromEspConfig(config);
  saveMobileConfig(init);
  return init;
}

function saveMobileConfig(mcfg) {
  fs.writeFileSync(MOBILE_CONFIG_PATH, JSON.stringify(mcfg, null, 2), 'utf8');
}

let config = loadConfig();
let mobileConfig = loadMobileConfig();
const PORT = config.port || 8765;

function getTimeHHMM() {
  const now = new Date();
  return String(now.getHours()).padStart(2, '0') + ':' + String(now.getMinutes()).padStart(2, '0');
}

const state = {
  volume: 55,
  muted: false,
  micMuted: false,
  cpu: 0,
  ram: 0,
  time: getTimeHHMM(),
  usbConnected: false,
  usbPort: null,
  wifiClientSeenMs: 0,
  espInfo: {
    device: null,
    wifi: false,
    ip: '',
    ssid: '',
    host: '',
    port: PORT,
    rot: 1,
    inv: false,
    sleepMin: config.sleepMin,
    sleepOff: config.sleepOff,
    layoutVer: 0
  },
  logs: []
};

function addLog(source, msg) {
  const ts = new Date().toLocaleTimeString('vi-VN', { hour12: false });
  const entry = `[${ts}] [${source}] ${msg}`;
  console.log(entry);
  state.logs.unshift(entry);
  if (state.logs.length > 60) state.logs.pop();
}

function getLocalIPv4() {
  const nets = os.networkInterfaces();
  const candidates = [];
  for (const name of Object.keys(nets)) {
    const isVirtualName = /vethernet|wsl|hyper-v|docker|virtual|vmware|vbox|loopback|tailscale|zerotier|bluetooth/i.test(name);
    for (const net of nets[name]) {
      if (net.family === 'IPv4' && !net.internal) {
        const mac = (net.mac || '').toLowerCase();
        const isVirtualMac = mac.startsWith('0a:00:27') || mac.startsWith('00:15:5d') || mac.startsWith('00:50:56') || mac.startsWith('00:0c:29');
        const isLinkLocal = net.address.startsWith('169.254.');
        let score = 10;
        if (isVirtualName || isVirtualMac || isLinkLocal) score -= 20;
        if (/^(ethernet|wi-fi|wlan)$/i.test(name.trim())) score += 5;
        else if (/wi-fi|wlan|ethernet/i.test(name) && !isVirtualName) score += 3;
        if (net.address.startsWith('192.168.') && !net.address.startsWith('192.168.56.')) score += 4;
        else if (net.address.startsWith('10.')) score += 2;
        candidates.push({ ip: net.address, score, name });
      }
    }
  }
  candidates.sort((a, b) => b.score - a.score);
  return candidates.length > 0 ? candidates[0].ip : '127.0.0.1';
}

// ============================================================================
// UDP Auto-Discovery Server (port 8766) -> ESP32 finds PC even after DHCP IP change!
// ============================================================================
let udpServer = null;

function startUdpDiscovery() {
  udpServer = dgram.createSocket({ type: 'udp4', reuseAddr: true });

  udpServer.on('message', (msg, rinfo) => {
    const text = msg.toString('utf8').trim();
    if (text === 'TMEELAB_DISCOVER') {
      const reply = Buffer.from(`TMEELAB_HERE|${PORT}`);
      udpServer.send(reply, rinfo.port, rinfo.address, () => {});
      addLog('UDP', `ESP32 (${rinfo.address}) vừa dò tìm PC -> đã trả lời ${getLocalIPv4()}:${PORT}`);
    }
  });

  udpServer.on('error', (err) => {
    addLog('UDP', `UDP discovery note: ${err.message}`);
  });

  udpServer.bind(UDP_PORT, () => {
    try {
      udpServer.setBroadcast(true);
      broadcastPcPresence();
      addLog('UDP', `UDP Auto-Discovery sẵn sàng trên cổng ${UDP_PORT}`);
    } catch (e) {}
  });
}

function broadcastPcPresence() {
  if (!udpServer) return;
  try {
    const pkt = Buffer.from(`TMEELAB_PC|${PORT}`);
    udpServer.send(pkt, UDP_PORT, '255.255.255.255', () => {});
  } catch (e) {}
}

// ============================================================================
// Lazy Installed Windows Apps Scanner & Icon Extractor (Fast Boot!)
// ============================================================================
let cachedApps = null;
let scanningApps = null;

function scanInstalledApps(force = false) {
  if (!force && cachedApps) return Promise.resolve(cachedApps);
  if (scanningApps) return scanningApps;

  if (!IS_WIN) {
    scanningApps = unixHelper.scanApps().then((apps) => {
      scanningApps = null;
      cachedApps = apps || [];
      addLog('APPS', `Đã quét thấy ${cachedApps.length} ứng dụng cài sẵn trên máy (${process.platform})`);
      return cachedApps;
    }).catch(() => { scanningApps = null; return cachedApps || []; });
    return scanningApps;
  }

  scanningApps = new Promise((resolve) => {
    execFile('powershell.exe', [
      '-NoProfile', '-ExecutionPolicy', 'Bypass', '-WindowStyle', 'Hidden',
      '-File', path.join(DIR, 'scan_apps.ps1')
    ], { maxBuffer: 4 * 1024 * 1024, windowsHide: true }, (err, stdout) => {
      scanningApps = null;
      if (err) {
        addLog('APPS', 'Quét ứng dụng lỗi: ' + err.message);
        return resolve(cachedApps || []);
      }
      try {
        const parsed = JSON.parse((stdout || '[]').trim());
        cachedApps = Array.isArray(parsed) ? parsed : [parsed];
        addLog('APPS', `Đã quét thấy ${cachedApps.length} ứng dụng cài sẵn trên máy`);
        resolve(cachedApps);
      } catch (e) {
        resolve(cachedApps || []);
      }
    });
  });
  return scanningApps;
}

function extractAppIcon(exePath) {
  if (!IS_WIN) return unixHelper.extractIcon(exePath);
  return new Promise((resolve) => {
    if (!exePath) return resolve({ ok: false, error: 'Không có đường dẫn .exe' });
    execFile('powershell.exe', [
      '-NoProfile', '-ExecutionPolicy', 'Bypass', '-WindowStyle', 'Hidden',
      '-File', path.join(DIR, 'extract_icon.ps1'),
      '-ExePath', exePath
    ], { maxBuffer: 1024 * 1024, windowsHide: true }, (err, stdout) => {
      if (err) return resolve({ ok: false, error: err.message });
      try {
        resolve(JSON.parse((stdout || '{}').trim()));
      } catch (e) {
        resolve({ ok: false, error: 'Parse error' });
      }
    });
  });
}

// ============================================================================
// Persistent Windows Helper
// ============================================================================
let winHelper = null;
let winReady = false;
const winQueue = [];
let winBusy = false;

function startWinHelper() {
  if (!IS_WIN) {
    winReady = true;
    addLog('OS', `Cross-platform helper sẵn sàng (${process.platform})`);
    return;
  }
  winHelper = spawn('powershell.exe', [
    '-NoProfile', '-ExecutionPolicy', 'Bypass', '-WindowStyle', 'Hidden', '-File', path.join(DIR, 'win_helper.ps1')
  ], { stdio: ['pipe', 'pipe', 'pipe'], windowsHide: true });

  let buf = '';
  winHelper.stdout.on('data', (chunk) => {
    buf += chunk.toString('utf8');
    let nl;
    while ((nl = buf.indexOf('\n')) !== -1) {
      const line = buf.slice(0, nl).trim();
      buf = buf.slice(nl + 1);
      if (!line) continue;
      try {
        const msg = JSON.parse(line);
        if (msg.ready) {
          winReady = true;
          addLog('WIN', 'Windows helper sẵn sàng (CoreAudio + CPU/RAM + Hotkeys)');
          pumpWinQueue();
          continue;
        }
        const cur = winQueue.shift();
        winBusy = false;
        if (cur && cur.resolve) cur.resolve(msg);
        pumpWinQueue();
      } catch (e) {}
    }
  });

  winHelper.on('exit', () => {
    winReady = false;
    winBusy = false;
    setTimeout(startWinHelper, 2000);
  });
}

function pumpWinQueue() {
  if (!winReady || winBusy || winQueue.length === 0) return;
  winBusy = true;
  const item = winQueue[0];
  try {
    winHelper.stdin.write(JSON.stringify(item.payload) + '\n');
  } catch (e) {
    winQueue.shift();
    winBusy = false;
    if (item.resolve) item.resolve({ ok: false, error: e.message });
    pumpWinQueue();
  }
}

function callWin(payload) {
  if (!IS_WIN) return unixHelper.callOs(payload);
  return new Promise((resolve) => {
    winQueue.push({ payload, resolve });
    pumpWinQueue();
  });
}

// ============================================================================
// Persistent Serial Bridge & Sync Queue
// ============================================================================
let serialProc = null;
let syncInProgress = false;

function sendToEspSerial(obj) {
  if (!serialProc || !state.usbConnected) return false;
  try {
    serialProc.stdin.write(JSON.stringify(obj) + '\n');
    return true;
  } catch (e) {
    return false;
  }
}

function buildStatePacket() {
  return {
    cmd: 'state',
    volume: state.volume,
    muted: state.muted,
    micMuted: state.micMuted,
    cpu: state.cpu,
    ram: state.ram,
    time: getTimeHHMM()
  };
}

function sleep(ms) { return new Promise((r) => setTimeout(r, ms)); }

async function pushLayoutToEspSerial() {
  if (!state.usbConnected || !Array.isArray(config.tabs)) return false;
  if (syncInProgress) return true;
  syncInProgress = true;
  try {
    // Sync tab count & custom tab names first
    sendToEspSerial({
      cmd: 'set_tabs',
      tabCount: config.tabCount || 3,
      names: config.tabs.slice(0, 4).map((t) => t.name || 'Tab')
    });
    await sleep(25);

    let imgCount = 0;
    for (let t = 0; t < Math.min(4, config.tabs.length); t++) {
      const btns = config.tabs[t].buttons || [];
      for (let i = 0; i < Math.min(8, btns.length); i++) {
        const b = btns[i];
        const enabled = b.enabled !== false;
        const pngPath = iconFilePath(t, i);
        const hasPng = enabled && !!b.hasImg && fs.existsSync(pngPath);

        sendToEspSerial({
          cmd: 'set_btn',
          tab: t,
          idx: i,
          enabled,
          label: b.label || '',
          color: b.color || '#3E649E',
          icon: Number(b.icon) || 0,
          confirm: !!b.confirm,
          toggleKind: computeToggleKind(b),
          hasImg: hasPng
        });
        await sleep(20);

        if (hasPng) {
          const buf = fs.readFileSync(pngPath);
          const b64 = buf.toString('base64');
          sendToEspSerial({ cmd: 'img_begin', tab: t, idx: i });
          await sleep(16);
          const CHUNK = 180;
          for (let pos = 0; pos < b64.length; pos += CHUNK) {
            sendToEspSerial({ cmd: 'img_chunk', d: b64.slice(pos, pos + CHUNK) });
            await sleep(16);
          }
          sendToEspSerial({ cmd: 'img_end', tab: t, idx: i, hash: b.imgHash || hashBuffer(buf) });
          await sleep(24);
          imgCount++;
        }
      }
    }
    sendToEspSerial({ cmd: 'save_layout', ver: config.layoutVer || 1 });
    addLog('SYNC', `Đã đồng bộ bố cục v${config.layoutVer || 1} (${config.tabCount} tab, ${imgCount} ảnh icon) xuống ESP32`);
  } finally {
    syncInProgress = false;
  }
  return true;
}

function startSerialBridge() {
  if (IS_WIN) {
    serialProc = spawn('powershell.exe', [
      '-NoProfile', '-ExecutionPolicy', 'Bypass', '-WindowStyle', 'Hidden', '-File', path.join(DIR, 'serial_bridge.ps1'),
      '-PortName', config.serialPort || 'AUTO',
      '-BaudRate', '115200'
    ], { stdio: ['pipe', 'pipe', 'pipe'], windowsHide: true });
  } else {
    serialProc = spawn('python3', [
      path.join(DIR, 'serial_bridge_unix.py'),
      config.serialPort || 'AUTO',
      '115200'
    ], { stdio: ['pipe', 'pipe', 'pipe'] });
    serialProc.on('error', () => {
      addLog('USB', 'Không tìm thấy python3 cho cầu nối USB Serial (chế độ Wi-Fi & Mobile Deck vẫn chạy bình thường)');
    });
  }

  let buf = '';
  serialProc.stdout.on('data', (chunk) => {
    buf += chunk.toString('utf8');
    let nl;
    while ((nl = buf.indexOf('\n')) !== -1) {
      const line = buf.slice(0, nl).trim();
      buf = buf.slice(nl + 1);
      if (!line) continue;
      try {
        const msg = JSON.parse(line);
        if (msg.bridge === 'connected') {
          state.usbConnected = true;
          state.usbPort = msg.port;
          addLog('USB', `Đã kết nối TMEElab Deck trên ${msg.port}`);
          setTimeout(() => {
            sendToEspSerial({ cmd: 'ping' });
            sendToEspSerial(buildStatePacket());
          }, 250);
        } else if (msg.bridge === 'disconnected') {
          state.usbConnected = false;
          addLog('USB', `Ngắt kết nối ${msg.port}`);
        } else if (msg.bridge === 'rx' && msg.line) {
          handleEspMessage(msg.line);
        }
      } catch (e) {}
    }
  });

  serialProc.on('exit', () => {
    state.usbConnected = false;
    setTimeout(startSerialBridge, 2000);
  });
}

function handleEspMessage(raw) {
  if (!raw.startsWith('{')) return;
  try {
    const msg = JSON.parse(raw);
    if (msg.type === 'hello') {
      state.espInfo = {
        device: msg.device || 'TMEElab_DECK',
        wifi: !!msg.wifi,
        ip: msg.ip || '',
        ssid: msg.ssid || '',
        host: msg.host || '',
        port: msg.port || PORT,
        rot: typeof msg.rot === 'number' ? msg.rot : 1,
        inv: !!msg.inv,
        themeLight: typeof msg.themeLight === 'boolean' ? msg.themeLight : !!config.themeLight,
        sleepMin: typeof msg.sleepMin === 'number' ? msg.sleepMin : config.sleepMin,
        sleepOff: typeof msg.sleepOff === 'boolean' ? msg.sleepOff : config.sleepOff,
        layoutVer: Number(msg.layoutVer) || 0
      };
      addLog('ESP', `Sẵn sàng (${state.espInfo.device}) Wi-Fi: ${state.espInfo.wifi ? state.espInfo.ip : 'off'} | layout v${state.espInfo.layoutVer}`);
      if (state.espInfo.layoutVer !== (config.layoutVer || 1)) {
        pushLayoutToEspSerial();
      }
    } else if (msg.type === 'slot' && typeof msg.tab === 'number' && typeof msg.idx === 'number') {
      executeSlot(msg.tab, msg.idx, 'USB');
    } else if (msg.type === 'action' && msg.action) {
      executeNamedAction(msg.action, msg.value, 'USB');
    }
  } catch (e) {}
}

// ============================================================================
// Action Executor with Action Toast Feedback
// ============================================================================
async function runActionObj(act, label, source) {
  if (!act || !act.type) return { ok: false, error: 'Empty action' };
  addLog(source, `Chạy: ${label} (${act.type})`);

  let toast = `✓ ${label}`;

  if (act.type === 'app') {
    await callWin({ op: 'app', target: act.target });
    toast = `✓ Mở ${label}`;
  } else if (act.type === 'url') {
    await callWin({ op: 'url', target: act.target });
    toast = `✓ Mở ${label}`;
  } else if (act.type === 'hotkey') {
    await callWin({ op: 'hotkey', keys: act.keys || [] });
    toast = `✓ ${label}`;
  } else if (act.type === 'system') {
    await callWin({ op: 'system', cmd: act.cmd });
    toast = `✓ ${label}`;
  } else if (act.type === 'audio') {
    const res = await callWin({ op: act.cmd });
    if (res && typeof res.volume === 'number') {
      state.volume = res.volume;
      state.muted = !!res.muted;
      state.micMuted = !!res.micMuted;
      if (act.cmd === 'toggle_mute') toast = state.muted ? 'Đã tắt tiếng loa' : 'Đã bật tiếng loa';
      if (act.cmd === 'toggle_mic')  toast = state.micMuted ? 'Đã tắt Mic!' : 'Đã bật Mic';
      sendToEspSerial(buildStatePacket());
    }
  }

  if (source === 'USB') {
    sendToEspSerial({ cmd: 'toast', msg: toast });
  }
  return {
    ok: true,
    toast,
    volume: state.volume,
    muted: state.muted,
    micMuted: state.micMuted,
    cpu: state.cpu,
    ram: state.ram,
    time: getTimeHHMM()
  };
}

async function executeSlot(tab, idx, source = 'WIFI') {
  const t = config.tabs && config.tabs[tab];
  const btn = t && t.buttons && t.buttons[idx];
  if (!btn || btn.enabled === false) return { ok: false, error: 'Empty slot' };
  return runActionObj(btn.action, btn.label, source);
}

async function executeNamedAction(actionId, value, source = 'WIFI') {
  if (actionId === 'vol_set' && typeof value === 'number') {
    const v = Math.max(0, Math.min(100, Math.round(value)));
    const res = await callWin({ op: 'set_volume', value: v });
    if (res && typeof res.volume === 'number') {
      state.volume = res.volume;
      state.muted = !!res.muted;
      state.micMuted = !!res.micMuted;
    } else {
      state.volume = v;
      state.muted = false;
    }
    addLog(source, `Âm lượng -> ${state.volume}%`);
    return { ok: true, volume: state.volume, muted: state.muted, micMuted: state.micMuted };
  }
  if (actionId === 'media_mute') {
    return runActionObj({ type: 'audio', cmd: 'toggle_mute' }, 'Tắt/Bật tiếng', source);
  }
  return { ok: false, error: 'Unknown action' };
}

// ============================================================================
// Periodic Windows Telemetry (Volume + Mute + Mic + CPU + RAM + Clock)
// ============================================================================
let lastTelemetryPushMs = 0;

setInterval(async () => {
  if (!winReady) return;
  const res = await callWin({ op: 'get_telemetry' });
  if (res && typeof res.volume === 'number') {
    const curTime = getTimeHHMM();
    const importantChanged = (
      res.volume !== state.volume ||
      !!res.muted !== state.muted ||
      !!res.micMuted !== state.micMuted ||
      curTime !== state.time
    );
    state.volume = res.volume;
    state.muted = !!res.muted;
    state.micMuted = !!res.micMuted;
    state.cpu = typeof res.cpu === 'number' ? res.cpu : state.cpu;
    state.ram = typeof res.ram === 'number' ? res.ram : state.ram;
    state.time = curTime;

    const now = Date.now();
    if (state.usbConnected && !syncInProgress && (importantChanged || now - lastTelemetryPushMs >= 2500)) {
      lastTelemetryPushMs = now;
      sendToEspSerial(buildStatePacket());
    }
  }
}, 1000);

// Periodically announce PC presence on LAN UDP if no Wi-Fi client recently seen
setInterval(() => {
  if (Date.now() - state.wifiClientSeenMs > 12000) {
    broadcastPcPresence();
  }
}, 12000);

// ============================================================================
// HTTP Server
// ============================================================================
function readBody(req) {
  return new Promise((resolve) => {
    let data = '';
    req.on('data', (c) => { if (data.length < 6 * 1024 * 1024) data += c; });
    req.on('end', () => resolve(data));
  });
}

function sendJson(res, code, obj) {
  res.writeHead(code, {
    'Content-Type': 'application/json; charset=utf-8',
    'Access-Control-Allow-Origin': '*'
  });
  res.end(JSON.stringify(obj));
}

const server = http.createServer(async (req, res) => {
  const [urlPath, queryStr] = req.url.split('?');
  const params = new URLSearchParams(queryStr || '');

  if (req.method === 'OPTIONS') {
    res.writeHead(204, {
      'Access-Control-Allow-Origin': '*',
      'Access-Control-Allow-Methods': 'GET, POST, OPTIONS',
      'Access-Control-Allow-Headers': 'Content-Type'
    });
    return res.end();
  }

  if (req.method === 'GET' && urlPath === '/') {
    try {
      const html = fs.readFileSync(DASHBOARD_PATH, 'utf8');
      res.writeHead(200, { 'Content-Type': 'text/html; charset=utf-8' });
      return res.end(html);
    } catch (e) {
      res.writeHead(500);
      return res.end('Dashboard missing');
    }
  }

  if (req.method === 'GET' && (urlPath === '/mobile' || urlPath === '/mobile/')) {
    try {
      const html = fs.readFileSync(MOBILE_PATH, 'utf8');
      res.writeHead(200, { 'Content-Type': 'text/html; charset=utf-8' });
      return res.end(html);
    } catch (e) {
      res.writeHead(500);
      return res.end('Mobile UI missing');
    }
  }

  if (req.method === 'GET' && urlPath === '/manifest.json') {
    const manifest = {
      name: 'TMEElab Deck',
      short_name: 'TMEElab',
      description: 'Điều khiển PC không dây từ điện thoại — đồng bộ với TMEElab Studio',
      start_url: '/mobile',
      display: 'standalone',
      orientation: 'any',
      background_color: '#0D131D',
      theme_color: '#0D131D',
      icons: [
        { src: '/brand/mascot_192.png', sizes: '192x192', type: 'image/png', purpose: 'any maskable' }
      ]
    };
    res.writeHead(200, { 'Content-Type': 'application/manifest+json; charset=utf-8' });
    return res.end(JSON.stringify(manifest));
  }

  if (req.method === 'GET' && urlPath === '/qrcode.js') {
    if (fs.existsSync(QRCODE_PATH)) {
      res.writeHead(200, { 'Content-Type': 'application/javascript; charset=utf-8' });
      return res.end(fs.readFileSync(QRCODE_PATH));
    }
  }

  // Brand static assets (mascot & favicon from tmeelab.com)
  if (req.method === 'GET' && urlPath === '/brand/mascot-avatar.webp') {
    const p = path.join(BRAND_DIR, 'mascot-avatar.webp');
    if (fs.existsSync(p)) {
      res.writeHead(200, { 'Content-Type': 'image/webp' });
      return res.end(fs.readFileSync(p));
    }
  }
  if (req.method === 'GET' && urlPath === '/brand/mascot_192.png') {
    const p = path.join(BRAND_DIR, 'mascot_192.png');
    if (fs.existsSync(p)) {
      res.writeHead(200, { 'Content-Type': 'image/png' });
      return res.end(fs.readFileSync(p));
    }
  }
  if (req.method === 'GET' && urlPath === '/brand/favicon.svg') {
    const p = path.join(BRAND_DIR, 'favicon.svg');
    if (fs.existsSync(p)) {
      res.writeHead(200, { 'Content-Type': 'image/svg+xml' });
      return res.end(fs.readFileSync(p));
    }
  }

  // Serve compiled 32x32 PNG icons for ESP32 Wi-Fi sync or preview (0..3 tabs)
  const iconMatch = req.method === 'GET' && urlPath.match(/^\/api\/icon\/([0-3])\/([0-7])\.png$/);
  if (iconMatch) {
    const p = iconFilePath(Number(iconMatch[1]), Number(iconMatch[2]));
    if (!fs.existsSync(p)) {
      res.writeHead(404);
      return res.end('No icon');
    }
    const buf = fs.readFileSync(p);
    res.writeHead(200, { 'Content-Type': 'image/png', 'Content-Length': buf.length });
    return res.end(buf);
  }

  // Serve custom mobile PNG icons
  const mobIconMatch = req.method === 'GET' && urlPath.match(/^\/api\/mobile-icon\/([a-zA-Z0-9_-]+\.png)$/);
  if (mobIconMatch) {
    const p = path.join(ICONS_DIR, mobIconMatch[1]);
    if (!fs.existsSync(p)) { res.writeHead(404); return res.end('No icon'); }
    const buf = fs.readFileSync(p);
    res.writeHead(200, { 'Content-Type': 'image/png', 'Content-Length': buf.length, 'Cache-Control': 'public, max-age=86400' });
    return res.end(buf);
  }

  if (req.method === 'GET' && urlPath === '/api/mobile/layout') {
    mobileConfig = loadMobileConfig();
    return sendJson(res, 200, { ok: true, ...mobileConfig });
  }

  if (req.method === 'POST' && urlPath === '/api/mobile/layout') {
    const raw = await readBody(req);
    try {
      const body = JSON.parse(raw || '{}');
      if (Array.isArray(body.tabs) && body.tabs.length > 0) {
        for (const tab of body.tabs) {
          tab.name = String(tab.name || 'Tab').trim().slice(0, 20) || 'Tab';
          if (!Array.isArray(tab.buttons)) tab.buttons = [];
          for (const b of tab.buttons) {
            if (b.uploadImg && typeof b.uploadImg === 'string' && b.uploadImg.startsWith('data:image/png;base64,')) {
              const bin = Buffer.from(b.uploadImg.slice('data:image/png;base64,'.length), 'base64');
              const fname = `mob_${hashBuffer(bin).toString(16)}.png`;
              fs.writeFileSync(path.join(ICONS_DIR, fname), bin);
              b.imgUrl = `/api/mobile-icon/${fname}`;
              delete b.rawImg;
            }
            delete b.uploadImg;
          }
        }
        mobileConfig.tabs = body.tabs;
      }
      if (body.uiPrefs && typeof body.uiPrefs === 'object') {
        mobileConfig.uiPrefs = Object.assign(defaultMobilePrefs(), mobileConfig.uiPrefs, body.uiPrefs);
      }
      mobileConfig.version = (Number(mobileConfig.version) || 1) + 1;
      saveMobileConfig(mobileConfig);
      addLog('MOBILE', `Đã lưu bố cục Mobile Deck (${mobileConfig.tabs.length} tab, v${mobileConfig.version})`);
      return sendJson(res, 200, { ok: true, ...mobileConfig });
    } catch (e) {
      return sendJson(res, 400, { ok: false, error: e.message });
    }
  }

  if (req.method === 'POST' && urlPath === '/api/mobile/import-esp') {
    config = loadConfig();
    const fresh = buildMobileFromEspConfig(config);
    mobileConfig.tabs = fresh.tabs;
    mobileConfig.version = (Number(mobileConfig.version) || 1) + 1;
    saveMobileConfig(mobileConfig);
    addLog('MOBILE', 'Đã đồng bộ lại danh sách nút từ cấu hình ESP32');
    return sendJson(res, 200, { ok: true, ...mobileConfig });
  }

  if (req.method === 'POST' && urlPath === '/api/mobile/action') {
    const raw = await readBody(req);
    try {
      const body = JSON.parse(raw || '{}');
      state.wifiClientSeenMs = Date.now();
      if (body.action && typeof body.action === 'object') {
        const resObj = await runActionObj(body.action, body.label || 'Nút', 'MOBILE');
        return sendJson(res, 200, resObj);
      }
      const t = mobileConfig.tabs && mobileConfig.tabs[body.tab];
      const btn = t && t.buttons && t.buttons[body.idx];
      if (!btn) return sendJson(res, 404, { ok: false, error: 'Button not found' });
      const resObj = await runActionObj(btn.action, btn.label, 'MOBILE');
      return sendJson(res, 200, resObj);
    } catch (e) {
      return sendJson(res, 400, { ok: false, error: e.message });
    }
  }

  if (req.method === 'GET' && urlPath === '/api/apps') {
    const apps = await scanInstalledApps(params.get('refresh') === '1');
    return sendJson(res, 200, { ok: true, apps });
  }

  if (req.method === 'POST' && urlPath === '/api/extract-icon') {
    const raw = await readBody(req);
    try {
      const body = JSON.parse(raw || '{}');
      const result = await extractAppIcon(body.exe || '');
      return sendJson(res, 200, result);
    } catch (e) {
      return sendJson(res, 400, { ok: false, error: e.message });
    }
  }

  if (req.method === 'GET' && urlPath === '/api/state') {
    state.wifiClientSeenMs = Date.now();
    return sendJson(res, 200, {
      ok: true,
      volume: state.volume,
      muted: state.muted,
      micMuted: state.micMuted,
      cpu: state.cpu,
      ram: state.ram,
      time: getTimeHHMM(),
      layoutVer: config.layoutVer || 1,
      mobileVer: mobileConfig.version || 1
    });
  }

  if (req.method === 'GET' && urlPath === '/api/layout') {
    const compact = params.get('compact') === '1';
    const tabsOut = (config.tabs || []).slice(0, 4).map((t) => ({
      name: t.name,
      buttons: (t.buttons || []).map((b) => {
        if (compact) {
          return {
            enabled: b.enabled !== false,
            label: b.label || '',
            color: b.color || '#3E649E',
            icon: Number(b.icon) || 0,
            confirm: !!b.confirm,
            toggleKind: computeToggleKind(b),
            hasImg: !!b.hasImg,
            imgHash: Number(b.imgHash) || 0
          };
        }
        return b;
      })
    }));
    return sendJson(res, 200, {
      ok: true,
      layoutVer: config.layoutVer || 1,
      tabCount: config.tabCount || 3,
      sleepMin: config.sleepMin,
      sleepOff: !!config.sleepOff,
      themeLight: !!config.themeLight,
      tabs: tabsOut
    });
  }

  if (req.method === 'POST' && urlPath === '/api/layout') {
    const raw = await readBody(req);
    try {
      const body = JSON.parse(raw || '{}');
      if (!Array.isArray(body.tabs) || body.tabs.length < 1 || body.tabs.length > 4) {
        return sendJson(res, 400, { ok: false, error: 'Dữ liệu tab không hợp lệ (1–4 tab)' });
      }
      while (body.tabs.length < 4) body.tabs.push(makeDefaultTab4());

      for (let t = 0; t < 4; t++) {
        const btns = body.tabs[t].buttons || [];
        for (let i = 0; i < 8; i++) {
          const b = btns[i];
          if (!b) continue;
          const p = iconFilePath(t, i);
          if (b.enabled !== false && b.espPng && typeof b.espPng === 'string' && b.espPng.startsWith('data:image/png;base64,')) {
            const bin = Buffer.from(b.espPng.slice('data:image/png;base64,'.length), 'base64');
            fs.writeFileSync(p, bin);
            b.hasImg = true;
            b.imgHash = hashBuffer(bin);
          } else if (b.enabled !== false && b.hasImg && fs.existsSync(p)) {
            b.imgHash = hashBuffer(fs.readFileSync(p));
          } else {
            b.hasImg = false;
            b.imgHash = 0;
            if (fs.existsSync(p)) { try { fs.unlinkSync(p); } catch {} }
          }
          delete b.espPng;
        }
      }

      config.tabs = body.tabs;
      if (typeof body.tabCount === 'number') config.tabCount = Math.max(1, Math.min(4, body.tabCount));
      config.layoutVer = (Number(config.layoutVer) || 1) + 1;
      saveConfig(config);
      pushLayoutToEspSerial();
      addLog('STUDIO', `Đã lưu bố cục mới v${config.layoutVer} (${config.tabCount} tab)`);
      return sendJson(res, 200, { ok: true, layoutVer: config.layoutVer, syncedUsb: state.usbConnected });
    } catch (e) {
      return sendJson(res, 400, { ok: false, error: e.message });
    }
  }

  if (req.method === 'GET' && urlPath === '/api/status') {
    return sendJson(res, 200, {
      ok: true,
      pcIp: getLocalIPv4(),
      port: PORT,
      udpPort: UDP_PORT,
      volume: state.volume,
      muted: state.muted,
      micMuted: state.micMuted,
      cpu: state.cpu,
      ram: state.ram,
      time: getTimeHHMM(),
      layoutVer: config.layoutVer || 1,
      tabCount: config.tabCount || 3,
      sleepMin: config.sleepMin,
      sleepOff: !!config.sleepOff,
      usbConnected: state.usbConnected,
      usbPort: state.usbPort,
      wifiActive: (Date.now() - state.wifiClientSeenMs) < 10000,
      espInfo: state.espInfo,
      logs: state.logs
    });
  }

  if (req.method === 'POST' && urlPath === '/api/action') {
    const raw = await readBody(req);
    try {
      const body = JSON.parse(raw || '{}');
      const src = body.source || 'WIFI';
      if (src === 'WIFI') state.wifiClientSeenMs = Date.now();
      let result;
      if (body.type === 'slot' || (typeof body.tab === 'number' && typeof body.idx === 'number')) {
        result = await executeSlot(body.tab, body.idx, src);
      } else {
        result = await executeNamedAction(body.action, body.value, src);
      }
      return sendJson(res, 200, result);
    } catch (e) {
      return sendJson(res, 400, { ok: false, error: 'Invalid JSON' });
    }
  }

  if (req.method === 'POST' && urlPath === '/api/wifi') {
    const raw = await readBody(req);
    try {
      const body = JSON.parse(raw || '{}');
      const host = body.host || getLocalIPv4();
      const ok = sendToEspSerial({
        cmd: 'wifi',
        ssid: body.ssid || '',
        pass: body.pass || '',
        host,
        port: Number(body.port) || PORT
      });
      if (!ok) {
        return sendJson(res, 400, { ok: false, error: 'Hãy cắm dây USB của ESP32 vào PC để gửi thông tin Wi-Fi lần đầu!' });
      }
      addLog('WIFI', `Đã gửi Wi-Fi "${body.ssid}" (PC: ${host}:${PORT}) xuống ESP32`);
      return sendJson(res, 200, { ok: true });
    } catch (e) {
      return sendJson(res, 400, { ok: false, error: e.message });
    }
  }

  if (req.method === 'POST' && urlPath === '/api/display') {
    const raw = await readBody(req);
    try {
      const body = JSON.parse(raw || '{}');
      if (typeof body.sleepMin === 'number') config.sleepMin = Math.max(0, Math.min(60, body.sleepMin));
      if (typeof body.sleepOff === 'boolean') config.sleepOff = body.sleepOff;
      if (typeof body.themeLight === 'boolean') config.themeLight = body.themeLight;
      if (typeof body.sleepMin === 'number' || typeof body.sleepOff === 'boolean' || typeof body.themeLight === 'boolean') {
        config.layoutVer = (Number(config.layoutVer) || 1) + 1;
        saveConfig(config);
      }

      let ok = false;
      if (body.calibrate) {
        ok = sendToEspSerial({ cmd: 'calibrate' });
        addLog('STUDIO', 'Đã bật hiệu chỉnh cảm ứng 4 góc trên ESP32');
      } else {
        const cmd = { cmd: 'display' };
        if (typeof body.rot === 'number') cmd.rot = body.rot;
        if (typeof body.inv === 'boolean') cmd.inv = body.inv;
        if (typeof body.sleepMin === 'number') cmd.sleepMin = config.sleepMin;
        if (typeof body.sleepOff === 'boolean') cmd.sleepOff = config.sleepOff;
        if (typeof body.themeLight === 'boolean') cmd.themeLight = config.themeLight;
        ok = sendToEspSerial(cmd);
        addLog('STUDIO', `Cập nhật màn hình/ngủ: ${JSON.stringify(cmd)}`);
      }
      if (!ok && (body.calibrate || typeof body.rot === 'number' || typeof body.inv === 'boolean')) {
        return sendJson(res, 400, { ok: false, error: 'ESP32 chưa kết nối qua USB!' });
      }
      return sendJson(res, 200, { ok: true, syncedUsb: ok });
    } catch (e) {
      return sendJson(res, 400, { ok: false, error: e.message });
    }
  }

  res.writeHead(404);
  res.end('Not Found');
});

server.on('error', (err) => {
  if (err && err.code === 'EADDRINUSE') {
    console.log(`[SERVER] Port ${PORT} is already running. Exiting duplicate instance.`);
    process.exit(0);
  }
  console.error('[SERVER] Error:', err);
  process.exit(1);
});

// Fast boot: NO eager app scan here (apps scanned lazily when Studio opens!)
startWinHelper();
startSerialBridge();
startUdpDiscovery();

server.listen(PORT, '0.0.0.0', () => {
  const ip = getLocalIPv4();
  addLog('SERVER', `TMEElab Studio v4 running at http://127.0.0.1:${PORT} (LAN: http://${ip}:${PORT})`);
});
