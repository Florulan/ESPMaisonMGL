#include "dashboard.h"
#include "weather.h"
#include "periph_extern.h"
#include "led.h"
#include <Arduino.h>
#include <WebServer.h>
#include "pwm.h"

extern class_LED WS2812_RGB;

#define OPEN_TIME 5000

// --- VARIABLES GLOBALES ---
float setpoint_room1 = 21.0;
float setpoint_room2 = 19.0;
int mode_room1 = 0; 
int mode_room2 = 0;
// Variables pour la simulation de chauffage
float sim_bonus_room1 = 0.0;
float sim_bonus_room2 = 0.0;

// On importe la nouvelle variable de puissance !
extern float solar_power; 

// Variables Volet
int shutter_state = 0; 
String time_auto_open = "07:00";
String time_auto_close = "19:00";
bool auto_sun_mode = true; 
unsigned long last_shutter_change = 0;

// Variables Lumière (LED)
int light_state = 0;
String light_time_on = "19:00"; 
String light_time_off = "22:00"; 
bool light_auto_sun = true;
unsigned long last_light_change = 0;

const unsigned long DEBOUNCE_DELAY = 150; 

WebServer server(80);

const char index_html[] PROGMEM = R"=====(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
  <title>Dashboard Maison</title>
  <style>
    * { margin: 0; padding: 0; box-sizing: border-box; -webkit-tap-highlight-color: transparent; }
    body { font-family: -apple-system, sans-serif; background: linear-gradient(135deg, #1e3a8a 0%, #1f2937 50%, #0f172a 100%); color: white; min-height: 100vh; padding: 10px; overflow-x: hidden; }
    .container { max-width: 1000px; margin: 0 auto; width: 100%; }
    .header { display: flex; justify-content: space-between; align-items: flex-end; margin-bottom: 15px; }
    .city-name { font-size: 1.8rem; font-weight: 600; text-shadow: 0 2px 4px rgba(0,0,0,0.3); }
    .update-time { font-size: 0.8rem; opacity: 0.7; }
    
    .grid { display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 10px; margin-bottom: 15px; }
    
    @media (max-width: 480px) { 
        .card.full-width { flex-direction: column; height: auto !important; } 
        .map-right { height: 200px !important; width: 100%; } 
        .weather-left { padding: 15px !important; } 
        .temp-big { font-size: 3.5rem !important; } 
    }
    
    .card { background: rgba(255, 255, 255, 0.1); border: 1px solid rgba(255, 255, 255, 0.15); border-radius: 18px; padding: 15px; backdrop-filter: blur(12px); box-shadow: 0 4px 10px rgba(0, 0, 0, 0.1); display: flex; flex-direction: column; justify-content: space-between; min-width: 0; }
    .card-label { font-size: 0.75rem; text-transform: uppercase; letter-spacing: 0.5px; opacity: 0.7; font-weight: 700; margin-bottom: 5px; }
    .card.full-width { grid-column: 1 / -1; background: linear-gradient(135deg, rgba(59, 130, 246, 0.25), rgba(37, 99, 235, 0.1)); padding: 0; overflow: hidden; flex-direction: row; height: 180px; }
    
    .weather-left { padding: 20px; flex: 1; display: flex; flex-direction: column; justify-content: center; text-align: center;}
    .temp-big { font-size: 4rem; font-weight: 200; line-height: 1; }
    .desc { font-size: 1.1rem; opacity: 0.9; text-transform: capitalize; margin-bottom: 5px; }
    .map-right { flex: 1; height: 100%; position: relative; min-height: 100%; }
    .map-frame { width: 100%; height: 100%; border: 0; filter: grayscale(30%) contrast(1.2); display: block;}
    
    .thermo-controls { display: flex; justify-content: space-between; align-items: center; margin-top: 15px; }
    .btn-circle { width: 40px; height: 40px; border-radius: 50%; border: 1px solid rgba(255,255,255,0.2); background: rgba(255,255,255,0.1); color: white; font-size: 1.5rem; display: flex; align-items: center; justify-content: center; cursor: pointer; user-select: none; flex-shrink: 0; }
    .btn-circle:active { background: rgba(255,255,255,0.3); transform: scale(0.95); }
    .sp-container { text-align: center; }
    .sp-label { font-size: 0.7rem; opacity: 0.6; text-transform: uppercase; letter-spacing: 1px; margin-bottom: 2px; }
    .sp-display { font-size: 1.6rem; font-weight: bold; }
    
    .mode-badge { font-size: 0.7rem; padding: 4px 8px; border-radius: 12px; text-transform: uppercase; font-weight: bold; cursor: pointer; border: 1px solid rgba(255,255,255,0.2); user-select: none; transition: all 0.3s; white-space: nowrap; }
    .mode-auto { background: rgba(59, 130, 246, 0.3); color: #bfdbfe; }
    .mode-on   { background: rgba(239, 68, 68, 0.3); color: #fca5a5; border-color: #ef4444; }
    .mode-off  { background: rgba(255, 255, 255, 0.05); color: #9ca3af; }
    
    .value-big { font-size: 1.8rem; font-weight: 500; }
    .unit { font-size: 1rem; opacity: 0.7; }
    .gauge-wrapper { position: relative; width: 60px; height: 60px; margin: 0 auto; }
    .gauge-svg { width: 100%; height: 100%; transform: rotate(-90deg); }
    
    .shutter-box { width: 80px; height: 80px; border-radius: 8px; position: relative; overflow: hidden; border: 3px solid white; cursor: pointer; margin: 10px auto 0 auto; transition: background 0.8s; background: #1e293b; display: flex; align-items: center; justify-content: center; box-shadow: 0 4px 8px rgba(0,0,0,0.3); flex-shrink:0; }
    .shutter-slat { width: 100%; background: rgba(51, 65, 85, 0.95); position: absolute; top: 0; left: 0; transition: height 0.8s ease-in-out; z-index: 10; }
    .shutter-icon-bg { font-size: 3rem; z-index: 1; animation: popIn 0.5s ease-out; }
    
    .light-box { width: 80px; height: 80px; border-radius: 50%; border: 3px solid rgba(255,255,255,0.3); cursor: pointer; margin: 10px auto 0 auto; transition: all 0.4s ease; background: radial-gradient(circle, #334155 0%, #0f172a 100%); display: flex; align-items: center; justify-content: center; box-shadow: 0 4px 8px rgba(0,0,0,0.3); flex-shrink:0; }
    .light-box.on { background: radial-gradient(circle, #fef08a 0%, #eab308 100%); border-color: #fef08a; box-shadow: 0 0 25px rgba(250, 204, 21, 0.6); transform: scale(1.05); }
    .light-icon { font-size: 3rem; transition: transform 0.3s; }
    .light-box.on .light-icon { transform: translateY(-3px); }

    @keyframes popIn { 0% { transform: scale(0); } 80% { transform: scale(1.2); } 100% { transform: scale(1); } }
    
    .scroll-row { display: flex; gap: 10px; overflow-x: auto; padding-bottom: 5px; }
    .hour-item { background: rgba(255,255,255,0.05); padding: 8px; border-radius: 10px; min-width: 65px; text-align: center; flex-shrink: 0;}
    
    /* --- CSS BANDEAU ÉNERGIE --- */
    .energy-banner { grid-column: 1 / -1; display: flex; justify-content: space-between; align-items: center; background: rgba(15, 23, 42, 0.6); border: 1px solid rgba(255, 255, 255, 0.1); border-radius: 12px; padding: 12px 15px; backdrop-filter: blur(10px); box-shadow: 0 4px 10px rgba(0,0,0,0.3); }
    .energy-left { display: flex; align-items: center; gap: 10px; width: 48%; }
    .energy-right { display: flex; align-items: center; justify-content: flex-end; gap: 8px; width: 48%; }
    .battery-track { flex-grow: 1; height: 6px; background: rgba(255,255,255,0.1); border-radius: 3px; overflow: hidden; }
    .battery-fill { height: 100%; transition: width 0.5s ease; background: #4ade80; }
    .energy-left .value-big { font-size: 1.2rem; min-width: 45px; text-align: right; }
    
    input[type="time"] { background: rgba(0,0,0,0.3); color: white; border: none; border-radius: 5px; padding: 2px 5px; outline: none; max-width: 75px; font-size: 0.75rem; }
  </style>
</head>
<body>
<div class="container">
  <div class="header">
    <div class="city-name" id="city">--</div>
    <div class="update-time" id="updateTime">--:--</div>
  </div>
  
  <div class="grid">
    <div class="card full-width">
      <div class="weather-left">
        <div style="display:flex; align-items:center; gap:10px; justify-content:center;">
          <img id="wIcon" src="" style="width:50px; height:50px;">
          <div class="desc" id="desc">--</div>
        </div>
        <div class="temp-big"><span id="tempExt">--</span>°</div>
      </div>
      <div class="map-right">
        <iframe id="mapFrame" class="map-frame" src=""></iframe>
      </div>
    </div>

    <div class="card">
      <div style="display:flex; justify-content:space-between;"><div class="card-label">🛋️ SALON</div><div id="btnMode1" class="mode-badge mode-auto" onclick="cycleMode(1)">AUTO</div></div>
      <div style="text-align:center; margin-top: 5px;"><span style="font-size:2rem;" id="tempRoom1">--</span><span style="opacity:0.6; font-size:1rem;">°C</span></div>
      <div class="thermo-controls"><div class="btn-circle" onclick="changeSet(1, -0.5)">-</div><div class="sp-container"><div class="sp-label">CONSIGNE</div><div class="sp-display" id="spRoom1">19.0</div></div><div class="btn-circle" onclick="changeSet(1, 0.5)">+</div></div>
    </div>
    <div class="card">
      <div style="display:flex; justify-content:space-between;"><div class="card-label">🛏️ CHAMBRE</div><div id="btnMode2" class="mode-badge mode-auto" onclick="cycleMode(2)">AUTO</div></div>
      <div style="text-align:center; margin-top: 5px;"><span style="font-size:2rem;" id="tempRoom2">--</span><span style="opacity:0.6; font-size:1rem;">°C</span></div>
      <div class="thermo-controls"><div class="btn-circle" onclick="changeSet(2, -0.5)">-</div><div class="sp-container"><div class="sp-label">CONSIGNE</div><div class="sp-display" id="spRoom2">18.0</div></div><div class="btn-circle" onclick="changeSet(2, 0.5)">+</div></div>
    </div>

    <div class="card" style="align-items: center;"><div class="card-label">💧 HUMIDITÉ</div><div class="gauge-wrapper"><svg class="gauge-svg" viewBox="0 0 100 100"><circle cx="50" cy="50" r="45" fill="none" stroke="rgba(255,255,255,0.1)" stroke-width="8"/><circle cx="50" cy="50" r="45" fill="none" stroke="#3b82f6" stroke-width="8" stroke-dasharray="0 283" id="gaugeHum" stroke-linecap="round"/></svg><div style="position:absolute; top:50%; left:50%; transform:translate(-50%,-50%); font-size:0.9rem; font-weight:bold;"><span id="humVal">--</span>%</div></div></div>
    <div class="card" style="align-items: center;"><div class="card-label">🌬️ PRESSION</div><div class="value-big" id="presVal">--</div><div class="unit">hPa</div></div>
    <div class="card"><div class="card-label">👁️ VISIBILITÉ</div><div class="value-big"><span id="visVal">--</span> <span class="unit">km</span></div><div class="battery-track" style="margin-top:10px;"><div id="visBar" class="battery-fill" style="width:0%; background:#8b5cf6;"></div></div></div>
    <div class="card"><div class="card-label">☀️ JOUR</div><div style="font-size:1.1rem; display:flex; flex-direction:column; justify-content:center; gap:8px; margin-top:10px; height:100%;"><div>🌅 <span id="sunrise">--:--</span></div><div>🌇 <span id="sunset">--:--</span></div></div></div>
    
    <div class="card">
      <div style="display:flex; justify-content:space-between; align-items:center;">
        <div class="card-label" style="margin:0;">🪟 VOLETS</div>
        <div id="btnSunMode" class="mode-badge" onclick="toggleAutoMode('shutter')">🌞 AUTO</div>
      </div>
      
      <div class="shutter-box" id="shutterBox" onclick="toggleState('shutter')">
        <div class="shutter-slat" id="shutterVis" style="height:100%;"></div>
        <div class="shutter-icon-bg" id="shutterIcon">🌙</div>
      </div>
      <div style="text-align:center; font-size:0.8rem; margin-top:5px;" id="shutterTxt">FERMÉ</div>
      
      <div style="margin-top:15px; border-top: 1px solid rgba(255,255,255,0.1); padding-top:10px;">
        <div style="display:flex; justify-content:space-between; align-items:center; margin-bottom:5px;">
           <span style="font-size:0.75rem; opacity:0.8;">Ouvrir:</span>
           <input type="time" id="tOpen" onchange="updateTime('shutter', 'open', this.value)">
        </div>
        <div style="display:flex; justify-content:space-between; align-items:center;">
           <span style="font-size:0.75rem; opacity:0.8;">Fermer:</span>
           <input type="time" id="tClose" onchange="updateTime('shutter', 'close', this.value)">
        </div>
      </div>
    </div>

    <div class="card">
      <div style="display:flex; justify-content:space-between; align-items:center;">
        <div class="card-label" style="margin:0;">💡 LUMIÈRE</div>
        <div id="btnLightSun" class="mode-badge" onclick="toggleAutoMode('light')">🌞 AUTO</div>
      </div>
      
      <div class="light-box" id="lightBox" onclick="toggleState('light')">
        <div class="light-icon" id="lightIcon">💡</div>
      </div>
      <div style="text-align:center; font-size:0.8rem; margin-top:5px;" id="lightTxt">ÉTEINT</div>
      
      <div style="margin-top:15px; border-top: 1px solid rgba(255,255,255,0.1); padding-top:10px;">
        <div style="display:flex; justify-content:space-between; align-items:center; margin-bottom:5px;">
           <span style="font-size:0.75rem; opacity:0.8;">Allumer:</span>
           <input type="time" id="tLightOn" onchange="updateTime('light', 'on', this.value)">
        </div>
        <div style="display:flex; justify-content:space-between; align-items:center;">
           <span style="font-size:0.75rem; opacity:0.8;">Éteindre:</span>
           <input type="time" id="tLightOff" onchange="updateTime('light', 'off', this.value)">
        </div>
      </div>
    </div>

    <div class="energy-banner">
        <div class="energy-left" id="energyLeft">
            <span style="font-size:1.4rem;">🔋</span>
            <div class="battery-track">
                <div id="battBar" class="battery-fill" style="width: 0%;"></div>
            </div>
            <span class="value-big"><span id="battVal">--</span>%</span>
        </div>
        
        <div class="energy-right" id="energyRight" style="justify-content: flex-end;">
            <span style="font-size:1.4rem;">☀️</span>
            <span class="value-big" style="margin-left: 8px;"><span id="solarVal">--</span> <span style="font-size: 1rem; opacity: 0.7;">mW</span></span>
        </div>
    </div>

    <div class="card" style="grid-column: 1 / -1;">
        <div class="card-label" style="margin-bottom:10px;">PRÉVISIONS 24H</div>
        <div class="scroll-row" id="hourlyForecast"></div>
    </div>

  </div> </div> <script>
  let local = { sp1: 19.0, sp2: 18.0, mode1: 0, mode2: 0, shutter: 0, light: 0 };
  let currentCity = "";
  let isBusy = false;
  let pollingTimer = null;
  let isPaused = false;

  function changeSet(room, delta) { pausePolling(); if(room===1) { local.sp1 += delta; document.getElementById('spRoom1').innerText = local.sp1.toFixed(1); } else { local.sp2 += delta; document.getElementById('spRoom2').innerText = local.sp2.toFixed(1); } fetch('/set_consigne?room='+room+'&val=' + (room===1?local.sp1:local.sp2).toFixed(1)).catch(console.log).finally(() => resumePolling()); }
  function cycleMode(room) { pausePolling(); let cur = (room===1) ? local.mode1 : local.mode2; let next = (cur === 0) ? 1 : (cur === 1 ? -1 : 0); if(room===1) local.mode1 = next; else local.mode2 = next; updateModeBtn(room, next); fetch('/set_mode?room='+room+'&val='+next).catch(console.log).finally(() => resumePolling()); }
  
  function toggleState(device) {
    if (isBusy) return;
    isBusy = true; setTimeout(() => { isBusy = false; }, 400);
    pausePolling();
    
    if (device === 'shutter') {
        local.shutter = (local.shutter === 1) ? 0 : 1;
        updateUI(device, local.shutter);
        fetch('/set_state?dev=shutter&val=' + local.shutter).catch(console.log).finally(() => setTimeout(resumePolling, 1000));
    } else if (device === 'light') {
        local.light = (local.light === 1) ? 0 : 1;
        updateUI(device, local.light);
        fetch('/set_state?dev=light&val=' + local.light).catch(console.log).finally(() => setTimeout(resumePolling, 1000));
    }
  }

  function updateTime(device, action, val) {
    fetch('/set_time?dev='+device+'&act='+action+'&val='+val).catch(console.log);
  }

  function toggleAutoMode(device) {
    fetch('/toggle_auto?dev='+device).catch(console.log);
  }

  function startPolling() { if(pollingTimer) clearInterval(pollingTimer); pollingTimer = setInterval(updateData, 2000); }
  function pausePolling() { isPaused = true; if(pollingTimer) clearInterval(pollingTimer); }
  function resumePolling() { isPaused = false; updateData(); startPolling(); }

  function updateModeBtn(room, mode) { const btn = document.getElementById('btnMode'+room); btn.className = "mode-badge"; if(mode === 0) { btn.classList.add("mode-auto"); btn.innerText = "AUTO"; } else if(mode === 1) { btn.classList.add("mode-on"); btn.innerText = "ON 🔥"; } else { btn.classList.add("mode-off"); btn.innerText = "OFF"; } }
  
  function updateUI(device, state) { 
      const isOn = (state === 1); 
      if (device === 'shutter') {
          const box = document.getElementById('shutterBox'); const icon = document.getElementById('shutterIcon'); const slat = document.getElementById('shutterVis'); const txt = document.getElementById('shutterTxt'); 
          if(isOn) { txt.innerText = "OUVERT"; slat.style.height = "0%"; box.style.background = "#87CEEB"; icon.innerText = "☀️"; } 
          else { txt.innerText = "FERMÉ"; slat.style.height = "100%"; box.style.background = "#1e293b"; icon.innerText = "🌙"; }
      } else if (device === 'light') {
          const box = document.getElementById('lightBox'); const txt = document.getElementById('lightTxt');
          if(isOn) { txt.innerText = "ALLUMÉ"; box.classList.add('on'); } 
          else { txt.innerText = "ÉTEINT"; box.classList.remove('on'); }
      }
  }

  function updateAutoBadge(elId, isActive) {
      const btn = document.getElementById(elId);
      if (isActive) {
          btn.style.background = "rgba(234, 179, 8, 0.3)"; btn.style.borderColor = "#eab308"; btn.style.color = "#fde047";
      } else {
          btn.style.background = "rgba(255,255,255,0.05)"; btn.style.borderColor = "rgba(255,255,255,0.2)"; btn.style.color = "#9ca3af";
      }
  }

  function updateData() {
    if(isPaused) return;
    fetch('/data')
      .then(res => res.json())
      .then(data => {
        if(data.city && data.city !== currentCity) { currentCity = data.city; document.getElementById('city').innerText = currentCity; document.getElementById('mapFrame').src = "https://maps.google.com/maps?q=" + encodeURIComponent(currentCity) + "&t=&z=11&ie=UTF8&iwloc=&output=embed"; }
        document.getElementById('updateTime').innerText = new Date().toLocaleTimeString('fr-FR', {hour:'2-digit', minute:'2-digit'});
        document.getElementById('tempExt').innerText = data.tempExt.toFixed(1); document.getElementById('desc').innerText = data.desc; if(data.icon) document.getElementById('wIcon').src = data.icon;

        let temp1 = parseFloat(data.tempRoom1); let sp1 = parseFloat(data.sp1); let mode1 = parseInt(data.mode1);
        const elT1 = document.getElementById('tempRoom1'); elT1.innerText = data.tempRoom1.toFixed(1);
        if (temp1 < sp1 || mode1 === 1) { elT1.style.color = "#ff4444"; elT1.style.textShadow = "0 0 15px #ff0000"; } else { elT1.style.color = "#ffffff"; elT1.style.textShadow = "none"; }
        if(Math.abs(local.sp1 - data.sp1)>0.1) { local.sp1=data.sp1; document.getElementById('spRoom1').innerText=local.sp1.toFixed(1); }
        if(local.mode1 !== data.mode1) { local.mode1=data.mode1; updateModeBtn(1, data.mode1); }
        
        let temp2 = parseFloat(data.tempRoom2); let sp2 = parseFloat(data.sp2); let mode2 = parseInt(data.mode2);
        const elT2 = document.getElementById('tempRoom2'); elT2.innerText = data.tempRoom2.toFixed(1);
        if (temp2 < sp2 || mode2 === 1) { elT2.style.color = "#ff4444"; elT2.style.textShadow = "0 0 15px #ff0000"; } else { elT2.style.color = "#ffffff"; elT2.style.textShadow = "none"; }
        if(Math.abs(local.sp2 - data.sp2)>0.1) { local.sp2=data.sp2; document.getElementById('spRoom2').innerText=local.sp2.toFixed(1); }
        if(local.mode2 !== data.mode2) { local.mode2=data.mode2; updateModeBtn(2, data.mode2); }

        document.getElementById('humVal').innerText = data.hum; document.getElementById('gaugeHum').setAttribute('stroke-dasharray', ((data.hum/100)*283) + ' 283'); document.getElementById('presVal').innerText = Math.round(data.pres);
        if(data.vis >= 10) { document.getElementById('visVal').innerText = "10+"; } else { document.getElementById('visVal').innerText = data.vis.toFixed(1); }
        document.getElementById('visBar').style.width = Math.min(100, (data.vis/10)*100) + "%"; document.getElementById('sunrise').innerText = data.rise; document.getElementById('sunset').innerText = data.set;
        
        // --- MISE À JOUR BANDEAU ÉNERGIE ---
        const hasSolarError = (data.inaSolarErr === 1);
        const hasBattError = (data.inaBattErr === 1);
        
        // 1. GESTION BATTERIE (Gauche)
        if (hasBattError) {
            document.getElementById('battVal').innerText = "Err"; 
            document.getElementById('battBar').style.width = "0%"; 
            document.getElementById('battBar').style.background = "#ef4444";
            document.getElementById('battVal').style.color = "#ef4444";
            document.getElementById('battVal').title = "Capteur batterie défaillant";
        } else {
            document.getElementById('battVal').innerText = data.batt; 
            document.getElementById('battBar').style.width = data.batt + "%"; 
            document.getElementById('battBar').style.background = (data.batt > 20) ? "#4ade80" : "#ef4444";
            document.getElementById('battVal').style.color = "#ffffff";
            document.getElementById('battVal').title = "";
        }

        // 2. GESTION PANNEAU SOLAIRE (Droite)
        if (hasSolarError) {
            document.getElementById('solarVal').innerText = "Err";
            document.getElementById('solarVal').style.color = "#ef4444";
            document.getElementById('solarVal').title = "Capteur solaire défaillant";
        } else {
            // Affichage de la puissance en Watts avec 1 décimale
            document.getElementById('solarVal').innerText = parseFloat(data.solarPower).toFixed(3);
            document.getElementById('solarVal').style.color = "#ffffff";
            document.getElementById('solarVal').title = "";
        }
        
        if(!isBusy && !isPaused) {
            if(local.shutter !== data.shutter) { local.shutter=data.shutter; updateUI('shutter', data.shutter); }
            if(local.light !== data.light) { local.light=data.light; updateUI('light', data.light); }
        }

        if (!document.getElementById('tOpen').matches(':focus')) document.getElementById('tOpen').value = data.tOpen;
        if (!document.getElementById('tClose').matches(':focus')) document.getElementById('tClose').value = data.tClose;
        if (!document.getElementById('tLightOn').matches(':focus')) document.getElementById('tLightOn').value = data.tLightOn;
        if (!document.getElementById('tLightOff').matches(':focus')) document.getElementById('tLightOff').value = data.tLightOff;

        updateAutoBadge('btnSunMode', data.sunMode === 1);
        updateAutoBadge('btnLightSun', data.lightSunMode === 1);

        const hCont = document.getElementById('hourlyForecast'); hCont.innerHTML = ''; const curH = new Date().getHours();
        for (let i = 1; i <= 24; i++) {
          const hIdx = (curH + i) % 24;
          if (data.hTemps && data.hTemps[hIdx] !== undefined && data.hTemps[hIdx] != 0) {
             const div = document.createElement('div'); div.className = 'hour-item';
             div.innerHTML = `<div style="font-size:0.7rem; opacity:0.7">${hIdx}h</div><img src="${data.hIcons[hIdx]}" style="width:30px;"><div style="font-weight:bold;">${data.hTemps[hIdx].toFixed(0)}°</div>`;
             hCont.appendChild(div);
          }
        }
      })
      .catch(e => console.log(e));
  }
  updateData(); startPolling(); 
</script>
</body>
</html>
)=====";

// --- HANDLERS C++ ---
void handleRoot() { server.send(200, "text/html", index_html); }

void handleSetTime() {
  if (server.hasArg("dev") && server.hasArg("act") && server.hasArg("val")) {
    String dev = server.arg("dev");
    String act = server.arg("act");
    String val = server.arg("val");
    
    if (dev == "shutter") {
        if(act == "open") {
            time_auto_open = val;
        }
        else if(act == "close") {
            time_auto_close = val;
            // SYNCHRO : La lumière se calque sur la fermeture du volet !
            light_time_on = val; 
        }
        auto_sun_mode = false; 
    } else if (dev == "light") {
        if(act == "on") light_time_on = val;
        else if(act == "off") light_time_off = val;
        light_auto_sun = false; 
    }

    server.send(200, "text/plain", "OK");
  } else {
    server.send(400, "text/plain", "Err");
  }
}

void handleToggleAuto() {
    if (server.hasArg("dev")) {
        String dev = server.arg("dev");
        if (dev == "shutter") {
            auto_sun_mode = true;
        } else if (dev == "light") {
            light_auto_sun = true;
            light_time_on = time_auto_close; 
            light_time_off = "22:00";
        }
        server.send(200, "text/plain", "OK");
    } else {
        server.send(400, "text/plain", "Err");
    }
}

void handleSetState() {
  if (server.hasArg("dev") && server.hasArg("val")) {
      String dev = server.arg("dev");
      int val = server.arg("val").toInt();
      unsigned long current_time = millis();

      // --- ACTION SUR LE VOLET ---
      if (dev == "shutter") {
          if (current_time - last_shutter_change < DEBOUNCE_DELAY) { server.send(200, "text/plain", "Ignored"); return; }
          last_shutter_change = current_time;
          shutter_state = val;
          
          // Reprise en main manuelle : on désactive le mode Auto !
          auto_sun_mode = false; 

          if (shutter_state == 1) motor_volet.move_for_time(255, OPEN_TIME);
          else motor_volet.move_for_time(-255, OPEN_TIME);
      } 
      // --- ACTION SUR LA LUMIÈRE ---
      else if (dev == "light") {
          if (current_time - last_light_change < DEBOUNCE_DELAY) { server.send(200, "text/plain", "Ignored"); return; }
          last_light_change = current_time;
          light_state = val;
          
          // Reprise en main manuelle : on désactive le mode Auto !
          light_auto_sun = false; 
          
          if (light_state == 1) {
              digitalWrite(PIN_LED_LUMIERE, HIGH);
          } else {
              digitalWrite(PIN_LED_LUMIERE, LOW);
          }
      }
      server.send(200, "text/plain", "OK");
  } else {
      server.send(400, "text/plain", "Err");
  }
}

void handleSetConsigne() {
  if (server.hasArg("room") && server.hasArg("val")) {
    int room = server.arg("room").toInt(); float val = server.arg("val").toFloat();
    if(val < 10.0) val = 10.0; if(val > 30.0) val = 30.0;
    if(room == 1) setpoint_room1 = val; else setpoint_room2 = val;
    server.send(200, "text/plain", "OK");
  } else server.send(400, "text/plain", "Err");
}

void handleSetMode() {
  if (server.hasArg("room") && server.hasArg("val")) {
    int room = server.arg("room").toInt(); int val = server.arg("val").toInt();
    if(room == 1) mode_room1 = val; else mode_room2 = val;
    server.send(200, "text/plain", "OK");
  } else server.send(400, "text/plain", "Err");
}

void handleData() {
  // 1. Lecture brute du capteur physique
  float raw_t1 = 0.0, raw_t2 = 0.0; 
  get_temperature(raw_t1, raw_t2);

  // "static" permet à la variable de garder sa valeur en mémoire entre chaque appel
  static float base_t1 = 0.0, base_t2 = 0.0;
  
  // Au tout premier démarrage, on prend la valeur brute
  if (base_t1 == 0.0) { base_t1 = raw_t1; base_t2 = raw_t2; } 
  
  // Lissage : On garde 80% de l'ancienne valeur pour "absorber" les yoyos de l'ESP32
  base_t1 = (base_t1 * 0.8) + (raw_t1 * 0.2);
  base_t2 = (base_t2 * 0.8) + (raw_t2 * 0.2);

  static float sim_bonus_room1 = 0.0;
  static float sim_bonus_room2 = 0.0;

  float final_t1 = base_t1 + sim_bonus_room1;
  float final_t2 = base_t2 + sim_bonus_room2;

  // --- NOUVEAUTÉ 3 : Hystérésis (Le cerveau du thermostat) ---
  // Logique Chambre 1 (Salon)
  static bool is_heating1 = false;
  if (mode_room1 == 1) { 
      is_heating1 = true; // Mode ON forcé
  } else if (mode_room1 == -1) { 
      is_heating1 = false; // Mode OFF forcé
  } else { // Mode AUTO
      // S'allume seulement s'il fait plus froid que (Consigne - 0.3°C)
      if (final_t1 < setpoint_room1 - 0.3) is_heating1 = true; 
      // S'éteint SEULEMENT quand la consigne est totalement atteinte
      if (final_t1 >= setpoint_room1) is_heating1 = false;     
  }

  // Application de la chaleur virtuelle
  if (is_heating1) {
      sim_bonus_room1 += 0.2;
  } else if (sim_bonus_room1 > 0.0) {
      sim_bonus_room1 -= 0.1;
  }
  if (sim_bonus_room1 < 0.0) sim_bonus_room1 = 0.0;


  // Logique Chambre 2 (Chambre)
  static bool is_heating2 = false;
  if (mode_room2 == 1) { 
      is_heating2 = true; 
  } else if (mode_room2 == -1) { 
      is_heating2 = false; 
  } else { 
      if (final_t2 < setpoint_room2 - 0.3) is_heating2 = true;
      if (final_t2 >= setpoint_room2) is_heating2 = false;
  }

  if (is_heating2) {
      sim_bonus_room2 += 0.2;
  } else if (sim_bonus_room2 > 0.0) {
      sim_bonus_room2 -= 0.1;
  }
  if (sim_bonus_room2 < 0.0) sim_bonus_room2 = 0.0;

  // Calcul final pour affichage propre
  final_t1 = base_t1 + sim_bonus_room1;
  final_t2 = base_t2 + sim_bonus_room2;


  // --- ENVOI DES DONNÉES AU DASHBOARD ---
  String json = "{";
  json += "\"city\":\"" + String(current_weather.city) + "\",";
  json += "\"tempExt\":" + String(current_weather.temperature) + ",";
  json += "\"desc\":\"" + String(current_weather.description) + "\",";
  json += "\"hum\":" + String(current_weather.humidity) + ",";
  json += "\"pres\":" + String(current_weather.pressure) + ",";
  json += "\"icon\":\"" + String(current_weather.icon) + "\",";
  json += "\"vis\":" + String(current_weather.visibility_km) + ",";
  json += "\"rise\":\"" + String(current_weather.sunrise) + "\",";
  json += "\"set\":\"" + String(current_weather.sunset) + "\",";
  
  // Envoi de la température "Lissée + Simulée" avec 1 chiffre après la virgule
  json += "\"tempRoom1\":" + String(final_t1, 1) + ",";
  json += "\"tempRoom2\":" + String(final_t2, 1) + ",";
  
  json += "\"sp1\":" + String(setpoint_room1) + ",";
  json += "\"sp2\":" + String(setpoint_room2) + ",";
  json += "\"mode1\":" + String(mode_room1) + ",";
  json += "\"mode2\":" + String(mode_room2) + ",";
  
  // Énergie
  json += "\"batt\":" + String(batt_level) + ",";
  json += "\"solarPower\":" + String(solar_power, 3) + ","; 
  json += "\"inaErr\":" + String(ina_error ? 1 : 0) + ",";
  json += "\"inaSolarErr\":" + String(ina_solar_error ? 1 : 0) + ",";
  json += "\"inaBattErr\":" + String(ina_batt_error ? 1 : 0) + ",";
  
  // Volet
  json += "\"shutter\":" + String(shutter_state) + ",";
  json += "\"tOpen\":\"" + time_auto_open + "\",";
  json += "\"tClose\":\"" + time_auto_close + "\",";
  json += "\"sunMode\":" + String(auto_sun_mode ? 1 : 0) + ",";

  // Lumière
  json += "\"light\":" + String(light_state) + ",";
  json += "\"tLightOn\":\"" + light_time_on + "\",";
  json += "\"tLightOff\":\"" + light_time_off + "\",";
  json += "\"lightSunMode\":" + String(light_auto_sun ? 1 : 0) + ",";

  json += "\"hTemps\":[";
  for (int i = 0; i < 24; i++) { json += String(current_weather.hourly_temps[i]); if (i < 23) json += ","; }
  json += "],";
  json += "\"hIcons\":[";
  for (int i = 0; i < 24; i++) { json += "\"" + String(current_weather.hourly_icons[i]) + "\""; if (i < 23) json += ","; }
  json += "]";
  json += "}";
  server.send(200, "application/json", json);
}

void webserver_init() {
  pinMode(PIN_LED_LUMIERE, OUTPUT);
  digitalWrite(PIN_LED_LUMIERE, LOW);

  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.on("/set_consigne", handleSetConsigne);
  server.on("/set_mode", handleSetMode);
  
  server.on("/set_state", handleSetState);
  server.on("/set_time", handleSetTime); 
  server.on("/toggle_auto", handleToggleAuto); 
  
  server.begin();
}

void webserver_handle() {
  server.handleClient();
}