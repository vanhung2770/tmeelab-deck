// Cross-platform OS helper for macOS (darwin) & Linux — zero npm dependencies!
const os = require('os');
const fs = require('fs');
const path = require('path');
const { execFile, spawn } = require('child_process');

const PLATFORM = process.platform; // 'darwin' | 'linux'

// Pure Node.js CPU usage delta (works on macOS & Linux)
let prevCpuTimes = null;
function getCpuPercent() {
  const cpus = os.cpus();
  let idle = 0, total = 0;
  for (const c of cpus) {
    idle += c.times.idle;
    total += c.times.user + c.times.nice + c.times.sys + c.times.irq + c.times.idle;
  }
  if (!prevCpuTimes) {
    prevCpuTimes = { idle, total };
    return 0;
  }
  const dIdle = idle - prevCpuTimes.idle;
  const dTotal = total - prevCpuTimes.total;
  prevCpuTimes = { idle, total };
  if (dTotal <= 0) return 0;
  return Math.max(0, Math.min(100, Math.round(((dTotal - dIdle) / dTotal) * 100)));
}

function getRamPercentLinux() {
  try {
    const txt = fs.readFileSync('/proc/meminfo', 'utf8');
    const tot = Number((txt.match(/MemTotal:\s+(\d+)/) || [])[1] || 0);
    const avail = Number((txt.match(/MemAvailable:\s+(\d+)/) || [])[1] || 0);
    if (tot > 0) return Math.max(0, Math.min(100, Math.round(((tot - avail) / tot) * 100)));
  } catch {}
  return Math.round(((os.totalmem() - os.freemem()) / os.totalmem()) * 100);
}

function execCmd(cmd, args = [], timeout = 3000) {
  return new Promise((resolve) => {
    execFile(cmd, args, { timeout, maxBuffer: 2 * 1024 * 1024 }, (err, stdout, stderr) => {
      resolve({ ok: !err, stdout: (stdout || '').trim(), stderr: (stderr || '').trim(), err });
    });
  });
}

function spawnDetached(cmd, args = []) {
  try {
    const child = spawn(cmd, args, { detached: true, stdio: 'ignore' });
    child.unref();
    return true;
  } catch {
    return false;
  }
}

// ============================================================================
// macOS (darwin) Implementation
// ============================================================================
let macLastMicVol = 80;

async function macGetRamPercent() {
  const r = await execCmd('vm_stat');
  if (!r.ok) return Math.round(((os.totalmem() - os.freemem()) / os.totalmem()) * 100);
  const pageSize = Number((r.stdout.match(/page size of (\d+) bytes/) || [])[1] || 4096);
  const grab = (key) => Number((r.stdout.match(new RegExp(key + ':\\s+(\\d+)')) || [])[1] || 0);
  const active = grab('Pages active');
  const wired = grab('Pages wired down');
  const compressed = grab('Pages occupied by compressor');
  const usedBytes = (active + wired + compressed) * pageSize;
  const pct = Math.round((usedBytes / os.totalmem()) * 100);
  return Math.max(0, Math.min(100, pct));
}

async function macGetAudio() {
  const r = await execCmd('osascript', ['-e', 'get volume settings']);
  if (!r.ok) return { volume: 50, muted: false, micMuted: false };
  const vol = Number((r.stdout.match(/output volume:(\d+)/) || [])[1] || 50);
  const inVol = Number((r.stdout.match(/input volume:(\d+)/) || [])[1] || 50);
  const muted = /output muted:true/i.test(r.stdout);
  if (inVol > 0) macLastMicVol = inVol;
  return { volume: vol, muted, micMuted: inVol === 0 };
}

function mapMacKey(k) {
  const u = String(k || '').toUpperCase();
  const map = {
    LWIN: 'command down', WIN: 'command down',
    LCONTROL: 'command down', CTRL: 'command down',
    LSHIFT: 'shift down', SHIFT: 'shift down',
    LMENU: 'option down', ALT: 'option down'
  };
  return map[u] || null;
}

const MAC_KEYCODES = {
  F1: 122, F2: 120, F3: 99, F4: 118, F5: 96, F6: 97, F7: 98, F8: 100, F9: 101, F10: 109, F11: 103, F12: 111,
  ESC: 53, TAB: 48, SPACE: 49, ENTER: 36, OEM_2: 44
};

async function macCall(payload) {
  const op = payload.op;
  if (op === 'get_telemetry') {
    const [audio, ram] = await Promise.all([macGetAudio(), macGetRamPercent()]);
    return { ok: true, op, ...audio, cpu: getCpuPercent(), ram };
  }
  if (op === 'set_volume') {
    const v = Math.max(0, Math.min(100, Number(payload.value) || 0));
    const script = v > 0
      ? `set volume output volume ${v} without output muted`
      : `set volume output volume 0`;
    await execCmd('osascript', ['-e', script]);
    return { ok: true, op, ...(await macGetAudio()) };
  }
  if (op === 'toggle_mute') {
    const cur = await macGetAudio();
    await execCmd('osascript', ['-e', `set volume output muted ${!cur.muted}`]);
    return { ok: true, op, ...(await macGetAudio()) };
  }
  if (op === 'toggle_mic') {
    const cur = await macGetAudio();
    const nextIn = cur.micMuted ? (macLastMicVol || 80) : 0;
    await execCmd('osascript', ['-e', `set volume input volume ${nextIn}`]);
    return { ok: true, op, ...(await macGetAudio()) };
  }
  if (op === 'url') {
    let u = String(payload.target || '');
    if (u === 'ms-settings:') u = 'x-apple.systempreferences:';
    else if (u === 'ms-settings:apps-volume') u = 'x-apple.systempreferences:com.apple.Sound-Settings.extension';
    spawnDetached('open', [u]);
    return { ok: true, op };
  }
  if (op === 'app') {
    const raw = String(payload.target || '').trim();
    const low = raw.toLowerCase();
    const aliases = {
      chrome: 'Google Chrome',
      vscode: 'Visual Studio Code',
      terminal: 'Terminal',
      'explorer.exe': 'Finder',
      'taskmgr.exe': 'Activity Monitor',
      'spotify:': 'Spotify',
      discord: 'Discord',
      obs: 'OBS',
      'notepad.exe': 'TextEdit',
      'calc.exe': 'Calculator'
    };
    const appName = aliases[low] || raw;
    if (appName.endsWith('.app') || !appName.includes('/')) {
      spawnDetached('open', ['-a', appName]);
    } else {
      spawnDetached('open', [appName]);
    }
    return { ok: true, op };
  }
  if (op === 'system') {
    if (payload.cmd === 'lock') {
      await execCmd('osascript', ['-e', 'tell application "System Events" to keystroke "q" using {control down, command down}']);
    } else if (payload.cmd === 'sleep') {
      spawnDetached('pmset', ['sleepnow']);
    } else if (payload.cmd === 'shutdown') {
      await execCmd('osascript', ['-e', 'tell app "System Events" to shut down']);
    } else if (payload.cmd === 'restart') {
      await execCmd('osascript', ['-e', 'tell app "System Events" to restart']);
    }
    return { ok: true, op };
  }
  if (op === 'hotkey') {
    const keys = (payload.keys || []).map((k) => String(k).toUpperCase());
    if (keys.includes('MEDIA_PLAY_PAUSE')) {
      await execCmd('osascript', ['-e', 'if application "Spotify" is running then tell application "Spotify" to playpause else if application "Music" is running then tell application "Music" to playpause']);
      return { ok: true, op };
    }
    if (keys.includes('MEDIA_NEXT')) {
      await execCmd('osascript', ['-e', 'if application "Spotify" is running then tell application "Spotify" to next track else if application "Music" is running then tell application "Music" to next track']);
      return { ok: true, op };
    }
    if (keys.includes('MEDIA_PREV')) {
      await execCmd('osascript', ['-e', 'if application "Spotify" is running then tell application "Spotify" to previous track else if application "Music" is running then tell application "Music" to previous track']);
      return { ok: true, op };
    }
    // Cross-platform screenshot shortcut (Win+Shift+S -> macOS interactive screenshot)
    if (keys.includes('LWIN') && keys.includes('LSHIFT') && keys.includes('S')) {
      spawnDetached('screencapture', ['-i', '-c']);
      return { ok: true, op };
    }
    const mods = [];
    let mainKey = null;
    for (const k of keys) {
      const m = mapMacKey(k);
      if (m) { if (!mods.includes(m)) mods.push(m); }
      else mainKey = k;
    }
    if (mainKey) {
      const usingStr = mods.length ? ` using {${mods.join(', ')}}` : '';
      if (MAC_KEYCODES[mainKey] !== undefined) {
        await execCmd('osascript', ['-e', `tell application "System Events" to key code ${MAC_KEYCODES[mainKey]}${usingStr}`]);
      } else if (mainKey.length === 1) {
        await execCmd('osascript', ['-e', `tell application "System Events" to keystroke "${mainKey.toLowerCase()}"${usingStr}`]);
      }
    }
    return { ok: true, op };
  }
  return { ok: true, op };
}

async function macScanApps() {
  const dirs = ['/Applications', '/System/Applications', path.join(os.homedir(), 'Applications')];
  const seen = new Set();
  const apps = [];
  for (const d of dirs) {
    if (!fs.existsSync(d)) continue;
    try {
      for (const entry of fs.readdirSync(d)) {
        if (!entry.endsWith('.app')) continue;
        const name = entry.slice(0, -4);
        const low = name.toLowerCase();
        if (seen.has(low)) continue;
        seen.add(low);
        const full = path.join(d, entry);
        apps.push({ name, target: full, exe: full });
      }
    } catch {}
  }
  apps.sort((a, b) => a.name.localeCompare(b.name));
  return apps;
}

async function macExtractIcon(appPath) {
  if (!appPath || !appPath.endsWith('.app') || !fs.existsSync(appPath)) {
    return { ok: false, error: 'App bundle not found' };
  }
  try {
    const resDir = path.join(appPath, 'Contents', 'Resources');
    let icns = null;
    const plist = await execCmd('defaults', ['read', path.join(appPath, 'Contents', 'Info'), 'CFBundleIconFile']);
    if (plist.ok && plist.stdout) {
      let nm = plist.stdout.trim();
      if (!nm.endsWith('.icns')) nm += '.icns';
      const p = path.join(resDir, nm);
      if (fs.existsSync(p)) icns = p;
    }
    if (!icns && fs.existsSync(resDir)) {
      const found = fs.readdirSync(resDir).find((f) => f.endsWith('.icns'));
      if (found) icns = path.join(resDir, found);
    }
    if (!icns) return { ok: false, error: 'No .icns icon found' };
    const tmpOut = path.join(os.tmpdir(), `tmeelab_ic_${Date.now()}.png`);
    const conv = await execCmd('sips', ['-s', 'format', 'png', '-z', '64', '64', icns, '--out', tmpOut]);
    if (!conv.ok || !fs.existsSync(tmpOut)) return { ok: false, error: 'sips failed' };
    const b64 = fs.readFileSync(tmpOut).toString('base64');
    try { fs.unlinkSync(tmpOut); } catch {}
    return { ok: true, dataUrl: `data:image/png;base64,${b64}` };
  } catch (e) {
    return { ok: false, error: e.message };
  }
}

// ============================================================================
// Linux Implementation (PipeWire wpctl / PulseAudio pactl / ALSA amixer)
// ============================================================================
async function linuxGetAudio() {
  // 1. Try PipeWire wpctl
  let r = await execCmd('wpctl', ['get-volume', '@DEFAULT_AUDIO_SINK@']);
  if (r.ok && /Volume:\s*([\d.]+)/.test(r.stdout)) {
    const vol = Math.round(parseFloat(RegExp.$1) * 100);
    const muted = /\[MUTED\]/i.test(r.stdout);
    const mr = await execCmd('wpctl', ['get-volume', '@DEFAULT_AUDIO_SOURCE@']);
    const micMuted = mr.ok && /\[MUTED\]/i.test(mr.stdout);
    return { volume: Math.min(100, vol), muted, micMuted, backend: 'wpctl' };
  }
  // 2. Try PulseAudio pactl
  r = await execCmd('pactl', ['get-sink-volume', '@DEFAULT_SINK@']);
  if (r.ok && /(\d+)%/.test(r.stdout)) {
    const vol = Number(RegExp.$1);
    const sm = await execCmd('pactl', ['get-sink-mute', '@DEFAULT_SINK@']);
    const mm = await execCmd('pactl', ['get-source-mute', '@DEFAULT_SOURCE@']);
    return {
      volume: Math.min(100, vol),
      muted: sm.ok && /yes/i.test(sm.stdout),
      micMuted: mm.ok && /yes/i.test(mm.stdout),
      backend: 'pactl'
    };
  }
  // 3. Fallback ALSA amixer
  r = await execCmd('amixer', ['sget', 'Master']);
  const vol = Number((r.stdout.match(/\[(\d+)%\]/) || [])[1] || 50);
  const muted = /\[off\]/i.test(r.stdout);
  return { volume: vol, muted, micMuted: false, backend: 'amixer' };
}

function mapXdotoolKey(k) {
  const u = String(k || '').toUpperCase();
  const m = {
    LWIN: 'Super_L', WIN: 'Super_L',
    LCONTROL: 'ctrl', CTRL: 'ctrl',
    LSHIFT: 'shift', SHIFT: 'shift',
    LMENU: 'alt', ALT: 'alt',
    OEM_2: 'slash', ENTER: 'Return', ESC: 'Escape', SPACE: 'space', TAB: 'Tab',
    MEDIA_PLAY_PAUSE: 'XF86AudioPlay', MEDIA_NEXT: 'XF86AudioNext', MEDIA_PREV: 'XF86AudioPrev'
  };
  return m[u] || (u.startsWith('F') && u.length <= 3 ? u : u.toLowerCase());
}

async function linuxCall(payload) {
  const op = payload.op;
  if (op === 'get_telemetry') {
    const audio = await linuxGetAudio();
    return { ok: true, op, volume: audio.volume, muted: audio.muted, micMuted: audio.micMuted, cpu: getCpuPercent(), ram: getRamPercentLinux() };
  }
  if (op === 'set_volume') {
    const v = Math.max(0, Math.min(100, Number(payload.value) || 0));
    const cur = await linuxGetAudio();
    if (cur.backend === 'wpctl') {
      await execCmd('wpctl', ['set-volume', '@DEFAULT_AUDIO_SINK@', `${v}%`]);
      if (v > 0) await execCmd('wpctl', ['set-mute', '@DEFAULT_AUDIO_SINK@', '0']);
    } else if (cur.backend === 'pactl') {
      await execCmd('pactl', ['set-sink-volume', '@DEFAULT_SINK@', `${v}%`]);
      if (v > 0) await execCmd('pactl', ['set-sink-mute', '@DEFAULT_SINK@', '0']);
    } else {
      await execCmd('amixer', ['sset', 'Master', `${v}%`, 'unmute']);
    }
    const after = await linuxGetAudio();
    return { ok: true, op, volume: after.volume, muted: after.muted, micMuted: after.micMuted };
  }
  if (op === 'toggle_mute') {
    const cur = await linuxGetAudio();
    if (cur.backend === 'wpctl') await execCmd('wpctl', ['set-mute', '@DEFAULT_AUDIO_SINK@', 'toggle']);
    else if (cur.backend === 'pactl') await execCmd('pactl', ['set-sink-mute', '@DEFAULT_SINK@', 'toggle']);
    else await execCmd('amixer', ['sset', 'Master', 'toggle']);
    const after = await linuxGetAudio();
    return { ok: true, op, volume: after.volume, muted: after.muted, micMuted: after.micMuted };
  }
  if (op === 'toggle_mic') {
    const cur = await linuxGetAudio();
    if (cur.backend === 'wpctl') await execCmd('wpctl', ['set-mute', '@DEFAULT_AUDIO_SOURCE@', 'toggle']);
    else if (cur.backend === 'pactl') await execCmd('pactl', ['set-source-mute', '@DEFAULT_SOURCE@', 'toggle']);
    else await execCmd('amixer', ['sset', 'Capture', 'toggle']);
    const after = await linuxGetAudio();
    return { ok: true, op, volume: after.volume, muted: after.muted, micMuted: after.micMuted };
  }
  if (op === 'url') {
    let u = String(payload.target || '');
    if (u === 'ms-settings:') { spawnDetached('gnome-control-center', []); return { ok: true, op }; }
    if (u === 'ms-settings:apps-volume') { spawnDetached('pavucontrol', []); return { ok: true, op }; }
    spawnDetached('xdg-open', [u]);
    return { ok: true, op };
  }
  if (op === 'app') {
    const raw = String(payload.target || '').trim();
    const low = raw.toLowerCase();
    if (low === 'explorer.exe') { spawnDetached('xdg-open', [os.homedir()]); return { ok: true, op }; }
    if (low === 'chrome') { spawnDetached('sh', ['-c', 'google-chrome || chromium || chromium-browser || xdg-open https://google.com']); return { ok: true, op }; }
    if (low === 'vscode') { spawnDetached('code', []); return { ok: true, op }; }
    if (low === 'terminal') { spawnDetached('sh', ['-c', 'x-terminal-emulator || gnome-terminal || konsole || xfce4-terminal || kitty']); return { ok: true, op }; }
    if (low === 'taskmgr.exe') { spawnDetached('sh', ['-c', 'gnome-system-monitor || plasma-systemmonitor || xfce4-taskmanager']); return { ok: true, op }; }
    if (low === 'spotify:') { spawnDetached('spotify', []); return { ok: true, op }; }
    spawnDetached('sh', ['-c', raw]);
    return { ok: true, op };
  }
  if (op === 'system') {
    if (payload.cmd === 'lock') spawnDetached('loginctl', ['lock-session']);
    else if (payload.cmd === 'sleep') spawnDetached('systemctl', ['suspend']);
    else if (payload.cmd === 'shutdown') spawnDetached('systemctl', ['poweroff']);
    else if (payload.cmd === 'restart') spawnDetached('systemctl', ['reboot']);
    return { ok: true, op };
  }
  if (op === 'hotkey') {
    const keys = (payload.keys || []).map((k) => String(k).toUpperCase());
    if (keys.includes('MEDIA_PLAY_PAUSE')) { await execCmd('playerctl', ['play-pause']); return { ok: true, op }; }
    if (keys.includes('MEDIA_NEXT')) { await execCmd('playerctl', ['next']); return { ok: true, op }; }
    if (keys.includes('MEDIA_PREV')) { await execCmd('playerctl', ['previous']); return { ok: true, op }; }
    if (keys.includes('LWIN') && keys.includes('LSHIFT') && keys.includes('S')) {
      spawnDetached('sh', ['-c', 'gnome-screenshot -i || flameshot gui || spectacle -r']);
      return { ok: true, op };
    }
    const combo = keys.map(mapXdotoolKey).join('+');
    await execCmd('xdotool', ['key', combo]);
    return { ok: true, op };
  }
  return { ok: true, op };
}

async function linuxScanApps() {
  const dirs = ['/usr/share/applications', path.join(os.homedir(), '.local/share/applications')];
  const seen = new Set();
  const apps = [];
  for (const d of dirs) {
    if (!fs.existsSync(d)) continue;
    try {
      for (const f of fs.readdirSync(d)) {
        if (!f.endsWith('.desktop')) continue;
        const txt = fs.readFileSync(path.join(d, f), 'utf8');
        if (/NoDisplay\s*=\s*true/i.test(txt)) continue;
        const name = (txt.match(/^Name=(.+)$/m) || [])[1]?.trim();
        let execLine = (txt.match(/^Exec=(.+)$/m) || [])[1]?.trim();
        const icon = (txt.match(/^Icon=(.+)$/m) || [])[1]?.trim() || '';
        if (!name || !execLine) continue;
        execLine = execLine.replace(/%[fFuUdDnNickvm]/g, '').trim();
        const low = name.toLowerCase();
        if (seen.has(low)) continue;
        seen.add(low);
        apps.push({ name, target: execLine, exe: icon });
      }
    } catch {}
  }
  apps.sort((a, b) => a.name.localeCompare(b.name));
  return apps;
}

async function linuxExtractIcon(iconNameOrPath) {
  if (!iconNameOrPath) return { ok: false, error: 'No icon' };
  const candidates = [];
  if (fs.existsSync(iconNameOrPath) && iconNameOrPath.endsWith('.png')) candidates.push(iconNameOrPath);
  for (const base of ['/usr/share/icons/hicolor/128x128/apps', '/usr/share/icons/hicolor/64x64/apps', '/usr/share/icons/hicolor/48x48/apps', '/usr/share/pixmaps']) {
    candidates.push(path.join(base, `${iconNameOrPath}.png`));
  }
  for (const p of candidates) {
    if (fs.existsSync(p)) {
      const b64 = fs.readFileSync(p).toString('base64');
      return { ok: true, dataUrl: `data:image/png;base64,${b64}` };
    }
  }
  return { ok: false, error: 'PNG icon not found' };
}

module.exports = {
  callOs: (payload) => (PLATFORM === 'darwin' ? macCall(payload) : linuxCall(payload)),
  scanApps: () => (PLATFORM === 'darwin' ? macScanApps() : linuxScanApps()),
  extractIcon: (exeOrIcon) => (PLATFORM === 'darwin' ? macExtractIcon(exeOrIcon) : linuxExtractIcon(exeOrIcon))
};
