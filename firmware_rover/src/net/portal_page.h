// Setup + remote page served at http://192.168.4.1 while setup mode is on.
#pragma once
#include <Arduino.h>

static const char PAGE[] PROGMEM = R"HTML(<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,user-scalable=no">
<title>Rover</title><style>
body{font-family:system-ui,sans-serif;background:#1f1f22;color:#f4efe6;margin:0;padding:16px;max-width:420px;margin:auto}
h1{font-size:20px;margin:4px 0 12px;text-align:center}
h2{font-size:15px;margin:20px 0 8px;opacity:.8}
.card{background:#2b2b30;border-radius:14px;padding:14px}
label{display:block;font-size:13px;opacity:.8;margin:10px 0 4px}
input,select{width:100%;box-sizing:border-box;font-size:16px;padding:10px;border-radius:10px;border:1px solid #444;background:#1f1f22;color:#f4efe6}
.row{display:flex;gap:8px;align-items:center;margin-top:10px}.row input{width:auto}
button{font-size:16px;border:0;border-radius:12px;background:#e8743b;color:#fff;padding:12px 16px}
button:active{background:#c45a24}
.wide{width:100%;margin-top:14px}
.pad{display:grid;grid-template-columns:repeat(3,80px);grid-template-rows:repeat(3,80px);gap:8px;justify-content:center;touch-action:none;user-select:none;-webkit-user-select:none}
.pad button{font-size:26px;padding:0}
.mood{margin-top:12px;display:flex;gap:6px;justify-content:center;flex-wrap:wrap}
.mood button{font-size:14px;padding:10px 12px;background:#5b5f6b}
#st{font-size:14px;line-height:1.6}
.grey{background:#5b5f6b}
</style></head><body>
<h1 id="name">Rover</h1>
<div class="card" id="st">...</div>

<h2>Home Wi-Fi (for the clock's internet time)</h2>
<div class="card">
<label>Network</label><input id="ssid" list="nets" autocomplete="off" placeholder="scanning...">
<datalist id="nets"></datalist>
<label>Password</label><input id="pass" type="password" autocomplete="off">
<label>Time zone</label><select id="tz">
<option data-i="Australia/Sydney Australia/Melbourne Australia/Canberra Australia/Hobart" value="AEST-10AEDT,M10.1.0,M4.1.0/3">Sydney, Melbourne, Canberra, Hobart</option>
<option data-i="Australia/Brisbane" value="AEST-10">Brisbane</option>
<option data-i="Australia/Adelaide" value="ACST-9:30ACDT,M10.1.0,M4.1.0/3">Adelaide</option>
<option data-i="Australia/Darwin" value="ACST-9:30">Darwin</option>
<option data-i="Australia/Perth" value="AWST-8">Perth</option>
<option data-i="Pacific/Auckland" value="NZST-12NZDT,M9.5.0,M4.1.0/3">Auckland</option>
<option data-i="Asia/Tokyo Asia/Seoul" value="JST-9">Tokyo, Seoul</option>
<option data-i="Asia/Singapore Asia/Shanghai Asia/Hong_Kong Asia/Kuala_Lumpur Asia/Manila" value="<+08>-8">Singapore, China, Hong Kong (UTC+8)</option>
<option data-i="Asia/Ho_Chi_Minh Asia/Saigon Asia/Bangkok Asia/Jakarta" value="<+07>-7">Vietnam, Thailand (UTC+7)</option>
<option data-i="Asia/Kolkata Asia/Calcutta" value="IST-5:30">India</option>
<option data-i="Europe/London Europe/Dublin" value="GMT0BST,M3.5.0/1,M10.5.0">London</option>
<option data-i="Europe/Berlin Europe/Paris Europe/Amsterdam Europe/Rome Europe/Madrid" value="CET-1CEST,M3.5.0,M10.5.0/3">Central Europe</option>
<option data-i="America/New_York America/Toronto" value="EST5EDT,M3.2.0,M11.1.0">New York</option>
<option data-i="America/Chicago" value="CST6CDT,M3.2.0,M11.1.0">Chicago</option>
<option data-i="America/Los_Angeles America/Vancouver" value="PST8PDT,M3.2.0,M11.1.0">Los Angeles</option>
<option data-i="UTC Etc/UTC" value="UTC0">UTC</option>
</select>
<div class="row"><input id="h24" type="checkbox"><span>24-hour clock</span></div>
<button class="wide" onclick="save()">Save and sync time</button>
</div>

<h2 id="rh">Remote</h2>
<div class="card">
<div id="drv"><div class="pad">
<span></span><button data-l="1" data-r="1">&#9650;</button><span></span>
<button data-l="-1" data-r="1">&#9664;</button><span></span><button data-l="1" data-r="-1">&#9654;</button>
<span></span><button data-l="-1" data-r="-1">&#9660;</button><span></span>
</div>
<label>Speed <input id="spd" type="range" min="80" max="255" value="170"></label></div>
<div class="mood">
<button onclick="m('happy')">Happy</button><button onclick="m('excited')">Excited</button>
<button onclick="m('zoomies')">Zoomies</button><button onclick="m('grumpy')">Grumpy</button>
<button onclick="m('love')">Love</button><button onclick="m('sleep')">Sleepy</button>
</div>
</div>
<button class="wide grey" onclick="fetch('/done').then(()=>{document.body.innerHTML='<h1>Bye! Setup closed.</h1>'})">Done: close setup</button>

<script>
const $=id=>document.getElementById(id);
let AP='the rover Wi-Fi';
// One request at a time: the rover's web server handles a single connection at once.
async function get(u,o){for(let i=0;i<4;i++){try{const r=await fetch(u,Object.assign({cache:'no-store'},o||{}));if(r.ok)return r;}catch(e){}await new Promise(z=>setTimeout(z,700));}throw new Error('no answer');}
async function init(){
 await get('/settime?t='+Math.floor(Date.now()/1000)).catch(()=>{});
 const c=await get('/config').then(r=>r.json()).catch(()=>null);
 if(c)cfg(c);
 scan();st();setInterval(st,4000);
}
function cfg(c){
 if(c.name)document.title=$('name').textContent=c.name;
 if(c.ap)AP=c.ap;
 if(c.drive===false){$('drv').style.display='none';$('rh').textContent='Moods';}
 $('ssid').value=c.ssid;$('h24').checked=c.h24;
 const z=Intl.DateTimeFormat().resolvedOptions().timeZone;let hit=false;
 for(const o of $('tz').options){if(o.value==c.tz){o.selected=true;hit=true;}}
 if(!c.ssid){for(const o of $('tz').options){if(o.dataset.i.split(' ').includes(z)){o.selected=true;}}}
 else if(!hit){const o=new Option('Saved: '+c.tz,c.tz,true,true);$('tz').add(o,0);}
}
function scan(){get('/scan').then(r=>r.json()).then(j=>{
 if(j.busy){setTimeout(scan,1500);return;}
 $('nets').replaceChildren(...j.nets.map(n=>{const o=document.createElement('option');o.value=n;return o;}));
 $('ssid').placeholder=j.nets.length?'pick or type':'none found, type the name';
}).catch(()=>setTimeout(scan,3000));}
let saving=false;
async function save(){
 if(!$('ssid').value){$('st').textContent='Pick or type your Wi-Fi name first.';return;}
 const b=new URLSearchParams({ssid:$('ssid').value,pass:$('pass').value,tz:$('tz').value,h24:$('h24').checked?1:0,t:Math.floor(Date.now()/1000)});
 saving=true;$('st').textContent='Saving...';
 try{await get('/save',{method:'POST',body:b});$('st').textContent='Saved. Connecting to '+$('ssid').value+'...';}
 catch(e){$('st').textContent='Could not reach the rover. Check you are still on '+AP+', then Save again.';}
 saving=false;
}
function st(){if(saving)return;fetch('/status',{cache:'no-store'}).then(r=>r.json()).then(j=>{
 let b=j.pct<0?'not wired':`${j.v.toFixed(2)} V, ${j.pct}%`;
 if(j.chg)b+=' &#9889; charging';else if(j.full)b+=' &#9889; full';
 $('st').innerHTML=`Clock: <b>${j.time}</b><br>Internet time: ${j.sync}<br>Battery: ${b}`;
}).catch(()=>{});}
init();
let t=null,cur=null;
function send(){if(!cur)return;const s=+$('spd').value;fetch(`/drive?l=${cur[0]*s}&r=${cur[1]*s}`).catch(()=>{});}
document.querySelectorAll('.pad button').forEach(b=>{
 b.addEventListener('pointerdown',e=>{e.preventDefault();b.setPointerCapture(e.pointerId);cur=[+b.dataset.l,+b.dataset.r];send();clearInterval(t);t=setInterval(send,150);});
 const up=()=>{cur=null;clearInterval(t);fetch('/drive?l=0&r=0').catch(()=>{});};
 b.addEventListener('pointerup',up);b.addEventListener('pointercancel',up);
});
function m(x){fetch('/mood?m='+x);}
</script></body></html>)HTML";
