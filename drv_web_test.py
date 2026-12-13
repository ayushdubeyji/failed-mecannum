import asyncio
import json
import threading
import time
from typing import Optional

import serial
import serial.tools.list_ports
import uvicorn
from fastapi import FastAPI, WebSocket, WebSocketDisconnect
from fastapi.responses import HTMLResponse

app = FastAPI(title="RP2040 Wired DRV8833 Tester")

ser_lock = threading.RLock()
ser_conn: Optional[serial.Serial] = None
connected_port: Optional[str] = None
last_rx_line: str = "Not connected"
last_rx_ts: float = 0.0
wheel_state = [0, 0, 0, 0]
stop_flag = False


def list_ports_info():
    out = []
    for p in serial.tools.list_ports.comports():
        out.append({
            "device": p.device,
            "desc": p.description or "",
            "vid": hex(p.vid) if p.vid else "",
            "pid": hex(p.pid) if p.pid else "",
            "is_pico": (p.vid == 0x2E8A),
        })
    return out


def open_port(port_name: str):
    global ser_conn, connected_port, last_rx_line
    close_port()
    with ser_lock:
        s = serial.Serial(port_name, 115200, timeout=0.2, write_timeout=0.2)
        s.dtr = True
        s.rts = False
        ser_conn = s
        connected_port = port_name
        last_rx_line = f"Opened {port_name}"
    return True


def close_port():
    global ser_conn, connected_port
    with ser_lock:
        if ser_conn is not None:
            try:
                ser_conn.write(b"S\n")
                ser_conn.close()
            except Exception:
                pass
        ser_conn = None
        connected_port = None


def send_cmd(cmd: str):
    global last_rx_line
    need_close = False
    with ser_lock:
        if ser_conn is None or not ser_conn.is_open:
            return False
        try:
            ser_conn.write((cmd.strip() + "\n").encode("ascii"))
            return True
        except Exception as e:
            last_rx_line = f"TX Error: {e}"
            need_close = True
    if need_close:
        close_port()
    return False


def serial_reader_loop():
    global last_rx_line, last_rx_ts, wheel_state
    while not stop_flag:
        conn = None
        with ser_lock:
            conn = ser_conn
        if conn is not None and conn.is_open:
            try:
                raw = conn.readline()
                if raw:
                    line = raw.decode("utf-8", errors="ignore").strip()
                    if line:
                        last_rx_line = line
                        last_rx_ts = time.time()
                        if line.startswith(("STAT,", "ACK,")):
                            parts = line.split(",")
                            if len(parts) == 5:
                                wheel_state = [int(parts[1]), int(parts[2]), int(parts[3]), int(parts[4])]
            except Exception as e:
                last_rx_line = f"RX Error: {e}"
                close_port()
        else:
            # Auto-connect to RP2040 Pico if plugged in
            for p in serial.tools.list_ports.comports():
                if p.vid == 0x2E8A:
                    try:
                        open_port(p.device)
                        break
                    except Exception:
                        pass
            time.sleep(0.5)


HTML_PAGE = """<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>RP2040 Wired DRV8833 Motor Tester</title>
<style>
  body { font-family: system-ui, -apple-system, sans-serif; background:#0b1120; color:#e2e8f0; margin:0; padding:16px; }
  .wrap { max-width:960px; margin:0 auto; display:grid; gap:14px; }
  .card { background:#111827; border:1px solid #1e293b; border-radius:12px; padding:14px; }
  h1 { margin:0 0 8px; font-size:1.25rem; color:#38bdf8; }
  h2 { margin:0 0 10px; font-size:0.95rem; color:#94a3b8; text-transform:uppercase; letter-spacing:.05em; }
  .row { display:flex; gap:8px; flex-wrap:wrap; align-items:center; }
  select, button { background:#1e293b; color:#e2e8f0; border:1px solid #334155; border-radius:8px; padding:8px 12px; cursor:pointer; font-weight:600; }
  button:hover { border-color:#38bdf8; }
  .btn-go { background:#065f46; border-color:#10b981; }
  .btn-rev { background:#78350f; border-color:#f59e0b; }
  .btn-stop { background:#991b1b; border-color:#ef4444; color:#fff; width:100%; padding:12px; font-size:1.05rem; }
  .grid4 { display:grid; grid-template-columns:repeat(auto-fit,minmax(200px,1fr)); gap:10px; }
  .wheel { background:#0f172a; border:1px solid #1e293b; border-radius:10px; padding:10px; }
  .pad { display:grid; grid-template-columns:repeat(3,96px); gap:8px; justify-content:center; margin:10px 0; }
  .pad button { height:56px; font-size:0.85rem; }
  .mono { font-family: ui-monospace, monospace; font-size:0.85rem; }
  .badge { padding:3px 9px; border-radius:999px; font-size:0.78rem; font-weight:700; }
  .ok { background:rgba(16,185,129,.2); color:#34d399; border:1px solid #10b981; }
  .off { background:rgba(239,68,68,.2); color:#f87171; border:1px solid #ef4444; }
</style>
</head>
<body>
<div class="wrap">
  <div class="card">
    <div class="row" style="justify-content:space-between;">
      <h1>RP2040 Wired DRV8833 Motor Tester</h1>
      <span id="conn-badge" class="badge off">DISCONNECTED</span>
    </div>
    <div class="row">
      <select id="port-sel"></select>
      <button onclick="refreshPorts()">Refresh</button>
      <button class="btn-go" onclick="connectPort()">Connect</button>
      <button onclick="disconnectPort()">Disconnect</button>
      <span class="mono" id="rx-log" style="color:#38bdf8;">--</span>
    </div>
  </div>

  <div class="card">
    <div class="row" style="justify-content:space-between; margin-bottom:10px;">
      <h2 style="margin:0;">Drive Speed &amp; Mecanum Pad (Hold to Run / Release Stops)</h2>
      <div class="row">
        <span>Speed: <strong id="spd-lbl">60%</strong></span>
        <input id="spd" type="range" min="25" max="100" step="5" value="60" oninput="document.getElementById('spd-lbl').innerText=this.value+'%'">
      </div>
    </div>
    <div class="pad">
      <button onmousedown="holdDrive(-1,1,1,-1)" onmouseup="stopAll()" onmouseleave="stopAll()" ontouchstart="holdDrive(-1,1,1,-1);event.preventDefault()" ontouchend="stopAll()">⟲ Spin L (Q)</button>
      <button class="btn-go" onmousedown="holdDrive(1,1,1,1)" onmouseup="stopAll()" onmouseleave="stopAll()" ontouchstart="holdDrive(1,1,1,1);event.preventDefault()" ontouchend="stopAll()">▲ FWD (W)</button>
      <button onmousedown="holdDrive(1,-1,-1,1)" onmouseup="stopAll()" onmouseleave="stopAll()" ontouchstart="holdDrive(1,-1,-1,1);event.preventDefault()" ontouchend="stopAll()">⟳ Spin R (E)</button>
      <button onmousedown="holdDrive(-1,1,-1,1)" onmouseup="stopAll()" onmouseleave="stopAll()" ontouchstart="holdDrive(-1,1,-1,1);event.preventDefault()" ontouchend="stopAll()">◀ Strafe L (A)</button>
      <button style="background:#991b1b;border-color:#ef4444;" onclick="stopAll()">STOP</button>
      <button onmousedown="holdDrive(1,-1,1,-1)" onmouseup="stopAll()" onmouseleave="stopAll()" ontouchstart="holdDrive(1,-1,1,-1);event.preventDefault()" ontouchend="stopAll()">▶ Strafe R (D)</button>
      <div></div>
      <button class="btn-rev" onmousedown="holdDrive(-1,-1,-1,-1)" onmouseup="stopAll()" onmouseleave="stopAll()" ontouchstart="holdDrive(-1,-1,-1,-1);event.preventDefault()" ontouchend="stopAll()">▼ BACK (S)</button>
      <div></div>
    </div>
    <button class="btn-stop" onclick="stopAll()">STOP ALL MOTORS (SPACE)</button>
  </div>

  <div class="card">
    <h2>Individual Wheel Test (Verify Each DRV8833 Channel)</h2>
    <div class="grid4" id="wheels"></div>
  </div>
</div>
<script>
const WHEEL_META = [
  {id:0, name:"FL (Front-Left)", pins:"GP9 FWD / GP8 BCK (DRV-L IN2/IN1)"},
  {id:1, name:"FR (Front-Right)", pins:"GP12 FWD / GP13 BCK (DRV-R IN1/IN2)"},
  {id:2, name:"RL (Rear-Left)", pins:"GP11 FWD / GP10 BCK (DRV-L IN4/IN3)"},
  {id:3, name:"RR (Rear-Right)", pins:"GP14 FWD / GP15 BCK (DRV-R IN3/IN4)"}
];
document.getElementById('wheels').innerHTML = WHEEL_META.map(w => `
  <div class="wheel">
    <div style="font-weight:700;">${w.name}</div>
    <div class="mono" style="color:#64748b;font-size:.75rem;margin-bottom:8px;">${w.pins}</div>
    <div class="row">
      <button class="btn-go" onmousedown="holdWheel(${w.id},1)" onmouseup="stopAll()" onmouseleave="stopAll()" ontouchstart="holdWheel(${w.id},1);event.preventDefault()" ontouchend="stopAll()">FWD</button>
      <button class="btn-rev" onmousedown="holdWheel(${w.id},-1)" onmouseup="stopAll()" onmouseleave="stopAll()" ontouchstart="holdWheel(${w.id},-1);event.preventDefault()" ontouchend="stopAll()">REV</button>
      <button onclick="stopAll()">OFF</button>
      <span class="mono" id="wval-${w.id}">0%</span>
    </div>
  </div>
`).join('');

let ws = null;
let holdTimer = null;
let activeCmd = null;

function spd() { return parseInt(document.getElementById('spd').value, 10); }
function sendCmd(cmd) {
  if (ws && ws.readyState === 1) ws.send(JSON.stringify({cmd}));
  else fetch('/api/cmd?cmd=' + encodeURIComponent(cmd), {method:'POST'});
}
function holdDrive(fl, fr, rl, rr) {
  const s = spd();
  activeCmd = `D,${fl*s},${fr*s},${rl*s},${rr*s}`;
  startHold();
}
function holdWheel(id, dir) {
  activeCmd = `W,${id},${dir*spd()}`;
  startHold();
}
function startHold() {
  if (holdTimer) clearInterval(holdTimer);
  if (activeCmd) sendCmd(activeCmd);
  holdTimer = setInterval(() => { if (activeCmd) sendCmd(activeCmd); }, 150);
}
function stopAll() {
  activeCmd = null;
  if (holdTimer) { clearInterval(holdTimer); holdTimer = null; }
  sendCmd('S');
}

async function refreshPorts() {
  const r = await fetch('/api/ports');
  const d = await r.json();
  const sel = document.getElementById('port-sel');
  sel.innerHTML = d.ports.map(p => `<option value="${p.device}">${p.device} - ${p.desc} ${p.is_pico?'[PICO]':''}</option>`).join('');
  if (d.connected) sel.value = d.connected;
}
async function connectPort() {
  const p = document.getElementById('port-sel').value;
  if (!p) return;
  await fetch('/api/connect?port=' + encodeURIComponent(p), {method:'POST'});
}
async function disconnectPort() {
  await fetch('/api/disconnect', {method:'POST'});
}

function initWs() {
  ws = new WebSocket((location.protocol==='https:'?'wss://':'ws://') + location.host + '/ws');
  ws.onmessage = ev => {
    const d = JSON.parse(ev.data);
    const b = document.getElementById('conn-badge');
    b.className = 'badge ' + (d.connected ? 'ok' : 'off');
    b.innerText = d.connected ? ('CONNECTED: ' + d.port) : 'DISCONNECTED';
    document.getElementById('rx-log').innerText = d.last_rx;
    if (d.wheels) d.wheels.forEach((v, i) => {
      const el = document.getElementById('wval-' + i);
      if (el) el.innerText = v + '%';
    });
  };
  ws.onclose = () => setTimeout(initWs, 1000);
}
window.addEventListener('keydown', e => {
  if (e.repeat) return;
  const k = e.key.toLowerCase();
  if (k === ' ') { e.preventDefault(); stopAll(); }
  else if (k === 'w') holdDrive(1,1,1,1);
  else if (k === 's') holdDrive(-1,-1,-1,-1);
  else if (k === 'a') holdDrive(-1,1,-1,1);
  else if (k === 'd') holdDrive(1,-1,1,-1);
  else if (k === 'q') holdDrive(-1,1,1,-1);
  else if (k === 'e') holdDrive(1,-1,-1,1);
});
window.addEventListener('keyup', e => {
  if ('wsadqe'.includes(e.key.toLowerCase())) stopAll();
});
refreshPorts();
initWs();
</script>
</body>
</html>
"""


@app.get("/")
def index():
    return HTMLResponse(HTML_PAGE)


@app.get("/api/ports")
async def api_ports():
    ports = await asyncio.to_thread(list_ports_info)
    return {"ports": ports, "connected": connected_port}


@app.post("/api/connect")
async def api_connect(port: str):
    try:
        await asyncio.to_thread(open_port, port)
        return {"ok": True, "port": port}
    except Exception as e:
        return {"ok": False, "error": str(e)}


@app.post("/api/disconnect")
async def api_disconnect():
    await asyncio.to_thread(close_port)
    return {"ok": True}


@app.post("/api/cmd")
async def api_cmd(cmd: str):
    ok = await asyncio.to_thread(send_cmd, cmd)
    return {"ok": ok}


@app.websocket("/ws")
async def ws_endpoint(ws: WebSocket):
    await ws.accept()

    async def sender():
        while True:
            await ws.send_text(json.dumps({
                "connected": connected_port is not None,
                "port": connected_port,
                "last_rx": last_rx_line,
                "wheels": wheel_state,
            }))
            await asyncio.sleep(0.15)

    task = asyncio.create_task(sender())
    try:
        while True:
            msg = await ws.receive_text()
            data = json.loads(msg)
            if "cmd" in data:
                await asyncio.to_thread(send_cmd, data["cmd"])
    except WebSocketDisconnect:
        pass
    finally:
        task.cancel()


@app.on_event("startup")
def on_startup():
    t = threading.Thread(target=serial_reader_loop, daemon=True)
    t.start()


if __name__ == "__main__":
    uvicorn.run(app, host="0.0.0.0", port=8095)
