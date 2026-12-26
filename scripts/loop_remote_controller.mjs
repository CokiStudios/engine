import http from 'http';
import fs from 'fs';
import path from 'path';
import os from 'os';
import { exec } from 'child_process';
import { fileURLToPath } from 'url';

const __filename = fileURLToPath(import.meta.url);
const __dirname = path.dirname(__filename);
const ENGINE_ROOT = path.resolve(__dirname, '..');
const FORKBOT_LOOP_PATH = path.join(ENGINE_ROOT, 'samples', 'forkbot_story.loop');

function readForkbotScript() {
    try {
        if (fs.existsSync(FORKBOT_LOOP_PATH)) return fs.readFileSync(FORKBOT_LOOP_PATH, 'utf8');
    } catch (e) {}
    return '// forkbot_story.loop';
}

function captureScreen() {
    return new Promise((resolve) => {
        const outPath = '/tmp/macos_screen.jpg';
        exec(`screencapture -x -C -t jpg ${outPath}`, (err) => {
            if (!err && fs.existsSync(outPath)) resolve(fs.readFileSync(outPath));
            else resolve(null);
        });
    });
}

function renderHTML() {
    const code = readForkbotScript();
    return `<!DOCTYPE html>
<html lang="es">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
<title>Looping Remote Controller 120 FPS</title>
<style>
  * { box-sizing: border-box; margin:0; padding:0; }
  body { background: #060911; color: #f8fafc; font-family: system-ui, sans-serif; display: flex; flex-direction: column; min-height: 100vh; }
  header { background: #0c1220; border-bottom: 1px solid #1e293b; padding: 10px 18px; display: flex; justify-content: space-between; align-items: center; flex-wrap: wrap; gap: 8px; }
  .badge { background: #1e293b; color: #94a3b8; padding: 4px 10px; border-radius: 8px; font-size: 12px; font-weight: 600; border: 1px solid #334155; }
  .badge.fps { color: #4ade80; border-color: #22c55e; font-weight: 800; }
  .badge.live { color: #38bdf8; border-color: #0284c7; }
  main { flex: 1; display: grid; grid-template-columns: 1fr 440px; gap: 14px; padding: 14px; max-width: 1500px; margin: 0 auto; width: 100%; }
  @media(max-width: 1024px) { main { grid-template-columns: 1fr; } }
  .stage-box { background: #030712; border: 1px solid #1e293b; border-radius: 12px; padding: 10px; box-shadow: 0 16px 40px rgba(0,0,0,0.85); position: relative; }
  canvas { display: block; width: 100%; border-radius: 10px; background: #050811; }
  .toolbar { display: flex; justify-content: space-between; align-items: center; margin-top: 8px; flex-wrap: wrap; gap: 8px; }
  button { background: #1e293b; color: #f8fafc; border: 1px solid #334155; padding: 6px 12px; border-radius: 7px; font-size: 12px; font-weight: 700; cursor: pointer; }
  button:hover { background: #0284c7; }
  button.active { background: #0284c7; color: #fff; }
  textarea { width: 100%; height: 230px; background: #050811; color: #38bdf8; border: 1px solid #1e293b; border-radius: 8px; padding: 10px; font-family: monospace; font-size: 11px; resize: vertical; outline: none; }
  .term { background: #020617; border: 1px solid #1e293b; border-radius: 8px; padding: 8px; font-family: monospace; font-size: 11px; color: #a5f3fc; height: 130px; overflow-y: auto; white-space: pre-wrap; }
  .presets { display: grid; grid-template-columns: repeat(auto-fit, minmax(170px, 1fr)); gap: 8px; margin-top: 10px; }
  .p-btn { background: #0f172a; border: 1px solid #1e293b; border-radius: 8px; padding: 8px; cursor: pointer; text-align: left; }
  .p-btn:hover { background: #1e293b; border-color: #38bdf8; }
  #screen-preview { width: 100%; border-radius: 6px; border: 1px solid #334155; margin-top: 6px; max-height: 140px; object-fit: contain; background: #000; }
</style>
</head>
<body>
<header>
  <div style="font-weight:800;color:#38bdf8;font-size:14px;">⚡ Looping 120 FPS Controller & Mac Live Monitor</div>
  <div style="display:flex;gap:8px;">
    <div class="badge live">🟢 Conectado vía Cloudflare Tunnel</div>
    <div class="badge fps" id="fps-badge">🚀 120.0 FPS (8.33ms)</div>
    <div class="badge" id="ping-badge">⚡ Ping: 1.0ms</div>
  </div>
</header>
<main>
  <div>
    <div class="stage-box">
      <canvas id="game-canvas" width="760" height="440"></canvas>
      <div class="toolbar">
        <div style="display:flex;gap:6px;">
          <button id="btn-fps" class="active">⚡ 120 FPS Sub-stepping</button>
          <button id="btn-bullet">⏱ [C] Bullet-Time</button>
          <button id="btn-3d" class="active">🌐 [V] Capa 3D</button>
          <button onclick="document.getElementById('game-canvas').requestFullscreen()">⛶ Fullscreen</button>
        </div>
        <span id="em-box" style="font-family:monospace;font-size:11px;color:#fde047;">E_m = 1221.1 J</span>
      </div>
    </div>
    <div class="presets">
      <div class="p-btn" onclick="warpPreset(0)"><strong style="color:#38bdf8;">▶ 1. Lab Hello!</strong><br><small style="color:#94a3b8;">1.0G (g=980) · Escape</small></div>
      <div class="p-btn" onclick="warpPreset(1)"><strong style="color:#a855f7;">▶ 2. Singularidad</strong><br><small style="color:#94a3b8;">0.36G (g=353) · Agujero Negro</small></div>
      <div class="p-btn" onclick="warpPreset(2)"><strong style="color:#f97316;">▶ 3. Mundo Roto</strong><br><small style="color:#94a3b8;">0.90G (g=880) · Escombros</small></div>
      <div class="p-btn" onclick="warpPreset(3)"><strong style="color:#ef4444;">▶ 4. Coliseo Titán</strong><br><small style="color:#94a3b8;">1.0G · 760 Golpes vs. Boss</small></div>
    </div>
  </div>
  <div style="display:flex;flex-direction:column;gap:10px;">
    <div style="background:#0f172a;border:1px solid #1e293b;border-radius:10px;padding:10px;">
      <div style="display:flex;justify-content:space-between;margin-bottom:8px;">
        <strong style="color:#38bdf8;font-size:12px;">⚙️ Código (.loop) en la Mac</strong>
        <button id="btn-compile" style="background:#0284c7;">⚡ Compilar C++ en Mac</button>
      </div>
      <textarea id="editor">${code.replace(/</g, '&lt;').replace(/>/g, '&gt;')}</textarea>
    </div>
    <div style="background:#0f172a;border:1px solid #1e293b;border-radius:10px;padding:10px;">
      <strong style="color:#38bdf8;font-size:12px;display:block;margin-bottom:4px;">📟 Salida del Compilador Nativo (Darwin arm64)</strong>
      <div class="term" id="term">[CONEXIÓN] Vinculado con Mac mini a 120Hz. Pulsa 'Compilar C++ en Mac' para validar en caliente.</div>
      <strong style="color:#c084fc;font-size:12px;display:block;margin-top:8px;">🖥️ Escritorio de macOS en Vivo</strong>
      <img id="screen-preview" src="/api/screen" alt="Pantalla Mac" />
    </div>
  </div>
</main>
<script>
const canvas = document.getElementById("game-canvas");
const ctx = canvas.getContext("2d", { alpha: false, desynchronized: true });
const term = document.getElementById("term");
const fpsBadge = document.getElementById("fps-badge");
const pingBadge = document.getElementById("ping-badge");
const emBox = document.getElementById("em-box");
const screenImg = document.getElementById("screen-preview");

function refreshScreen() { screenImg.src = "/api/screen?t=" + performance.now(); }
screenImg.onload = () => setTimeout(refreshScreen, 300);
screenImg.onerror = () => setTimeout(refreshScreen, 1000);

setInterval(async () => {
  const t0 = performance.now();
  try {
    await fetch("/api/status");
    pingBadge.textContent = "⚡ Ping: " + (performance.now() - t0).toFixed(1) + "ms";
  } catch(e) {}
}, 2500);

const state = {
  g: 980, kf: 0.82, ts: 1.0, show3D: true, camX: 0,
  p: { x: 60, y: 280, vx: 0, vy: 0, w: 28, h: 36, hp: 100, grounded: false, facing: 1, dashCd: 0, shield: 0, cpX: 60, cpY: 280 },
  keys: {}, bullets: [], eBullets: [],
  plats: [
    { x: 0, y: 390, w: 780, h: 50, c: "#1e293b" }, { x: 160, y: 310, w: 120, h: 16, c: "#334155" },
    { x: 330, y: 250, w: 130, h: 16, c: "#334155" }, { x: 520, y: 200, w: 150, h: 16, c: "#334155" },
    { x: 800, y: 390, w: 920, h: 50, c: "#1e1b4b" }, { x: 1150, y: 280, w: 150, h: 16, c: "#4c1d95" },
    { x: 1420, y: 220, w: 140, h: 16, c: "#4c1d95" }, { x: 1740, y: 390, w: 800, h: 50, c: "#27171c" },
    { x: 1860, y: 300, w: 120, h: 16, c: "#7c2d12" }, { x: 2220, y: 230, w: 160, h: 16, c: "#7c2d12" },
    { x: 2540, y: 390, w: 660, h: 50, c: "#31101c" }, { x: 2660, y: 285, w: 110, h: 16, c: "#7f1d1d" }
  ],
  maglevs: [{ x: 980, y: 240, w: 95, h: 14, by: 240, amp: 70, spd: 2.2, c: "#a855f7" }],
  gz: [{ x: 800, y: 40, w: 920, h: 350, sc: 0.36 }],
  boss: { n: "TITÁN BLUELINE", x: 2880, y: 314, w: 58, h: 76, vx: 110, hp: 450, max: 450, t: 0 },
  s3d: [
    { t: "cube", x: 380, y: 165, sz: 65, c: "#38bdf8", rot: 0, spd: 0.9 },
    { t: "pyr", x: 1220, y: 155, sz: 80, c: "#a855f7", rot: 0, spd: 1.2 },
    { t: "cube", x: 2860, y: 150, sz: 85, c: "#ef4444", rot: 0, spd: 1.5 }
  ]
};

const presets = [
  { x: 60, y: 280, g: 980, kf: 0.82 },
  { x: 830, y: 240, g: 353, kf: 0.90 },
  { x: 1780, y: 250, g: 880, kf: 0.78 },
  { x: 2560, y: 260, g: 980, kf: 0.85 }
];
window.warpPreset = idx => {
  const pr = presets[idx];
  state.p.x = pr.x; state.p.y = pr.y; state.p.vx = 0; state.p.vy = 0;
  state.g = pr.g; state.kf = pr.kf;
};

window.onkeydown = e => {
  state.keys[e.code] = true;
  if (["Space", "ArrowUp", "ArrowDown", "ArrowLeft", "ArrowRight"].includes(e.code)) e.preventDefault();
  if (e.code === "KeyC") state.ts = state.ts < 0.9 ? 1.0 : 0.45;
  if (e.code === "KeyV") state.show3D = !state.show3D;
  if (e.code === "KeyX") state.bullets.push({ x: state.p.x + (state.p.facing > 0 ? 30 : -8), y: state.p.y + 14, vx: state.p.facing * 580 });
  if ((e.code === "KeyZ" || e.code === "ShiftLeft") && state.p.dashCd <= 0) {
    state.p.vx = state.p.facing * 520; state.p.dashCd = 0.7;
  }
};
window.onkeyup = e => { state.keys[e.code] = false; };

const FIXED_DT = 1 / 120;
let accum = 0, lastT = performance.now(), frames = 0, fTimer = performance.now();

function physics(dt) {
  const p = state.p;
  if (p.dashCd > 0) p.dashCd -= dt;
  if (state.keys["KeyA"] || state.keys["ArrowLeft"]) { p.vx = -250; p.facing = -1; }
  else if (state.keys["KeyD"] || state.keys["ArrowRight"]) { p.vx = 250; p.facing = 1; }
  else { p.vx *= Math.pow(state.kf, dt * 60); }

  let gSc = 1.0;
  state.gz.forEach(z => {
    if (p.x + p.w > z.x && p.x < z.x + z.w && p.y + p.h > z.y && p.y < z.y + z.h) gSc = z.sc;
  });

  if ((state.keys["KeyW"] || state.keys["Space"] || state.keys["ArrowUp"]) && p.grounded) {
    p.vy = -430 * Math.sqrt(gSc < 0.6 ? 0.68 : 1);
    p.grounded = false;
  }

  p.vy += state.g * gSc * dt;
  p.x += p.vx * dt;
  p.y += p.vy * dt;
  p.grounded = false;

  state.plats.forEach(pl => {
    if (p.x + p.w > pl.x && p.x < pl.x + pl.w && p.y + p.h >= pl.y && p.y + p.h <= pl.y + 22 && p.vy >= 0) {
      p.y = pl.y - p.h; p.vy = 0; p.grounded = true;
    }
  });

  state.bullets = state.bullets.filter(b => {
    b.x += b.vx * dt;
    if (state.boss.hp > 0 && b.x > state.boss.x && b.x < state.boss.x + state.boss.w && b.y > state.boss.y && b.y < state.boss.y + state.boss.h) {
      state.boss.hp -= 20; return false;
    }
    return b.x > state.camX - 40 && b.x < state.camX + 800;
  });

  if (p.y > 470) { p.x = p.cpX; p.y = p.cpY; p.vx = 0; p.vy = 0; }
}

function loop(now) {
  const delta = Math.min(0.06, (now - lastT) / 1000);
  lastT = now;
  accum += delta * state.ts;

  while (accum >= FIXED_DT) {
    physics(FIXED_DT);
    accum -= FIXED_DT;
  }

  frames++;
  if (now - fTimer >= 1000) {
    fpsBadge.textContent = "🚀 " + frames + ".0 FPS (" + (1000 / frames).toFixed(2) + "ms)";
    frames = 0; fTimer = now;
  }

  const p = state.p;
  state.camX += (Math.max(0, Math.min(3200 - canvas.width, p.x - canvas.width * 0.38)) - state.camX) * 0.16;

  const h = Math.max(0, 390 - (p.y + p.h));
  emBox.textContent = "E_m = " + (1.0 * state.g * (state.kf + h / 100)).toFixed(1) + " J (120Hz Tick)";

  ctx.fillStyle = "#050811";
  ctx.fillRect(0, 0, canvas.width, canvas.height);

  ctx.save();
  ctx.translate(-state.camX, 0);

  state.plats.forEach(pl => { ctx.fillStyle = pl.c; ctx.fillRect(pl.x, pl.y, pl.w, pl.h); });
  ctx.fillStyle = "#38bdf8";
  state.bullets.forEach(b => { ctx.beginPath(); ctx.arc(b.x, b.y, 5, 0, Math.PI * 2); ctx.fill(); });

  if (state.boss.hp > 0) {
    ctx.fillStyle = "#7f1d1d"; ctx.fillRect(state.boss.x, state.boss.y, state.boss.w, state.boss.h);
    ctx.fillStyle = "#ef4444"; ctx.fillRect(state.boss.x, state.boss.y - 10, state.boss.w * (state.boss.hp / state.boss.max), 5);
  }

  ctx.fillStyle = p.dashCd > 0.4 ? "#fde047" : "#e2e8f0";
  ctx.fillRect(p.x, p.y, p.w, p.h);
  ctx.restore();

  requestAnimationFrame(loop);
}

requestAnimationFrame(loop);

document.getElementById("btn-compile").onclick = async () => {
  const code = document.getElementById("editor").value;
  term.textContent = "[MAC MINI] Compilando con /opt/homebrew/bin/looping...";
  try {
    const res = await fetch("/api/run", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ code })
    });
    const d = await res.json();
    term.textContent = d.stdout + "\n[TIEMPO] " + d.durationMs + "ms";
  } catch(e) {
    term.textContent = "Error de red: " + e.message;
  }
};
</script>
</body>
</html>`;
}

function handleRequest(req, res) {
    res.setHeader('Access-Control-Allow-Origin', '*');
    res.setHeader('Access-Control-Allow-Methods', 'GET, POST, OPTIONS');
    res.setHeader('Access-Control-Allow-Headers', 'Content-Type');

    if (req.method === 'OPTIONS') { res.writeHead(204); res.end(); return; }

    const url = new URL(req.url, `http://${req.headers.host}`);
    if (url.pathname === '/' || url.pathname === '/index.html') {
        res.writeHead(200, { 'Content-Type': 'text/html; charset=utf-8' });
        res.end(renderHTML());
        return;
    }

    if (url.pathname === '/api/screen') {
        captureScreen().then(buf => {
            if (buf) {
                res.writeHead(200, { 'Content-Type': 'image/jpeg', 'Cache-Control': 'no-cache' });
                res.end(buf);
            } else {
                res.writeHead(500); res.end('Error screen');
            }
        });
        return;
    }

    if (url.pathname === '/api/status') {
        res.writeHead(200, { 'Content-Type': 'application/json' });
        res.end(JSON.stringify({ status: 'online', host: os.hostname(), fps: 120 }));
        return;
    }

    if (url.pathname === '/api/run' && req.method === 'POST') {
        let body = '';
        req.on('data', c => body += c);
        req.on('end', () => {
            try {
                const { code } = JSON.parse(body);
                const tmp = path.join(os.tmpdir(), `run_${Date.now()}.loop`);
                fs.writeFileSync(tmp, code, 'utf8');
                const t0 = performance.now();
                exec(`/opt/homebrew/bin/looping ${tmp}`, (err, stdout, stderr) => {
                    const durationMs = (performance.now() - t0).toFixed(2);
                    try { fs.unlinkSync(tmp); } catch(e) {}
                    res.writeHead(200, { 'Content-Type': 'application/json' });
                    res.end(JSON.stringify({ success: !err, durationMs, stdout: stdout || stderr }));
                });
            } catch(e) {
                res.writeHead(400, { 'Content-Type': 'application/json' });
                res.end(JSON.stringify({ error: e.message }));
            }
        });
        return;
    }

    res.writeHead(404);
    res.end('Not found');
}

// Iniciar en ambos puertos (7890 y 7895) para asegurar enlace con Cloudflare
http.createServer(handleRequest).listen(7890, '0.0.0.0');
http.createServer(handleRequest).listen(7895, '0.0.0.0');

console.log('⚡ [LOOPING CONTROLLER] Servidor 120 FPS y Monitor activo en los puertos 7890 y 7895.');
