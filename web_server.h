#pragma once
#include <ESPAsyncWebServer.h>
#include <ArduinoJson.h>
#include <time.h>
#include "door_control.h"
#include "rf_sensor.h"

extern AsyncWebServer server;
extern AsyncWebSocket ws;
extern LedZone          zoneGarage;
extern LedZone          zoneEntry;
extern FanControl       fanLaundry;
extern FanControl       fanBathroom;
extern BleSensorManager bleSensors;
extern RfManager        rfManager;
extern DoorControl      garageDoor;
extern SystemConfig     sysConfig;
extern void scheduleSave();
extern void saveConfig();

static const char INDEX_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="pl">
<head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>HomeSensor Centrala</title>
<style>
:root{--bg:#0d1117;--surface:#161b22;--surface2:#1c2333;--accent:#58a6ff;--error:#f78166;--ok:#3fb950;--text:#c9d1d9;--border:#30363d;--warn:#d29922}
body.light-theme {--bg:#f0f2f5;--surface:#ffffff;--surface2:#e4e6eb;--accent:#0056b3;--error:#d32f2f;--ok:#2e7d32;--text:#1c1e21;--border:#ccd0d5;--warn:#b07d12}
body{background:var(--bg);color:var(--text);font-family:'Courier New',monospace;padding:15px;margin:0;transition: background 0.3s, color 0.3s;}
.container{max-width:1100px;margin:0 auto;display:grid;gap:15px;grid-template-columns:repeat(auto-fit,minmax(340px,1fr))}
.card{background:var(--surface);border:1px solid var(--border);border-radius:12px;padding:15px;position:relative}
.row{display:flex;justify-content:space-between;align-items:center;margin:6px 0;font-size:0.85rem}
.val{color:var(--accent);font-weight:bold}
.status-ok{color:var(--ok) !important}
.status-err{color:var(--error) !important}
.led-indicator { width: 20px; height: 20px; border-radius: 50%; display: inline-block; vertical-align: middle; margin-left: 10px; border: 2px solid #000; transition: all 0.3s; }
.led-off { background: #333; box-shadow: none; }
.led-idle { background: #ceb30a; box-shadow: 0 0 10px #ceb30a; } 
.led-active { background: var(--ok); box-shadow: 0 0 20px var(--ok); animation: blinker 1s linear infinite; }
@keyframes blinker { 50% { opacity: 0.2; } }
.door-status-box { padding: 10px; border-radius: 8px; text-align: center; font-size: 1.2rem; font-weight: bold; margin-bottom: 10px; text-transform: uppercase; border: 1px solid var(--border); transition: 0.3s; }
.door-closed { background: rgba(63, 185, 80, 0.2); color: var(--ok); border-color: var(--ok); }
.door-open { background: rgba(247, 129, 102, 0.2); color: var(--error); border-color: var(--error); }
.door-moving { background: rgba(210, 153, 34, 0.2); color: var(--warn); border-color: var(--warn); animation: pulse_warn 1.5s infinite; }
@keyframes pulse_warn { 0% { opacity: 1; } 50% { opacity: 0.5; } 100% { opacity: 1; } }
.btn-big { background: var(--accent); color: #fff; font-size: 1.1rem; padding: 15px; border-radius: 8px; border: none; cursor: pointer; font-weight: bold; width: 100%; display: block; }
input, select, button{background:#000;color:#fff;border:1px solid var(--border);padding:6px;border-radius:4px;text-align:center;box-sizing:border-box;}
button{background:var(--surface2);cursor:pointer;font-weight:bold; color:var(--text)}
.btn-learn{background:var(--accent) !important; color:#fff !important}
.btn-active{background:var(--ok) !important; color:#fff !important}
.profile-box{background:var(--surface2); padding:10px; border-radius:8px; margin-top:10px; border-left:3px solid var(--accent)}
.range-val { color: var(--accent); font-weight: bold; min-width: 40px; display: inline-block; text-align: right; }
.config-grid { display:grid; gap:10px; grid-template-columns:repeat(auto-fit,minmax(200px,1fr)); margin-bottom:15px; }
</style>
</head>
<body>
<div id="rf_overlay" style="display:none; position:fixed; top:0; left:0; width:100%; height:100%; background:rgba(0,0,0,0.8); z-index:999;"></div>
<div id="rf_modal" style="display:none; position:fixed; top:50%; left:50%; transform:translate(-50%,-50%); background:var(--surface); border:2px solid var(--accent); padding:25px; z-index:1000; text-align:center; border-radius:12px; width:80%; max-width:320px; box-shadow: 0 0 20px rgba(0,0,0,0.5);">
    <h3 style="margin-top:0; color:var(--text);">Wykryto sygnał RF!</h3>
    <p id="rf_code_text" style="font-weight:bold; color:var(--accent); font-size:1.4rem; margin: 15px 0;"></p>
    <button style="background:var(--ok); color:#fff; width:100%; padding:12px; margin-bottom:10px; font-weight:bold; border:none; border-radius:6px; font-size:1rem;" onclick="accRF()">ZAPISZ KOD</button>
    <button style="background:var(--error); color:#fff; width:100%; padding:12px; font-weight:bold; border:none; border-radius:6px; font-size:1rem;" onclick="canRF()">ODRZUĆ</button>
</div>

<div class="container">
    <div class="card" style="display:flex; justify-content:space-between; align-items:center;">
        <div>
            <h1 style="font-size:1.2rem;margin:0">HomeSensor Centrala</h1>
            <div id="clock">...</div>
            <div id="date" style="font-size:0.8rem; color:var(--accent);"></div>
        </div>
        <div style="display:flex; gap:10px; align-items:center;">
            <button onclick="toggleTheme()" style="border-radius:50%; width:36px; height:36px; display:flex; justify-content:center; align-items:center; font-size:1rem;">🌓</button>
            <div id="conn" class="status-err">● OFFLINE</div>
        </div>
    </div>

    <div class="card">
        <div id="door_status" class="door-status-box door-closed">ŁADOWANIE...</div>
        <button class="btn-big" onclick="wsSend({t:'door', a:'trigger'})">OTWÓRZ / ZAMKNIJ BRAMĘ</button>
        
        <div class="profile-box" style="margin-top:15px; border-left-color:var(--warn);">
            <h4 style="margin:0 0 5px 0; color:var(--accent)">Auto-Zamykanie na noc</h4>
            <div class="row">Aktywne: 
                <select id="a_en" onchange="s('a_en',this.value)" style="width:100px;">
                    <option value="0">NIE</option>
                    <option value="1">TAK</option>
                </select>
            </div>
            <div class="row">Godzina zamknięcia: <input type="time" id="a_time" onchange="s('a_time',this.value)"></div>
        </div>
    </div>

    <div class="card">
        <div style="display:flex; align-items:center; justify-content:space-between; margin-bottom:5px;">
            <h2 style="color:var(--accent);margin:0; flex-grow:1;"><input type="text" id="n_g" onchange="s('n_g',this.value)" style="border:none;background:transparent;text-align:left;color:inherit;width:100%"></h2>
            <div id="led_g" class="led-indicator led-off"></div>
        </div>
        <div style="display:flex; gap:4px; margin-bottom:15px;">
            <button id="btn_g_auto" onclick="wsSend({t:'led',f:'g',a:'auto'})">AUTO</button>
            <button id="btn_g_on" onclick="wsSend({t:'led',f:'g',a:'on'})">ON</button>
            <button id="btn_g_off" onclick="wsSend({t:'led',f:'g',a:'off'})">OFF</button>
        </div>
        <div class="row">Kod RF: <input type="number" id="g_rf" style="width:80px" onchange="s('g_rf',this.value)"> <button id="btn_l_g" style="width:80px" onclick="toggleLearn(1, this)">PARUJ</button></div>
        <div class="row">Czas świecenia [s]: <input type="number" id="g_hld" style="width:60px" onchange="s('g_hld',this.value)"></div>
        <div class="row">FADE IN/OUT [ms]: <input type="number" step="100" id="g_fin" style="width:60px" onchange="s('g_fin',this.value)"> / <input type="number" step="100" id="g_fout" style="width:60px" onchange="s('g_fout',this.value)"></div>
        <div class="row">Efekt: <select id="g_eff" onchange="s('g_eff',this.value)"><option value="0">Płynny</option><option value="1">Skok</option><option value="2">Puls</option><option value="3">Fala</option></select></div>
        
        <div class="profile-box">
            <h4 style="margin:0 0 5px 0; color:var(--accent)">Profil 1</h4>
            <div class="row">Od: <input type="time" id="g_p1_f" onchange="s('g_p1_f',this.value)"> Do: <input type="time" id="g_p1_t" onchange="s('g_p1_t',this.value)"></div>
            <div class="row">Aktywna: <input type="range" id="g_p1_act" oninput="uR(this)" onchange="s(this.id,this.value)"> <span class="range-val" id="g_p1_act_v">0%</span></div>
            <div class="row">Spoczynek: <input type="range" id="g_p1_idl" oninput="uR(this)" onchange="s(this.id,this.value)"> <span class="range-val" id="g_p1_idl_v">0%</span></div>
        </div>
        <div class="profile-box">
            <h4 style="margin:0 0 5px 0; color:var(--accent)">Profil 2</h4>
            <div class="row">Od: <input type="time" id="g_p2_f" onchange="s('g_p2_f',this.value)"> Do: <input type="time" id="g_p2_t" onchange="s('g_p2_t',this.value)"></div>
            <div class="row">Aktywna: <input type="range" id="g_p2_act" oninput="uR(this)" onchange="s(this.id,this.value)"> <span class="range-val" id="g_p2_act_v">0%</span></div>
            <div class="row">Spoczynek: <input type="range" id="g_p2_idl" oninput="uR(this)" onchange="s(this.id,this.value)"> <span class="range-val" id="g_p2_idl_v">0%</span></div>
        </div>
    </div>

    <div class="card">
        <div style="display:flex; align-items:center; justify-content:space-between; margin-bottom:5px;">
            <h2 style="color:var(--accent);margin:0; flex-grow:1;"><input type="text" id="n_e" onchange="s('n_e',this.value)" style="border:none;background:transparent;text-align:left;color:inherit;width:100%"></h2>
            <div id="led_e" class="led-indicator led-off"></div>
        </div>
        <div style="display:flex; gap:4px; margin-bottom:15px;">
            <button id="btn_e_auto" onclick="wsSend({t:'led',f:'e',a:'auto'})">AUTO</button>
            <button id="btn_e_on" onclick="wsSend({t:'led',f:'e',a:'on'})">ON</button>
            <button id="btn_e_off" onclick="wsSend({t:'led',f:'e',a:'off'})">OFF</button>
        </div>
        <div class="row">Kod RF: <input type="number" id="e_rf" style="width:80px" onchange="s('e_rf',this.value)"> <button id="btn_l_e" style="width:80px" onclick="toggleLearn(2, this)">PARUJ</button></div>
        <div class="row">Czas świecenia [s]: <input type="number" id="e_hld" style="width:60px" onchange="s('e_hld',this.value)"></div>
        <div class="row">FADE IN/OUT [ms]: <input type="number" step="100" id="e_fin" style="width:60px" onchange="s('e_fin',this.value)"> / <input type="number" step="100" id="e_fout" style="width:60px" onchange="s('e_fout',this.value)"></div>
        <div class="row">Efekt: <select id="e_eff" onchange="s('e_eff',this.value)"><option value="0">Płynny</option><option value="1">Skok</option><option value="2">Puls</option><option value="3">Fala</option></select></div>
        
        <div class="profile-box">
            <h4 style="margin:0 0 5px 0; color:var(--accent)">Profil 1</h4>
            <div class="row">Od: <input type="time" id="e_p1_f" onchange="s('e_p1_f',this.value)"> Do: <input type="time" id="e_p1_t" onchange="s('e_p1_t',this.value)"></div>
            <div class="row">Aktywna: <input type="range" id="e_p1_act" oninput="uR(this)" onchange="s(this.id,this.value)"> <span class="range-val" id="e_p1_act_v">0%</span></div>
            <div class="row">Spoczynek: <input type="range" id="e_p1_idl" oninput="uR(this)" onchange="s(this.id,this.value)"> <span class="range-val" id="e_p1_idl_v">0%</span></div>
        </div>
        <div class="profile-box">
            <h4 style="margin:0 0 5px 0; color:var(--accent)">Profil 2</h4>
            <div class="row">Od: <input type="time" id="e_p2_f" onchange="s('e_p2_f',this.value)"> Do: <input type="time" id="e_p2_t" onchange="s('e_p2_t',this.value)"></div>
            <div class="row">Aktywna: <input type="range" id="e_p2_act" oninput="uR(this)" onchange="s(this.id,this.value)"> <span class="range-val" id="e_p2_act_v">0%</span></div>
            <div class="row">Spoczynek: <input type="range" id="e_p2_idl" oninput="uR(this)" onchange="s(this.id,this.value)"> <span class="range-val" id="e_p2_idl_v">0%</span></div>
        </div>
    </div>

    <div class="card">
        <div style="margin-bottom:10px; color:var(--accent); font-weight:bold;"><input type="text" id="n_l" onchange="s('n_l',this.value)" style="background:transparent; border:none; color:inherit; text-align:left; width:150px"></div>
        <div class="row">Dane:<span class="val" id="sens1">--</span></div>
        <div class="row">Status:<span class="val" id="f1_stat">--</span></div>
        <div style="display:flex; gap:4px">
            <button id="btn_l_auto" onclick="wsSend({t:'fan',f:'l',a:'auto'})">AUTO</button>
            <button id="btn_l_on" onclick="wsSend({t:'fan',f:'l',a:'on'})">ON</button>
            <button id="btn_l_off" onclick="wsSend({t:'fan',f:'l',a:'off'})">OFF</button>
        </div>
        <div style="display:flex; gap:5px; margin-bottom:10px; margin-top:5px; align-items:center;">
            <input type="number" id="f1_min" value="30" style="width:60px">
            <button onclick="wsSend({t:'fan',f:'l',a:'timer',v:document.getElementById('f1_min').value})">MINUT (START)</button>
        </div>
        <div class="row">Próg START: <input type="number" id="l_hMax" style="width:50px" onchange="s('l_hMax',this.value)">% + Hys: <input type="number" id="l_hysU" style="width:40px" onchange="s('l_hysU',this.value)"></div>
        <div class="row">Próg STOP : <input type="number" id="l_hMin" style="width:50px" onchange="s('l_hMin',this.value)">% - Hys: <input type="number" id="l_hysL" style="width:40px" onchange="s('l_hysL',this.value)"></div>
    </div>

    <div class="card">
        <div style="margin-bottom:10px; color:var(--accent); font-weight:bold;"><input type="text" id="n_b" onchange="s('n_b',this.value)" style="background:transparent; border:none; color:inherit; text-align:left; width:150px"></div>
        <div class="row">Dane:<span class="val" id="sens2">--</span></div>
        <div class="row">Status:<span class="val" id="f2_stat">--</span></div>
        <div style="display:flex; gap:4px">
            <button id="btn_b_auto" onclick="wsSend({t:'fan',f:'b',a:'auto'})">AUTO</button>
            <button id="btn_b_on" onclick="wsSend({t:'fan',f:'b',a:'on'})">ON</button>
            <button id="btn_b_off" onclick="wsSend({t:'fan',f:'b',a:'off'})">OFF</button>
        </div>
        <div style="display:flex; gap:5px; margin-bottom:10px; margin-top:5px; align-items:center;">
            <input type="number" id="f2_min" value="30" style="width:60px">
            <button onclick="wsSend({t:'fan',f:'b',a:'timer',v:document.getElementById('f2_min').value})">MINUT (START)</button>
        </div>
        <div class="row">Próg START: <input type="number" id="b_hMax" style="width:50px" onchange="s('b_hMax',this.value)">% + Hys: <input type="number" id="b_hysU" style="width:40px" onchange="s('b_hysU',this.value)"></div>
        <div class="row">Próg STOP : <input type="number" id="b_hMin" style="width:50px" onchange="s('b_hMin',this.value)">% - Hys: <input type="number" id="b_hysL" style="width:40px" onchange="s('b_hysL',this.value)"></div>
    </div>

    <div class="card" style="grid-column:1/-1">
        <h2>KONFIGURACJA SIECI (QNAP)</h2>
        <div class="config-grid">
            <div>SSID (Nazwa Wi-Fi):<br><input type="text" id="ssid" style="width:100%"></div>
            <div>Hasło Wi-Fi:<br><input type="password" id="pass" style="width:100%"></div>
            <div>MAC Pralnia (Xiaomi):<br><input type="text" id="m1" style="width:100%"></div>
            <div>MAC Łazienka (Xiaomi):<br><input type="text" id="m2" style="width:100%"></div>
        </div>
        <div id="save_msg" style="color:var(--ok); height:20px; text-align:center; opacity:0; transition:0.3s;">Zapisano pomyślnie! Trwa restart...</div>
        <button id="btn_save" style="background:var(--accent); color:#fff; width:100%; padding:10px; font-weight:bold; border:none; border-radius:4px; margin-top:5px" onclick="saveSys(this)">ZAPISZ I RESTARTUJ</button>
    </div>
</div>

<script>
var ws;
var pTmt;
var pendingRF = 0;

function toggleTheme() { document.body.classList.toggle('light-theme'); localStorage.setItem('theme', document.body.classList.contains('light-theme') ? 'light' : 'dark'); }
if(localStorage.getItem('theme') === 'light') document.body.classList.add('light-theme');

setInterval(() => { let d = new Date(); document.getElementById('date').innerText = d.toLocaleDateString('pl-PL', {weekday:'long', year:'numeric', month:'long', day:'numeric'}); }, 1000);

function uR(e) { document.getElementById(e.id+'_v').innerText = e.value + '%'; clearTimeout(pTmt); pTmt = setTimeout(()=> { wsSend({t:'preview', k:e.id, v:e.value}); }, 50); }

function toggleLearn(z, btn) {
    if(btn.classList.contains('btn-learn')) { wsSend({t:'cancel_rf'}); btn.classList.remove('btn-learn'); } 
    else { wsSend({t:'learn', z:z}); btn.classList.add('btn-learn'); }
}

function accRF() { wsSend({t:'set_rf', v:pendingRF}); pendingRF = 0; document.getElementById('rf_modal').style.display = 'none'; document.getElementById('rf_overlay').style.display = 'none'; }
function canRF() { wsSend({t:'cancel_rf'}); pendingRF = 0; document.getElementById('rf_modal').style.display = 'none'; document.getElementById('rf_overlay').style.display = 'none'; }

function initWS() {
    ws = new WebSocket("ws://" + window.location.hostname + "/ws");
    ws.onopen = function() { document.getElementById('conn').innerText = '● ONLINE'; document.getElementById('conn').className='status-ok'; ws.send(JSON.stringify({t:"get_init"})); };
    ws.onclose = function() { document.getElementById('conn').innerText = '● OFFLINE'; document.getElementById('conn').className='status-err'; setTimeout(initWS, 2000); };

    ws.onmessage = function(e) {
        var d = JSON.parse(e.data);
        if(d.t == "st") {
            document.getElementById('clock').innerText = d.clk;
            updateLed('led_g', d.g_st); updateLed('led_e', d.e_st);
            
            let db = document.getElementById('door_status');
            if (d.door_st == 1) { db.innerText="BRAMA ZAMKNIĘTA"; db.className="door-status-box door-closed"; } 
            else if (d.door_st == 2) { db.innerText="BRAMA OTWARTA"; db.className="door-status-box door-open"; }
            else { db.innerText="W RUCHU / UCHYLONA"; db.className="door-status-box door-moving"; }
            
            document.getElementById('sens1').innerHTML = d.v1 ? d.t1+"°C | "+d.h1+"% | Bat:"+d.b1+"%" : "<span class='status-err'>BRAK CZUJNIKA</span>";
            document.getElementById('sens2').innerHTML = d.v2 ? d.t2+"°C | "+d.h2+"% | Bat:"+d.b2+"%" : "<span class='status-err'>BRAK CZUJNIKA</span>";
            
            document.getElementById('f1_stat').innerText = d.f1_run ? "PRACA" : "CZUWANIE";
            document.getElementById('f2_stat').innerText = d.f2_run ? "PRACA" : "CZUWANIE";
            
            ['l','b'].forEach(f => {
                ['auto','on','off','timer'].forEach(m => {
                    let btn = document.getElementById('btn_'+f+'_'+m);
                    if(btn) {
                        let curM = (f=='l' ? d.f1_m : d.f2_m);
                        if(curM == m) btn.classList.add('btn-active'); else btn.classList.remove('btn-active');
                    }
                });
            });

            ['g','e'].forEach(f => {
                ['auto','on','off'].forEach(m => {
                    let btn = document.getElementById('btn_'+f+'_'+m);
                    if(btn) {
                        let curM = (f=='g' ? d.g_m : d.e_m);
                        if(curM == m) btn.classList.add('btn-active'); else btn.classList.remove('btn-active');
                    }
                });
            });
            
            document.getElementById('btn_l_g').className = (d.l_z==1) ? 'btn-learn' : '';
            document.getElementById('btn_l_e').className = (d.l_z==2) ? 'btn-learn' : '';

            if(d.l_code && pendingRF == 0) {
                pendingRF = d.l_code;
                document.getElementById('rf_code_text').innerText = "KOD: " + d.l_code;
                document.getElementById('rf_modal').style.display = 'block'; document.getElementById('rf_overlay').style.display = 'block';
            }
        } else if(d.t == "init") {
            for(var key in d.v) { let el = document.getElementById(key); if(el) { el.value = d.v[key]; if (el.type === 'range') uR(el); } }
        }
    };
}

function updateLed(id, state) { let el = document.getElementById(id); el.className = 'led-indicator'; if (state == 0) el.classList.add('led-off'); else if (state == 1) el.classList.add('led-idle'); else el.classList.add('led-active'); }
function wsSend(o) { if(ws && ws.readyState == 1) { try { ws.send(JSON.stringify(o)); } catch(e) { console.log(e); } } }
function s(k,v) { wsSend({t:'set', k:k, v:v}); }

function saveSys(btn) {
    let oldT = btn.innerText; btn.innerText = "ZAPISYWANIE W TOKU..."; btn.disabled = true;
    wsSend({ 
        t:"sys", a:"save", 
        ssid: document.getElementById('ssid').value, pass: document.getElementById('pass').value, 
        m1: document.getElementById('m1').value, m2: document.getElementById('m2').value 
    });
    let m = document.getElementById('save_msg'); m.style.opacity = 1;
    setTimeout(() => { wsSend({t:'sys', a:'restart'}); }, 1500);
}

window.onload = initWS;
</script>
</body>
</html>
)rawliteral";

inline void broadcastInit(AsyncWebSocketClient *client) {
    // Zaktualizowano pod ArduinoJson 7
    JsonDocument doc; 
    doc["t"] = "init"; 
    JsonObject v = doc["v"].to<JsonObject>();
    
    v["n_l"] = sysConfig.bleDesc1; v["n_b"] = sysConfig.bleDesc2; v["n_g"] = sysConfig.name1; v["n_e"] = sysConfig.name2;
    
    v["a_time"] = sysConfig.autoCloseTime;
    v["a_en"] = sysConfig.autoCloseEnabled ? 1 : 0;

    v["g_rf"] = zoneGarage.config.rfCode; v["e_rf"] = zoneEntry.config.rfCode;
    v["g_eff"] = (int)zoneGarage.config.effect; v["e_eff"] = (int)zoneEntry.config.effect;
    v["g_fin"] = zoneGarage.config.fadeInTime; v["g_fout"] = zoneGarage.config.fadeOutTime;
    v["e_fin"] = zoneEntry.config.fadeInTime; v["e_fout"] = zoneEntry.config.fadeOutTime;
    v["g_hld"] = zoneGarage.config.holdTime; v["e_hld"] = zoneEntry.config.holdTime;
    
    v["g_p1_act"] = zoneGarage.config.prof1.activeBrightness; v["g_p1_idl"] = zoneGarage.config.prof1.idleBrightness;
    v["g_p1_f"] = zoneGarage.config.prof1.timeFrom; v["g_p1_t"] = zoneGarage.config.prof1.timeTo;
    v["g_p2_act"] = zoneGarage.config.prof2.activeBrightness; v["g_p2_idl"] = zoneGarage.config.prof2.idleBrightness;
    v["g_p2_f"] = zoneGarage.config.prof2.timeFrom; v["g_p2_t"] = zoneGarage.config.prof2.timeTo;

    v["e_p1_act"] = zoneEntry.config.prof1.activeBrightness; v["e_p1_idl"] = zoneEntry.config.prof1.idleBrightness;
    v["e_p1_f"] = zoneEntry.config.prof1.timeFrom; v["e_p1_t"] = zoneEntry.config.prof1.timeTo;
    v["e_p2_act"] = zoneEntry.config.prof2.activeBrightness; v["e_p2_idl"] = zoneEntry.config.prof2.idleBrightness;
    v["e_p2_f"] = zoneEntry.config.prof2.timeFrom; v["e_p2_t"] = zoneEntry.config.prof2.timeTo;
    
    v["l_hMax"] = fanLaundry.config.humidityMax; v["l_hMin"] = fanLaundry.config.humidityThreshold;
    v["l_hysU"] = fanLaundry.config.hysUpper;    v["l_hysL"] = fanLaundry.config.hysLower;
    v["b_hMax"] = fanBathroom.config.humidityMax;v["b_hMin"] = fanBathroom.config.humidityThreshold;
    v["b_hysU"] = fanBathroom.config.hysUpper;   v["b_hysL"] = fanBathroom.config.hysLower;
    
    v["ssid"] = sysConfig.ssid;
    
    if (strlen(sysConfig.password) > 0) {
        v["pass"] = "********";
    } else {
        v["pass"] = "";
    }
    
    v["m1"] = sysConfig.bleMac1; v["m2"] = sysConfig.bleMac2;
    
    String out; serializeJson(doc, out); client->text(out);
}

inline void broadcastStatus() {
    if(ws.count() == 0) return;
    JsonDocument doc; 
    doc["t"] = "st"; 
    
    doc["door_st"] = (int)garageDoor.currentState;
    
    doc["g_st"] = (zoneGarage.state == ZONE_ACTIVE || zoneGarage.state == ZONE_FADE_IN) ? 2 : (zoneGarage.state == ZONE_IDLE || zoneGarage.state == ZONE_FADE_OUT || zoneGarage.state == ZONE_PREVIEW) ? 1 : 0;
    doc["e_st"] = (zoneEntry.state == ZONE_ACTIVE || zoneEntry.state == ZONE_FADE_IN) ? 2 : (zoneEntry.state == ZONE_IDLE || zoneEntry.state == ZONE_FADE_OUT || zoneEntry.state == ZONE_PREVIEW) ? 1 : 0;
    
    doc["g_m"] = (zoneGarage.mode == LED_AUTO) ? "auto" : (zoneGarage.mode == LED_OFF) ? "off" : "on";
    doc["e_m"] = (zoneEntry.mode == LED_AUTO) ? "auto" : (zoneEntry.mode == LED_OFF) ? "off" : "on";
    
    doc["f1_run"] = fanLaundry.running; doc["f1_m"] = (fanLaundry.config.mode == FAN_AUTO) ? "auto" : (fanLaundry.config.mode == FAN_OFF) ? "off" : (fanLaundry.config.mode == FAN_TIMER) ? "timer" : "on";
    doc["f2_run"] = fanBathroom.running; doc["f2_m"] = (fanBathroom.config.mode == FAN_AUTO) ? "auto" : (fanBathroom.config.mode == FAN_OFF) ? "off" : (fanBathroom.config.mode == FAN_TIMER) ? "timer" : "on";
    
    doc["l_z"] = rfManager.learningZone;
    if(rfManager.lastLearnedCode > 0) { doc["l_code"] = rfManager.lastLearnedCode; rfManager.lastLearnedCode = 0; }
    
    doc["v1"] = bleSensors.sensor1.isValid(); doc["t1"] = String(bleSensors.sensor1.temperature, 1); doc["h1"] = String(bleSensors.sensor1.humidity, 0); doc["b1"] = bleSensors.sensor1.battery;
    doc["v2"] = bleSensors.sensor2.isValid(); doc["t2"] = String(bleSensors.sensor2.temperature, 1); doc["h2"] = String(bleSensors.sensor2.humidity, 0); doc["b2"] = bleSensors.sensor2.battery;

    struct tm ti;
    if(!getLocalTime(&ti, 0) || ti.tm_year < 120) doc["clk"] = "Sync..."; else { char buf[20]; sprintf(buf, "%02d:%02d:%02d", ti.tm_hour, ti.tm_min, ti.tm_sec); doc["clk"] = buf; }
    String out; serializeJson(doc, out); ws.textAll(out);
}

inline void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
    if (type == WS_EVT_DATA) {
        JsonDocument doc;
        if (!deserializeJson(doc, data, len)) {
            String t = doc["t"];
            if (t == "get_init") { broadcastInit(client); }
            else if (t == "door") { if (doc["a"] == "trigger") garageDoor.trigger(); }
            else if (t == "learn") { rfManager.learningZone = doc["z"].as<int>(); }
            else if (t == "cancel_rf") { rfManager.learningZone = 0; rfManager.lastLearnedCode = 0; }
            else if (t == "preview") {
                String k = doc["k"];
                if (k.startsWith("g_")) zoneGarage.preview(doc["v"].as<int>());
                else if (k.startsWith("e_")) zoneEntry.preview(doc["v"].as<int>());
            }
            else if (t == "set") {
                String k = doc["k"]; 
                if(k=="n_l") strlcpy(sysConfig.bleDesc1, doc["v"], 32); else if(k=="n_b") strlcpy(sysConfig.bleDesc2, doc["v"], 32);
                else if(k=="n_g") strlcpy(sysConfig.name1, doc["v"], 32); else if(k=="n_e") strlcpy(sysConfig.name2, doc["v"], 32);
                
                else if(k=="a_time") strlcpy(sysConfig.autoCloseTime, doc["v"], 6);
                else if(k=="a_en") sysConfig.autoCloseEnabled = (doc["v"].as<int>() == 1);
                
                else if(k=="g_rf") zoneGarage.config.rfCode = doc["v"].as<unsigned long>();
                else if(k=="g_eff") zoneGarage.config.effect = (LightEffect)doc["v"].as<int>();
                else if(k=="g_fin") zoneGarage.config.fadeInTime = doc["v"].as<int>();
                else if(k=="g_fout") zoneGarage.config.fadeOutTime = doc["v"].as<int>();
                else if(k=="g_hld") zoneGarage.config.holdTime = doc["v"].as<int>();
                
                else if(k=="g_p1_act") zoneGarage.config.prof1.activeBrightness = doc["v"].as<int>();
                else if(k=="g_p1_idl") zoneGarage.config.prof1.idleBrightness = doc["v"].as<int>();
                else if(k=="g_p1_f") zoneGarage.config.prof1.timeFrom = doc["v"].as<String>();
                else if(k=="g_p1_t") zoneGarage.config.prof1.timeTo = doc["v"].as<String>();
                else if(k=="g_p2_act") zoneGarage.config.prof2.activeBrightness = doc["v"].as<int>();
                else if(k=="g_p2_idl") zoneGarage.config.prof2.idleBrightness = doc["v"].as<int>();
                else if(k=="g_p2_f") zoneGarage.config.prof2.timeFrom = doc["v"].as<String>();
                else if(k=="g_p2_t") zoneGarage.config.prof2.timeTo = doc["v"].as<String>();
                
                else if(k=="e_rf") zoneEntry.config.rfCode = doc["v"].as<unsigned long>();
                else if(k=="e_eff") zoneEntry.config.effect = (LightEffect)doc["v"].as<int>();
                else if(k=="e_fin") zoneEntry.config.fadeInTime = doc["v"].as<int>();
                else if(k=="e_fout") zoneEntry.config.fadeOutTime = doc["v"].as<int>();
                else if(k=="e_hld") zoneEntry.config.holdTime = doc["v"].as<int>();
                
                else if(k=="e_p1_act") zoneEntry.config.prof1.activeBrightness = doc["v"].as<int>();
                else if(k=="e_p1_idl") zoneEntry.config.prof1.idleBrightness = doc["v"].as<int>();
                else if(k=="e_p1_f") zoneEntry.config.prof1.timeFrom = doc["v"].as<String>();
                else if(k=="e_p1_t") zoneEntry.config.prof1.timeTo = doc["v"].as<String>();
                else if(k=="e_p2_act") zoneEntry.config.prof2.activeBrightness = doc["v"].as<int>();
                else if(k=="e_p2_idl") zoneEntry.config.prof2.idleBrightness = doc["v"].as<int>();
                else if(k=="e_p2_f") zoneEntry.config.prof2.timeFrom = doc["v"].as<String>();
                else if(k=="e_p2_t") zoneEntry.config.prof2.timeTo = doc["v"].as<String>();
                
                else if(k=="l_hMax") fanLaundry.config.humidityMax = doc["v"].as<float>();
                else if(k=="l_hMin") fanLaundry.config.humidityThreshold = doc["v"].as<float>();
                else if(k=="l_hysU") fanLaundry.config.hysUpper = doc["v"].as<float>();
                else if(k=="l_hysL") fanLaundry.config.hysLower = doc["v"].as<float>();
                else if(k=="b_hMax") fanBathroom.config.humidityMax = doc["v"].as<float>();
                else if(k=="b_hMin") fanBathroom.config.humidityThreshold = doc["v"].as<float>();
                else if(k=="b_hysU") fanBathroom.config.hysUpper = doc["v"].as<float>();
                else if(k=="b_hysL") fanBathroom.config.hysLower = doc["v"].as<float>();
                
                scheduleSave();
            } 
            else if (t == "sys") {
                if (doc["a"] == "save") {
                    if (doc["ssid"].is<const char*>()) strlcpy(sysConfig.ssid, doc["ssid"], 64);
                    
                    if (doc["pass"].is<const char*>() && strlen(doc["pass"]) > 0 && doc["pass"] != "********") {
                        strlcpy(sysConfig.password, doc["pass"], 64);
                    }
                    
                    if (doc["m1"].is<const char*>()) strlcpy(sysConfig.bleMac1, doc["m1"], 18);
                    if (doc["m2"].is<const char*>()) strlcpy(sysConfig.bleMac2, doc["m2"], 18);
                    saveConfig(); 
                } else if (doc["a"] == "restart") { saveConfig(); delay(200); ESP.restart(); }
            }
            else if (t == "fan") {
                String fan = doc["f"]; String act = doc["a"];
                FanControl& f = (fan == "l") ? fanLaundry : fanBathroom;
                if (act == "auto") { f.config.mode = FAN_AUTO; f.stopFan("Reset na AUTO"); }
                else if (act == "on") { f.config.mode = FAN_SCHEDULE; f.startFan("Manual ON"); }
                else if (act == "off") { f.config.mode = FAN_OFF; f.stopFan("Manual OFF"); }
                else if (act == "timer") { int mins = doc["v"].as<int>(); if(mins > 0) f.startTimer(mins * 60); }
                broadcastStatus();
            }
            else if (t == "led") {
                LedZone& z = (doc["f"] == "g") ? zoneGarage : zoneEntry;
                String act = doc["a"];
                if (act == "auto") z.mode = LED_AUTO;
                else if (act == "on") z.mode = LED_ON;
                else if (act == "off") z.mode = LED_OFF;
                broadcastStatus();
            }
        }
    }
}

inline void setupServer() {
    ws.onEvent(onWsEvent);
    server.addHandler(&ws);
    // Zamieniono deprecated send_P na send
    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){ request->send(200, "text/html", INDEX_HTML); });
    server.begin();
}