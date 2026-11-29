#pragma once
#include <pgmspace.h>

const char WEB_UI_HTML [] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
 <meta charset="UTF-8" />
 <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no" />
 <title> ElevonFC 550 Config portal </title>
 <style>
   :root {
      --bg: #0f172a;
      --card: #1e293b;
      --accent: #38bdf8;
      --ok: #22c55e;
      --warn: #f59e0b;
      --danger: #ef4444;
      --text: #f1f5f9;
      --muted: #94a3b8;
}  
*{ box-sizing: border-box; font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, sans-serif; }
    body { margin: 0; padding: 14px; background: var(--bg); color: var(--text); }
    .wrap { max-width: 540px; margin: 0 auto; }
    header { display: flex; justify-content: space-between; align-items: center; margin-bottom: 14px; }
    h1 { font-size: 1.25rem; margin: 0; letter-spacing: 0.4px; }
   .badge {padding: 4px 10px; border-radius: 999px; font-size: 0.72rem; font-weight: 700; background: #7f1d1d; color: #fecaca; border: 1px solid var(--danger);}
   .card { background: var(--card); border-radius: 12px; padding: 14px; margin-bottom: 12px; border: 1px solid #334155;}
   .card h2{ font-size: 0.95rem; margin: 0 0 12px 0; color: var(--accent); text-transform: uppercase; letter-spacing: 0.6px;}
    .grid-3 { display: grid; grid-template-columns: repeat(3, 1fr); gap: 8px; text-align: center; }
    .stat { background: #0f172a; padding: 10px 6px; border-radius: 8px; }
    .stat .lbl { font-size: 0.72rem; color: var(--muted); display: block; }
    .stat .val { font-size: 1.15rem; font-weight: 700; margin-top: 2px; display: block; }
    .ctrl { margin-bottom: 14px; }
    .ctrl-head { display: flex; justify-content: space-between; font-size: 0.88rem; margin-bottom: 6px; }
    .ctrl-ends { display: flex; justify-content: space-between; font-size: 0.72rem; color: var(--muted); margin-top: 2px; }
    input[type="range"] { width: 100%; accent-color: var(--accent); height: 24px; cursor: pointer; }
    .row { display: flex; gap: 8px; flex-wrap: wrap; align-items: center; }
    .btn { flex: 1; padding: 11px 12px; border: none; border-radius: 8px; font-weight: 700; font-size: 0.88rem; cursor: pointer; color: #0f172a; background: var(--accent); }
    .btn:active { transform: scale(0.98); }
    .btn-ok { background: var(--ok); }
    .btn-warn { background: var(--warn); }
    .btn-danger { background: var(--danger); color: #fff; }
    .btn-ghost { background: #334155; color: var(--text); }
    .pid-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 10px; }
    .pid-box { background: #0f172a; padding: 8px 10px; border-radius: 8px; }
    .pid-box label { font-size: 0.75rem; color: var(--muted); display: block; margin-bottom: 4px; }
    .pid-box input { width: 100%; background: #1e293b; border: 1px solid #475569; color: var(--text); padding: 6px 8px; border-radius: 6px; font-size: 0.95rem; }
    .toggle-row { display: flex; justify-content: space-between; align-items: center; margin-top: 6px; font-size: 0.84rem; color: var(--muted); }
    #toast { position: fixed; bottom: 16px; left: 50%; transform: translateX(-50%); background: #020617; border: 1px solid var(--accent); color: var(--text); padding: 10px 18px; border-radius: 999px; font-size: 0.85rem; opacity: 0; pointer-events: none; transition: opacity 0.25s; }
    #toast.show { opacity: 1; } 

    .hz-box { width: 140px; height: 140px; margin: 0 auto 12px; border-radius: 50%; border: 2px solid var(--accent); overflow: hidden; position: relative; background: #0284c7; }
    .hz-plane { width: 240px; height: 240px; position: absolute; left: -50px; top: -50px; transition: transform 0.1s linear; }
    .hz-sky { height: 50%; background: #0284c7; }
    .hz-gnd { height: 50%; background: #92400e; border-top: 2px solid #fff; }
    .hz-mark { position: absolute; top: 50%; left: 50%; width: 46px; height: 4px; margin: -2px 0 0 -23px; background: var(--warn); border-radius: 2px; z-index: 2; }
    .rc-row { display: grid; grid-template-columns: 76px 1fr 44px; align-items: center; gap: 8px; margin-bottom: 6px; font-size: 0.78rem; color: var(--muted); }
    .rc-bar { height: 8px; background: #0f172a; border-radius: 4px; overflow: hidden; }
    .rc-fill { height: 100%; width: 50%; background: var(--accent); transition: width 0.1s linear; }

    </style>
    </head>

    <body>
    <div class="wrap">
    <header>
    <h1> ElevonFC 550 <span style="font-size:0.75rem;color:var(--muted);">v2.5</span>
    </h1>
    <span class="badge">MOTOR LOCKED (1000us)</span>
     </header>

     <!-- Live TELEMETRY -->
     <div class="card">
     <h2>Live Telemetry</h2>
     <div class="grid-3">
     <div class="stat"><span class="lbl">ROLL</span><span class="val" id="tRoll">0.0°</span></div>
     <div class="stat"><span class="lbl">PITCH</span><span class="val" id="tPitch">0.0°</span></div>
     <div class="stat"><span class="lbl">BATTERY</span><span class="val" id="tVbat">0.00V</span></div>
     </div>

     <div class="toggle-row" style="margin-top:10px;">
      <span>MPU6050: <strong id="tMpu">--</strong></span>
      <span>CH7 Switch: <strong id="tSw">--</strong></span>
      </div>
      </div>
<!-- Artificial Horizon & RC Monitor -->
    <div class="card">
      <h2>Attitude & RC Channels</h2>
      <div class="hz-box">
        <div class="hz-plane" id="hzPlane">
          <div class="hz-sky"></div>
          <div class="hz-gnd"></div>
        </div>
        <div class="hz-mark"></div>
      </div>
      <div class="rc-row"><span>CH1 Roll</span><div class="rc-bar"><div class="rc-fill" id="rcB0"></div></div><span id="rcV0">1500</span></div>
      <div class="rc-row"><span>CH2 Pitch</span><div class="rc-bar"><div class="rc-fill" id="rcB1"></div></div><span id="rcV1">1500</span></div>
      <div class="rc-row"><span>CH3 Thr</span><div class="rc-bar"><div class="rc-fill" id="rcB2"></div></div><span id="rcV2">1000</span></div>
      <div class="rc-row"><span>CH4 Aux</span><div class="rc-bar"><div class="rc-fill" id="rcB3"></div></div><span id="rcV3">1500</span></div>
      <div class="rc-row"><span>CH5 Mode</span><div class="rc-bar"><div class="rc-fill" id="rcB4"></div></div><span id="rcV4">1000</span></div>
      <div class="rc-row"><span>CH6 Bzr</span><div class="rc-bar"><div class="rc-fill" id="rcB5"></div></div><span id="rcV5">1000</span></div>
      <div class="rc-row"><span>CH7 WiFi</span><div class="rc-bar"><div class="rc-fill" id="rcB6"></div></div><span id="rcV6">1000</span></div>
    </div>

    <!--Servo center and trim -->
    <div class="card">
     <h2>Elevon Alignment and Trim</h2>

     <div class="ctrl">
     <div class="ctrl-head">
     <span>Left Servo Center Position</span>
     <strong id="vLeft">1500 us</strong>
     </div>

     <input type="range" id="sLeft" min="1300" max="1700" value="1500" oninput="onServoSlide()" />
     <div class="ctrl-ends"><span>Downside (1300)</span><span>Neutral (1500)</span><span>Upside (1700)</span></div>
     <div class="toggle-row">
     <span>Left Direction</span>
     <label><input type="checkbox" id="revLeft" onchange="onServoSlide()" /> Reverse</label>
     </div>
     </div>


     <div class="ctrl">
     <div class="ctrl-head">
     <span>Right Servo Center Position</span>
     <strong id="vRight">1500 us</strong>
    </div>
    <input type="range" id="sRight" min="1300" max="1700" value="1500" oninput="onServoSlide()" />
    <div class="ctrl-ends"><span>Downside (1300)</span><span>Neutral (1500)</span><span>Upside (1700)</span></div>
    <div class="toggle-row">
    <span>Right Direction</span>
    <label><input type="checkbox" id="revRight" onchange="onServoSlide()" /> Reverse</label>
    </div>
    </div>

    <div class="ctrl">
    <div class="ctrl-head">
    <span>Flying Wing Reflex (Up Trim)</span>
    <strong id="vReflex">35 us</strong>
    </div>
    <input type="range" id="sReflex" min="0" max="100" value="35" oninput="onServoSlide()"/>
    <div class="ctrl-ends"><span>0 us (Flat)</span><span>50 us</span><span>100 us</span></div>
    </div>

    <div class="row">
    <button class="btn btn-ghost" onclick="centerServos()">Reset Sliders to 1500</button>
    </div>
    </div>

    <!-- MPU6050 Calibration -->
    <div class="card">
    <h2>MPU6050 Level Calibration</h2>
    <p style="font-size:0.82rem;color:var(--muted);margin:0 0 10px 0;">
     Place the ElevonFC 550 flat and motionless on a level surface, then tap Calibrate.
     </p>

     <div class="row">
     <button class="btn btn-warn" id="btnCal" onclick="calibrateMpu()">Calibrate MPU6050 Level</button>
     </div>
     </div>

     <!-- PID Tuning -->
     <div class="card">
     <h2>Stabilization PID Gains</h2>
      <div class="pid-grid">
        <div class="pid-box"><label>KP Roll</label><input type="number" step="0.1" id="kpR" value="4.5" /></div>
        <div class="pid-box"><label>KD Roll</label><input type="number" step="0.1" id="kdR" value="0.8" /></div>
        <div class="pid-box"><label>KP Pitch</label><input type="number" step="0.1" id="kpP" value="5.0" /></div>
        <div class="pid-box"><label>KD Pitch</label><input type="number" step="0.1" id="kdP" value="0.9" /></div>
      </div>
      <div class="row" style="margin-top:10px;">
        <button class="btn btn-ghost" onclick="applyPid()">Apply PID Gains</button>
      </div>
    </div>

    <!-- Save / Reset -->
    <div class="card">
      <h2>Memory (ESP32 Flash)</h2>
      <div class="row">
        <button class="btn btn-ok" onclick="saveFlash()">Save All to Flash</button>
        <button class="btn btn-danger" onclick="resetDefaults()">Factory Reset</button>
      </div>
    </div>
  </div>

  <div id="toast">Saved!</div>

  <script>
    let slideTimer = null;

    function toast(msg) {
      const t = document.getElementById('toast');
      t.textContent = msg;
      t.classList.add('show');
      setTimeout(() => t.classList.remove('show'), 2200);
    }

    async function loadInitial() {
      try {
        const res = await fetch('/api/status');
        const d = await res.json();
        document.getElementById('sLeft').value = d.leftCenter;
        document.getElementById('sRight').value = d.rightCenter;
        document.getElementById('sReflex').value = d.reflexUs;
        document.getElementById('revLeft').checked = (d.leftDir < 0);
        document.getElementById('revRight').checked = (d.rightDir < 0);
        document.getElementById('kpR').value = d.kpRoll.toFixed(2);
        document.getElementById('kdR').value = d.kdRoll.toFixed(2);
        document.getElementById('kpP').value = d.kpPitch.toFixed(2);
        document.getElementById('kdP').value = d.kdPitch.toFixed(2);
        updateLabels();
      } catch (e) { console.log(e); }
    }

    function updateLabels() {
      document.getElementById('vLeft').textContent = document.getElementById('sLeft').value + ' us';
      document.getElementById('vRight').textContent = document.getElementById('sRight').value + ' us';
      document.getElementById('vReflex').textContent = document.getElementById('sReflex').value + ' us';
    }

    function onServoSlide() {
      updateLabels();
      clearTimeout(slideTimer);
      slideTimer = setTimeout(sendServoUpdate, 40);
    }

    async function sendServoUpdate() {
      const l = document.getElementById('sLeft').value;
      const r = document.getElementById('sRight').value;
      const rx = document.getElementById('sReflex').value;
      const ld = document.getElementById('revLeft').checked ? -1 : 1;
      const rd = document.getElementById('revRight').checked ? -1 : 1;
      await fetch(`/api/servo?l=${l}&r=${r}&rx=${rx}&ld=${ld}&rd=${rd}`);
    }

    function centerServos() {
      document.getElementById('sLeft').value = 1500;
      document.getElementById('sRight').value = 1500;
      onServoSlide();
      toast('Servos centered at 1500 us');
    }

    async function calibrateMpu() {
      const btn = document.getElementById('btnCal');
      btn.disabled = true;
      btn.textContent = 'Calibrating... Keep Wing Still';
      try {
        const res = await fetch('/api/calibrate', { method: 'POST' });
        const d = await res.json();
        toast(d.ok ? 'MPU6050 Level Calibrated!' : 'MPU6050 Not Detected');
      } catch (e) {
        toast('Calibration request failed');
      }
      btn.disabled = false;
      btn.textContent = 'Calibrate MPU6050 Level';
    }

    async function applyPid() {
      const kpr = document.getElementById('kpR').value;
      const kdr = document.getElementById('kdR').value;
      const kpp = document.getElementById('kpP').value;
      const kdp = document.getElementById('kdP').value;
      await fetch(`/api/pid?kpr=${kpr}&kdr=${kdr}&kpp=${kpp}&kdp=${kdp}`);
      toast('PID Gains Applied (Save to Flash to keep)');
    }

    async function saveFlash() {
      await sendServoUpdate();
      await applyPid();
      await fetch('/api/save', { method: 'POST' });
      toast('All Settings Saved to ESP32 Flash!');
    }

    async function resetDefaults() {
      await fetch('/api/reset', { method: 'POST' });
      await loadInitial();
      toast('Factory Defaults Restored');
    }

    async function pollTelemetry() {
      try {
        const res = await fetch('/api/status');
        const d = await res.json();
        document.getElementById('tRoll').innerHTML = d.roll.toFixed(1) + '°';
        document.getElementById('tPitch').innerHTML = d.pitch.toFixed(1) + '°';
        document.getElementById('tVbat').textContent = d.vbat.toFixed(2) + 'V';
        document.getElementById('tMpu').textContent = d.mpuOk ? 'OK' : 'FAIL';
        document.getElementById('tMpu').style.color = d.mpuOk ? 'var(--ok)' : 'var(--danger)';
        document.getElementById('tSw').textContent = d.wifiSw + ' us' ;
        const pShift = Math.max(-35, Math.min(35, d.pitch * 1.5));
        document.getElementById('hzPlane').style.transform = `rotate(${-d.roll}deg) translateY(${pShift}px)`;
        if (d.rc) {
          for (let i = 0; i < 7; i++) {
            const pct = Math.max(0, Math.min(100, ((d.rc[i] - 1000) / 1000) * 100));
            document.getElementById('rcB' + i).style.width = pct + '%';
            document.getElementById('rcV' + i).textContent = d.rc[i];
          }
        }

     } catch (e) {}
    }

    loadInitial();
    setInterval(pollTelemetry, 300);
     </script>

    </body>
    </html>
)rawliteral";