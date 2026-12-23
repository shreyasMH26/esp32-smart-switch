#pragma once
#include <Arduino.h>

static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="UTF-8" />
  <meta name="viewport" content="width=device-width, initial-scale=1.0, viewport-fit=cover" />
  <meta name="theme-color" content="#09090b" />
  <title>ESP32 Smart Switch</title>
  <style>
    :root {
      --bg: #09090b;
      --surface: #111115;
      --surface-2: #18181d;
      --border: rgba(255, 255, 255, 0.08);
      --border-strong: rgba(255, 255, 255, 0.16);
      --text: #f4f4f5;
      --muted: #8b8b96;
      --on: #22c55e;
      --on-glow: rgba(34, 197, 94, 0.22);
      --off: #f43f5e;
      --off-glow: rgba(244, 63, 94, 0.18);
      --ready: #a1a1aa;
      --accent: #38bdf8;
    }

    * { box-sizing: border-box; margin: 0; padding: 0; -webkit-tap-highlight-color: transparent; }

    body {
      min-height: 100dvh;
      font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Inter, sans-serif;
      background:
        radial-gradient(600px circle at 50% -10%, rgba(56, 189, 248, 0.08), transparent 60%),
        var(--bg);
      color: var(--text);
      display: flex;
      align-items: center;
      justify-content: center;
      padding: 20px 16px;
      transition: background 0.45s ease;
    }

    body[data-state="ON"] {
      background:
        radial-gradient(640px circle at 50% 0%, var(--on-glow), transparent 62%),
        var(--bg);
    }

    body[data-state="OFF"] {
      background:
        radial-gradient(640px circle at 50% 0%, var(--off-glow), transparent 62%),
        var(--bg);
    }

    .app {
      width: 100%;
      max-width: 410px;
      display: flex;
      flex-direction: column;
      gap: 14px;
    }

    .card {
      background: linear-gradient(180deg, rgba(255, 255, 255, 0.03), rgba(255, 255, 255, 0.01));
      background-color: var(--surface);
      border: 1px solid var(--border);
      border-radius: 22px;
      padding: 20px;
      box-shadow: 0 24px 48px rgba(0, 0, 0, 0.45);
    }

    .topbar {
      display: flex;
      align-items: center;
      justify-content: space-between;
      gap: 12px;
      padding: 4px 4px 2px;
    }

    .brand {
      display: flex;
      flex-direction: column;
      gap: 2px;
    }

    .brand-tag {
      font-family: ui-monospace, SFMono-Regular, Menlo, Monaco, Consolas, monospace;
      font-size: 11px;
      letter-spacing: 0.12em;
      text-transform: uppercase;
      color: var(--muted);
    }

    .brand-title {
      font-size: 20px;
      font-weight: 700;
      letter-spacing: -0.02em;
    }

    .conn-pill {
      display: inline-flex;
      align-items: center;
      gap: 7px;
      padding: 6px 11px;
      border-radius: 999px;
      background: var(--surface);
      border: 1px solid var(--border);
      font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace;
      font-size: 11px;
      color: var(--muted);
    }

    .dot {
      width: 8px;
      height: 8px;
      border-radius: 50%;
      background: var(--on);
      box-shadow: 0 0 10px var(--on);
      transition: background 0.25s ease, box-shadow 0.25s ease;
    }

    .conn-pill.offline .dot {
      background: var(--off);
      box-shadow: 0 0 10px var(--off);
    }

    .conn-pill.syncing .dot {
      background: #f59e0b;
      box-shadow: 0 0 10px #f59e0b;
    }

    .hero {
      display: flex;
      flex-direction: column;
      align-items: center;
      text-align: center;
      padding: 26px 20px 22px;
      gap: 18px;
    }

    .power-btn {
      position: relative;
      width: 132px;
      height: 132px;
      border-radius: 50%;
      border: 1px solid var(--border-strong);
      background: radial-gradient(circle at 35% 30%, #23232b, #141418 72%);
      color: var(--text);
      cursor: pointer;
      display: grid;
      place-items: center;
      transition: transform 0.16s ease, border-color 0.3s ease, box-shadow 0.35s ease;
      box-shadow: inset 0 2px 4px rgba(255,255,255,0.08), 0 14px 30px rgba(0,0,0,0.55);
    }

    .power-btn:active {
      transform: scale(0.95);
    }

    .power-btn:disabled {
      opacity: 0.7;
      cursor: wait;
    }

    body[data-state="ON"] .power-btn {
      border-color: rgba(34, 197, 94, 0.55);
      box-shadow:
        inset 0 2px 6px rgba(34, 197, 94, 0.22),
        0 0 36px rgba(34, 197, 94, 0.28);
      color: var(--on);
    }

    body[data-state="OFF"] .power-btn {
      border-color: rgba(244, 63, 94, 0.42);
      box-shadow:
        inset 0 2px 4px rgba(255,255,255,0.06),
        0 0 26px rgba(244, 63, 94, 0.14);
      color: var(--off);
    }

    .power-btn svg {
      width: 44px;
      height: 44px;
      stroke: currentColor;
      stroke-width: 2.2;
      fill: none;
      stroke-linecap: round;
      stroke-linejoin: round;
      transition: transform 0.25s ease;
    }

    .power-btn.actuating svg {
      transform: scale(0.9);
    }

    .state-meta {
      display: flex;
      flex-direction: column;
      align-items: center;
      gap: 6px;
    }

    .state-badge {
      font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace;
      font-size: 12px;
      font-weight: 700;
      letter-spacing: 0.16em;
      padding: 5px 14px;
      border-radius: 999px;
      border: 1px solid var(--border);
      background: var(--surface-2);
      color: var(--ready);
      transition: all 0.25s ease;
    }

    body[data-state="ON"] .state-badge {
      color: #4ade80;
      border-color: rgba(34, 197, 94, 0.35);
      background: rgba(34, 197, 94, 0.1);
    }

    body[data-state="OFF"] .state-badge {
      color: #fb7185;
      border-color: rgba(244, 63, 94, 0.32);
      background: rgba(244, 63, 94, 0.1);
    }

    .hint {
      font-size: 12px;
      color: var(--muted);
    }

    .actions {
      width: 100%;
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 10px;
      margin-top: 2px;
    }

    .action-btn {
      height: 50px;
      border-radius: 14px;
      border: 1px solid var(--border);
      background: var(--surface-2);
      color: var(--text);
      font-size: 14px;
      font-weight: 600;
      letter-spacing: 0.02em;
      cursor: pointer;
      display: flex;
      align-items: center;
      justify-content: center;
      gap: 8px;
      transition: transform 0.12s ease, background 0.2s ease, border-color 0.2s ease;
    }

    .action-btn:active { transform: scale(0.97); }
    .action-btn:disabled { opacity: 0.6; cursor: wait; }

    .btn-on:hover, .btn-on.active {
      background: rgba(34, 197, 94, 0.14);
      border-color: rgba(34, 197, 94, 0.45);
      color: #86efac;
    }

    .btn-off:hover, .btn-off.active {
      background: rgba(244, 63, 94, 0.14);
      border-color: rgba(244, 63, 94, 0.45);
      color: #fda4af;
    }

    .telemetry {
      display: grid;
      grid-template-columns: 1fr 1fr;
      gap: 10px;
    }

    .stat {
      background: var(--surface);
      border: 1px solid var(--border);
      border-radius: 16px;
      padding: 13px 14px;
      display: flex;
      flex-direction: column;
      gap: 5px;
    }

    .stat-label {
      font-size: 11px;
      text-transform: uppercase;
      letter-spacing: 0.08em;
      color: var(--muted);
    }

    .stat-value {
      font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace;
      font-size: 14px;
      font-weight: 600;
      color: var(--text);
      white-space: nowrap;
      overflow: hidden;
      text-overflow: ellipsis;
    }

    .footer {
      text-align: center;
      font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace;
      font-size: 11px;
      color: var(--muted);
      padding-top: 2px;
    }

    .footer code {
      color: #d4d4d8;
      background: var(--surface);
      padding: 2px 6px;
      border-radius: 6px;
      border: 1px solid var(--border);
    }
  </style>
</head>
<body data-state="READY">
  <main class="app">
    <header class="topbar">
      <div class="brand">
        <span class="brand-tag">ESP32 SMART SWITCH</span>
        <h1 class="brand-title" id="deviceName">Room Light</h1>
      </div>
      <div class="conn-pill" id="connPill">
        <span class="dot"></span>
        <span id="connText">SYNCING</span>
      </div>
    </header>

    <section class="card hero">
      <button class="power-btn" id="toggleBtn" aria-label="Toggle switch" title="Toggle (Space / T)">
        <svg viewBox="0 0 24 24">
          <path d="M12 2v10"></path>
          <path d="M18.36 6.64a9 9 0 1 1-12.73 0"></path>
        </svg>
      </button>

      <div class="state-meta">
        <span class="state-badge" id="stateBadge">READY</span>
        <p class="hint" id="hintText">Tap to flip physical servo switch</p>
      </div>

      <div class="actions">
        <button class="action-btn btn-on" id="onBtn">Turn ON</button>
        <button class="action-btn btn-off" id="offBtn">Turn OFF</button>
      </div>
    </section>

    <section class="telemetry">
      <div class="stat">
        <span class="stat-label">Wi-Fi Signal</span>
        <span class="stat-value" id="rssiVal">-- dBm</span>
      </div>
      <div class="stat">
        <span class="stat-label">Address</span>
        <span class="stat-value" id="ipVal">--</span>
      </div>
      <div class="stat">
        <span class="stat-label">Uptime</span>
        <span class="stat-value" id="uptimeVal">0s</span>
      </div>
      <div class="stat">
        <span class="stat-label">Switch Cycles</span>
        <span class="stat-value" id="togglesVal">0</span>
      </div>
    </section>

    <footer class="footer">
      <code>Space</code> toggle &middot; <code>1</code> on &middot; <code>0</code> off
    </footer>
  </main>

  <script>
    const els = {
      body: document.body,
      deviceName: document.getElementById('deviceName'),
      connPill: document.getElementById('connPill'),
      connText: document.getElementById('connText'),
      toggleBtn: document.getElementById('toggleBtn'),
      onBtn: document.getElementById('onBtn'),
      offBtn: document.getElementById('offBtn'),
      stateBadge: document.getElementById('stateBadge'),
      hintText: document.getElementById('hintText'),
      rssiVal: document.getElementById('rssiVal'),
      ipVal: document.getElementById('ipVal'),
      uptimeVal: document.getElementById('uptimeVal'),
      togglesVal: document.getElementById('togglesVal')
    };

    let busyRequest = false;

    function formatUptime(sec) {
      sec = Number(sec) || 0;
      const d = Math.floor(sec / 86400);
      const h = Math.floor((sec % 86400) / 3600);
      const m = Math.floor((sec % 3600) / 60);
      const s = sec % 60;
      if (d > 0) return `${d}d ${h}h ${m}m`;
      if (h > 0) return `${h}h ${m}m ${s}s`;
      if (m > 0) return `${m}m ${s}s`;
      return `${s}s`;
    }

    function signalLabel(rssi) {
      if (rssi >= -55) return 'Excellent';
      if (rssi >= -68) return 'Good';
      if (rssi >= -78) return 'Fair';
      return 'Weak';
    }

    function setConnection(status, label) {
      els.connPill.classList.remove('offline', 'syncing');
      if (status) els.connPill.classList.add(status);
      els.connText.textContent = label;
    }

    function applyStatus(data) {
      const state = data.state || 'READY';
      els.body.setAttribute('data-state', state);
      els.stateBadge.textContent = data.busy ? 'ACTUATING...' : state;
      els.deviceName.textContent = data.device || 'Room Light';
      document.title = `${state} · ${data.device || 'Smart Switch'}`;

      els.onBtn.classList.toggle('active', state === 'ON');
      els.offBtn.classList.toggle('active', state === 'OFF');
      els.toggleBtn.classList.toggle('actuating', Boolean(data.busy));

      els.hintText.textContent = data.busy
        ? 'Servo moving & returning to neutral...'
        : state === 'READY'
          ? 'Tap to flip physical servo switch'
          : `Last command: ${state}`;

      if (typeof data.rssi === 'number' && data.rssi < 0) {
        els.rssiVal.textContent = `${data.rssi} dBm (${signalLabel(data.rssi)})`;
      } else {
        els.rssiVal.textContent = '-- dBm';
      }
      els.ipVal.textContent = data.ip || '--';
      if (data.hostname) els.ipVal.title = `http://${data.hostname}`;
      els.uptimeVal.textContent = formatUptime(data.uptimeSec);
      els.togglesVal.textContent = String(data.toggles ?? 0);
      setConnection('', 'ONLINE');
    }

    async function fetchStatus() {
      if (busyRequest) return;
      try {
        const res = await fetch('/api/status', { cache: 'no-store' });
        if (!res.ok) throw new Error('HTTP ' + res.status);
        const data = await res.json();
        applyStatus(data);
      } catch (err) {
        setConnection('offline', 'OFFLINE');
      }
    }

    async function sendCommand(mode) {
      if (busyRequest) return;
      busyRequest = true;
      setConnection('syncing', 'FLIPPING');
      if (navigator.vibrate) navigator.vibrate(18);

      els.toggleBtn.disabled = true;
      els.onBtn.disabled = true;
      els.offBtn.disabled = true;

      try {
        const res = await fetch('/api/switch?state=' + encodeURIComponent(mode), {
          method: 'POST',
          cache: 'no-store'
        });
        if (!res.ok) throw new Error('HTTP ' + res.status);
        const data = await res.json();
        applyStatus(data);
        setTimeout(fetchStatus, 850);
      } catch (err) {
        setConnection('offline', 'RETRY');
      } finally {
        busyRequest = false;
        els.toggleBtn.disabled = false;
        els.onBtn.disabled = false;
        els.offBtn.disabled = false;
      }
    }

    els.toggleBtn.addEventListener('click', () => sendCommand('toggle'));
    els.onBtn.addEventListener('click', () => sendCommand('on'));
    els.offBtn.addEventListener('click', () => sendCommand('off'));

    document.addEventListener('keydown', (e) => {
      if (e.target.tagName === 'INPUT' || e.target.tagName === 'TEXTAREA') return;
      if (e.code === 'Space' || e.key === 't' || e.key === 'T') {
        e.preventDefault();
        sendCommand('toggle');
      } else if (e.key === '1') {
        sendCommand('on');
      } else if (e.key === '0') {
        sendCommand('off');
      }
    });

    fetchStatus();
    setInterval(fetchStatus, 3000);
  </script>
</body>
</html>
)rawliteral";
