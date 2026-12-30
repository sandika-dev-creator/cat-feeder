#pragma once
const char WEB_PAGE[] PROGMEM = R"HTML(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<meta name="theme-color" content="#fff6d8">
<title>Rezukhie's feeder</title>
<style>
:root{--ink:#3a3128;--soft:#7a6c5d;--paper:#fffdf7;--butter:#fff3c4;--butter2:#ffe99a;--line:#e9dcb4;--ok:#5e8c4a;--bad:#c2563a}
*{box-sizing:border-box}
html,body{margin:0;background:var(--paper);color:var(--ink);font:16px/1.45 ui-rounded,"SF Pro Rounded","Segoe UI",system-ui,sans-serif}
body{background-image:radial-gradient(var(--line) 1px,transparent 1.2px);background-size:22px 22px}
main{max-width:520px;margin:0 auto;padding:14px 14px 40px}
h1{font:700 26px/1.1 Georgia,"Times New Roman",serif;margin:6px 0 0;letter-spacing:.2px}
h2{font:700 18px Georgia,serif;margin:0 0 10px}
.sub{color:var(--soft);font-size:14px}
.card{background:#fff;border:2px solid var(--ink);border-radius:18px;padding:16px;margin:14px 0;box-shadow:4px 4px 0 var(--butter2)}
.hero{display:flex;align-items:flex-end;gap:10px;background:var(--butter);border-radius:22px;padding:12px 12px 0;border:2px solid var(--ink);box-shadow:4px 4px 0 var(--ink);position:relative;overflow:hidden}
.bubble{position:absolute;left:150px;top:14px;right:110px;min-width:120px;background:#fff;border:2px solid var(--ink);border-radius:14px;padding:8px 10px;font-size:15px}
.bubble:after{content:"";position:absolute;left:-10px;bottom:12px;width:14px;height:14px;background:#fff;border-left:2px solid var(--ink);border-bottom:2px solid var(--ink);transform:rotate(45deg)}
.row{display:flex;gap:10px;align-items:center;justify-content:space-between}
.big{font:700 34px/1 Georgia,serif}
.muted{color:var(--soft)}
button,.btn{font:inherit;font-weight:600;border:2px solid var(--ink);background:#fff;color:var(--ink);border-radius:12px;padding:9px 14px;cursor:pointer;box-shadow:2px 2px 0 var(--ink)}
button:active{transform:translate(2px,2px);box-shadow:none}
button.main{background:var(--butter2);font-size:18px;padding:12px 20px}
button.small{padding:5px 10px;font-size:14px}
button:disabled{opacity:.5}
input{font:inherit;border:2px solid var(--line);border-radius:10px;padding:6px 8px;background:var(--paper);color:var(--ink);width:100%}
input:focus{outline:none;border-color:var(--ink)}
.stepper{display:flex;align-items:center;gap:6px}
.stepper span{min-width:64px;text-align:center;font:700 22px Georgia,serif}
.paws{display:flex;gap:4px;flex-wrap:wrap;margin-top:6px}
.paws svg{width:20px;height:20px}
.meal{display:grid;grid-template-columns:44px 1fr 86px;gap:8px;align-items:center;padding:6px 0;border-bottom:1px dashed var(--line)}
.meal:last-child{border:0}
.sw{appearance:none;width:40px;height:24px;border-radius:12px;border:2px solid var(--ink);background:#fff;position:relative;cursor:pointer;padding:0}
.sw:before{content:"";position:absolute;width:14px;height:14px;border-radius:50%;background:var(--ink);top:3px;left:3px;transition:.2s}
.sw:checked{background:var(--butter2)}
.sw:checked:before{left:19px}
.log{font-size:14px;max-height:260px;overflow:auto}
.log div{padding:5px 0;border-bottom:1px dashed var(--line)}
.alarm{display:none;background:#fff0e8;border-color:var(--bad);box-shadow:4px 4px 0 #f5c7b4}
.alarm.on{display:block}
details{border:2px solid var(--ink);border-radius:14px;padding:10px 12px;margin:10px 0;background:#fff}
details summary{font-weight:700;cursor:pointer}
details .grid{display:grid;grid-template-columns:1fr 110px;gap:8px 10px;align-items:center;margin-top:10px;font-size:15px}
.toast{position:fixed;left:50%;bottom:18px;transform:translateX(-50%) translateY(120px);background:var(--ink);color:#fff;padding:10px 16px;border-radius:12px;transition:.3s;max-width:90%}
.toast.show{transform:translateX(-50%) translateY(0)}
.bar{height:14px;border:2px solid var(--ink);border-radius:8px;overflow:hidden;background:#fff;margin-top:8px}
.bar i{display:block;height:100%;width:0;background:var(--butter2);transition:width .4s}
footer{text-align:center;color:var(--soft);font-size:13px;margin-top:20px}
/* ---------- the cat ---------- */
#cat{width:140px;height:132px;flex:none}
#cat .tail{transform-origin:96px 112px;animation:tail 3.2s ease-in-out infinite}
#cat .eye{transform-box:fill-box;transform-origin:center;animation:blink 5s infinite}
#cat .ear{transform-box:fill-box;transform-origin:bottom center}
#cat .earL{animation:twitch 7s infinite}
#cat .head{transition:transform .3s}
@keyframes tail{0%,100%{transform:rotate(-8deg)}50%{transform:rotate(14deg)}}
@keyframes blink{0%,92%,100%{transform:scaleY(1)}95%{transform:scaleY(.1)}}
@keyframes twitch{0%,80%,100%{transform:rotate(0)}83%{transform:rotate(-14deg)}86%{transform:rotate(0)}}
#cat.eat .head{animation:bob .5s ease-in-out infinite}
@keyframes bob{50%{transform:translateY(7px)}}
#cat.eat .tail{animation-duration:.9s}
#cat .zz,#cat .q{opacity:0}
#cat.sleep .eye{animation:none;transform:scaleY(.1)}
#cat.sleep .zz{opacity:1;animation:zz 2.4s infinite}
#cat.sleep .tail{animation-duration:8s}
@keyframes zz{0%{transform:translate(0,0);opacity:0}30%{opacity:1}100%{transform:translate(10px,-18px);opacity:0}}
#cat.worry .q{opacity:1;animation:wob 1s infinite}
#cat.worry .earL,#cat.worry .earR{transform:rotate(18deg)}
@keyframes wob{50%{transform:rotate(8deg)}}
.kib{position:absolute;width:9px;height:7px;border-radius:50%;background:#a8743f;border:1.5px solid var(--ink);top:-12px;animation:fall 1s linear infinite;display:none}
.feeding .kib{display:block}
@keyframes fall{80%{opacity:1}to{transform:translateY(125px) rotate(200deg);opacity:0}}
@media (prefers-reduced-motion:reduce){*{animation:none!important}}
</style>
</head>
<body>
<main>
  <div class="row" style="align-items:flex-end">
    <div><h1>Rezukhie's feeder</h1><div class="sub" id="date">&nbsp;</div></div>
    <div class="big" id="clock">--:--</div>
  </div>

  <!-- the cat and what she says -->
  <div class="hero card" id="hero" style="padding-bottom:0;margin-top:14px">
    <span class="kib" style="right:62px;animation-delay:0s"></span>
    <span class="kib" style="right:48px;animation-delay:.33s"></span>
    <span class="kib" style="right:74px;animation-delay:.66s"></span>
    <svg id="cat" viewBox="0 0 140 132" aria-label="a cat">
      <g fill="#fff" stroke="#3a3128" stroke-width="3" stroke-linecap="round" stroke-linejoin="round">
        <path class="tail" d="M96 112 C128 112 132 84 118 72 C112 66 104 70 108 78" fill="none"/>
        <path d="M34 126 C30 96 42 74 66 72 C90 72 102 96 98 126 Z"/>
        <path d="M52 126 v-10 M80 126 v-10" fill="none"/>
        <g class="head">
          <path class="ear earL" d="M40 44 L44 16 L62 34 Z" fill="#ffe99a"/>
          <path class="ear earR" d="M92 44 L88 16 L70 34 Z" fill="#ffe99a"/>
          <ellipse cx="66" cy="52" rx="30" ry="25"/>
          <ellipse class="eye" cx="55" cy="50" rx="3.2" ry="4.5" fill="#3a3128" stroke="none"/>
          <ellipse class="eye" cx="77" cy="50" rx="3.2" ry="4.5" fill="#3a3128" stroke="none"/>
          <path d="M63 58 L69 58 L66 61 Z" fill="#f2a7a0" stroke-width="2"/>
          <path d="M66 61 q-3 5 -7 3 M66 61 q3 5 7 3" fill="none" stroke-width="2"/>
          <path d="M44 58 h-14 M44 62 l-13 4 M88 58 h14 M88 62 l13 4" fill="none" stroke-width="1.8"/>
        </g>
        <text class="zz" x="98" y="22" font-size="16" font-family="Georgia" fill="#3a3128" stroke="none">z</text>
        <text class="q" x="100" y="26" font-size="24" font-family="Georgia" fill="#c2563a" stroke="none">?</text>
      </g>
    </svg>
    <div class="bubble" id="say">Hello!</div>
    <svg viewBox="0 0 120 40" style="width:120px;flex:none;margin-left:auto;margin-bottom:6px">
      <path d="M6 10 h108 l-10 26 h-88 Z" fill="#fff" stroke="#3a3128" stroke-width="3" stroke-linejoin="round"/>
      <path id="food" d="M12 14 h96" stroke="#a8743f" stroke-width="7" stroke-linecap="round" opacity="0"/>
    </svg>
  </div>

  <div class="card alarm" id="alarm">
    <div class="row"><div><b id="alarmText">Alarm</b><div class="sub" id="alarmHelp"></div></div>
    <button class="small" onclick="post('/api/clear')">OK, fixed</button></div>
  </div>

  <!-- feed now -->
  <div class="card">
    <div class="row">
      <div><h2 style="margin:0">Feed now</h2><div class="sub" id="lastTxt">&nbsp;</div></div>
      <div class="stepper"><button class="small" onclick="step(-5)">−</button><span id="g">20 g</span><button class="small" onclick="step(5)">+</button></div>
    </div>
    <div class="row" style="margin-top:12px">
      <button class="main" id="feedBtn" onclick="feedNow()">Give food</button>
      <button id="stopBtn" style="display:none" onclick="post('/api/stop')">Stop</button>
      <div class="sub" id="prog"></div>
    </div>
    <div class="bar" id="barBox" style="display:none"><i id="bar"></i></div>
  </div>

  <!-- today -->
  <div class="card">
    <div class="row">
      <div><div class="sub">In the bowl</div><div class="big" id="bowl">–</div></div>
      <div style="text-align:right"><div class="sub">Given today</div><div class="big"><span id="today">0</span><span class="sub"> / <span id="limit">–</span> g</span></div></div>
    </div>
    <div class="paws" id="paws"></div>
    <div class="sub" style="margin-top:8px" id="next">&nbsp;</div>
  </div>

  <div class="card">
    <h2>Default operating mode</h2>
    <div id="policy"></div>
    <p class="sub" id="policyHelp"></p>
    <div class="row">
      <button id="autoBtn" onclick="changeMode('auto')">Automatic</button>
      <button id="wifiBtn" onclick="changeMode('wifi')">Wi-Fi controlled</button>
    </div>
    <p class="sub" id="lastSuccess"></p>
  </div>
  <!-- meals -->
  <div class="card">
    <h2>Meal times</h2>
    <div id="meals"></div>
    <div class="row" style="margin-top:10px"><span class="sub">Grams per meal on the right</span><button onclick="saveMeals()">Save meals</button></div>
  </div>

  <!-- diary -->
  <div class="card">
    <h2>Diary</h2>
    <div class="log" id="log"><div class="muted">Nothing yet.</div></div>
  </div>

  <!-- settings -->
  <details>
    <summary>Scale</summary>
    <p class="sub">1. Empty bowl on the plate, press <b>Set to 0</b>. 2. Put a known weight in the bowl, type it, press <b>Calibrate</b>.</p>
    <div class="row"><button onclick="post('/api/tare')">Set to 0</button>
      <div class="stepper" style="gap:8px"><input id="calw" type="number" value="100" style="width:80px"><span class="sub" style="min-width:0;font:inherit">g</span>
      <button onclick="post('/api/scalecal','w='+val('calw'))">Calibrate</button></div></div>
  </details>
  <details>
    <summary>Auger test</summary>
    <p class="sub">One slow turn. Use it after cleaning, or to check a jam is gone.</p>
    <div class="row"><button onclick="post('/api/jog','d=f')">1 turn forward</button><button onclick="post('/api/jog','d=b')">1 turn back</button></div>
    <p class="sub" id="sensorTxt"></p>
  </details>
  <details>
    <summary>Feeding settings</summary>
    <div class="grid">
      <label for="s_limit">Daily limit (g)</label><input id="s_limit" type="number">
      <label for="s_maxbowl">Skip a meal if the bowl still has (g)</label><input id="s_maxbowl" type="number">
      <label for="s_gpt">Grams per turn (learned by itself)</label><input id="s_gpt" type="number" step="0.1">
      <label for="s_inflight">Food still falling (g)</label><input id="s_inflight" type="number" step="0.5">
      <label for="s_rpm">Auger speed (rpm)</label><input id="s_rpm" type="number">
      <label for="s_back">Step back after each turn (turns)</label><input id="s_back" type="number" step="0.05">
      <label for="s_screen">Screen off after (s)</label><input id="s_screen" type="number">
      <label for="s_usescale">Use the scale</label><input id="s_usescale" type="checkbox" class="sw">
    </div>
    <div class="row" style="margin-top:10px"><span></span><button onclick="saveSettings()">Save</button></div>
  </details>
  <details>
    <summary>Clock</summary>
    <div class="row"><button onclick="syncPhoneTime()">Set clock from phone</button></div>
  </details>
  <details>
    <summary>Wi-Fi</summary>
    <div class="grid">
      <label for="w_ssid">Home Wi-Fi name</label><input id="w_ssid">
      <label for="w_pass">Home Wi-Fi password</label><input id="w_pass" type="password">
      <label for="w_ap">Feeder hotspot password (8+)</label><input id="w_ap" type="password" placeholder="unchanged">
    </div>
    <div class="row" style="margin-top:10px"><button id="offBtn" onclick="post('/api/wifioff')">Wi-Fi off now</button><button onclick="saveWifi()">Save</button></div>
    <p class="sub">In Automatic, Wi-Fi turns off five minutes after the last dashboard request. Close this page to start the timeout. Select Wi-Fi on the feeder to bring it back.</p>
  </details>

  <footer id="foot">&nbsp;</footer>
</main>
<div class="toast" id="toast"></div>

<script>
const $=id=>document.getElementById(id);
let S=null,grams=20,demo=location.protocol==="file:",timeSent=false,mealsDrawn=false;
const HELP={"Auger jammed":"The auger is stuck. Unplug, free it by hand, then press OK.",
            "Tank empty?":"No food came out. Fill the tank.","Angle sensor/magnet":"Check the magnet on the auger."};

function toast(t){const e=$('toast');e.textContent=t;e.classList.add('show');clearTimeout(e._t);e._t=setTimeout(()=>e.classList.remove('show'),2600)}
function val(id){return encodeURIComponent($(id).value)}
async function post(url,body=''){
  if(demo){toast('Preview only. Nothing saved.');return {ok:true}}
  try{const r=await fetch(url,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body});
      const j=await r.json();toast(j.msg||'Done');setTimeout(load,400);return j}
  catch(e){toast('No answer from the feeder');return {ok:false}}
}
async function changeMode(mode){
  if(mode==='wifi'&&!confirm('Pause all scheduled meals and keep Wi-Fi on until you choose Automatic?'))return;
  const result=await post('/api/mode','mode='+mode);
  if(result.ok && demo){S.automatic=mode==='auto';render()}
}
function step(d){grams=Math.min(60,Math.max(5,grams+d));$('g').textContent=grams+' g'}
function feedNow(){post('/api/feed','g='+grams)}
function syncPhoneTime(){return post('/api/time','epoch='+Math.floor(Date.now()/1000))}

function pawSvg(full){return `<svg viewBox="0 0 20 20"><g fill="${full?'#3a3128':'none'}" stroke="#3a3128" stroke-width="1.5">
<ellipse cx="10" cy="13" rx="5" ry="4"/><circle cx="4" cy="8" r="2"/><circle cx="8" cy="4.5" r="2"/><circle cx="12" cy="4.5" r="2"/><circle cx="16" cy="8" r="2"/></g></svg>`}

function drawMeals(){
  $('meals').innerHTML=S.meals.map((m,i)=>`<div class="meal">
    <input type="checkbox" class="sw" id="e${i}" ${m.on?'checked':''} aria-label="meal ${i+1} on">
    <input type="time" id="t${i}" value="${m.t}">
    <div class="stepper" style="gap:4px"><input type="number" id="g${i}" value="${m.g}" min="1" max="100"><span class="sub" style="min-width:0;font:inherit">g</span></div></div>`).join('');
  mealsDrawn=true;
}
function saveMeals(){
  const p=S.meals.map((m,i)=>`e${i}=${$('e'+i).checked?1:0}&t${i}=${$('t'+i).value}&g${i}=${$('g'+i).value}`).join('&');
  post('/api/meals',p);
}
function fillSettings(){
  const s=S.set; for(const k of ['limit','maxbowl','gpt','inflight','rpm','back','screen']) $('s_'+k).value=s[k];
  $('s_usescale').checked=s.usescale; $('w_ssid').value=S.ssid||'';
}
function saveSettings(){
  const p=['limit','maxbowl','gpt','inflight','rpm','back','screen'].map(k=>k+'='+val('s_'+k)).join('&')+'&usescale='+($('s_usescale').checked?1:0);
  post('/api/settings',p);
}
function saveWifi(){
  let p='ssid='+val('w_ssid')+'&pass='+val('w_pass'); if($('w_ap').value) p+='&ap='+val('w_ap');
  post('/api/wifi',p);
}

function sayLine(){
  if(S.alarm) return S.alarm==='Auger jammed'?"Something is stuck in there…":"My tank looks empty!";
  if(S.busy) return "Food is coming! "+Math.round(S.delivered)+" of "+Math.round(S.target)+" g";
  if(S.automatic===false) return "Wi-Fi controlled. Use Feed Now.";
  if(!S.clock) return "Set the clock to resume automatic meals.";
  const h=+S.time.slice(0,2);
  if(h>=23||h<5) return "Sleeping. Next meal at "+(S.next||'–')+".";
  if(S.scale&&S.bowl>3) return "There's still "+Math.round(S.bowl)+" g in my bowl.";
  if(S.next) return "Next meal at "+S.next+(S.nextIn>=0?" (in "+fmtMin(S.nextIn)+")":"")+".";
  return "No meals planned. Set some below!";
}
function fmtMin(m){return m<60?m+' min':Math.floor(m/60)+' h '+(m%60?m%60+' min':'')}

function render(){
  $('clock').textContent=S.time; $('date').textContent=S.date||'';
  $('say').textContent=sayLine();
  const cat=$('cat'); const h=+S.time.slice(0,2);
  cat.setAttribute('class',S.alarm?'worry':S.busy?'eat':(h>=23||h<5)?'sleep':'');
  $('hero').classList.toggle('feeding',S.busy);
  $('food').setAttribute('opacity',S.scale&&S.bowl>2?Math.min(1,S.bowl/25):0);
  $('alarm').classList.toggle('on',!!S.alarm); $('alarmText').textContent=S.alarm; $('alarmHelp').textContent=HELP[S.alarm]||'';
  const auto=S.automatic!==false, trouble=S.storage===false;
  $('policy').textContent=(auto?'Automatic':'Wi-Fi controlled')+' | Clock '+(S.clock?'set':'unset');
  $('policyHelp').textContent=trouble?'Storage error. Schedule paused.':!auto?'Schedule paused. Wi-Fi stays on.':!S.clock?'Schedule paused. Set the clock below.':'Enabled meals run even when Wi-Fi is off.';
  $('lastSuccess').textContent='Last completed feed: '+(S.success||'None recorded');
  $('autoBtn').disabled=auto||S.busy;
  $('wifiBtn').disabled=!auto||S.busy;
  $('offBtn').disabled=!auto;
  $('feedBtn').disabled=S.busy||trouble; $('stopBtn').style.display=S.busy?'':'none';
  $('barBox').style.display=S.busy?'':'none'; $('bar').style.width=(S.target?Math.min(100,S.delivered/S.target*100):0)+'%';
  $('prog').textContent=S.busy?Math.round(S.delivered)+' / '+Math.round(S.target)+' g':'';
  $('lastTxt').textContent=S.last||'';
  $('bowl').textContent=S.scale?Math.round(S.bowl)+' g':'no scale';
  $('today').textContent=Math.round(S.today); $('limit').textContent=S.limit;
  const n=10,full=Math.round(Math.min(1,S.today/S.limit)*n); $('paws').innerHTML=Array.from({length:n},(_,i)=>pawSvg(i<full)).join('');
  $('next').textContent=!auto||!S.clock||trouble?'Schedule paused':S.next?'Next meal '+S.next+(S.nextIn>=0?' · in '+fmtMin(S.nextIn):''):'No meals switched on';
  $('sensorTxt').textContent=S.sensor?'Angle sensor OK, auger at '+Math.round(S.angle)+'°':'Angle sensor or magnet not found: feeding still works, without jam checks.';
  $('foot').textContent='firmware '+S.fw+' · '+(S.wifi==='hotspot'?'feeder hotspot':'home Wi-Fi')+' · '+S.ip;
  if(!mealsDrawn){drawMeals();fillSettings()}
}
async function loadLog(){
  try{const j=demo?{log:DEMO_LOG}:await (await fetch('/api/log')).json();
      $('log').innerHTML=j.log.length?j.log.map(l=>`<div>${l.replace(/&/g,'&amp;').replace(/</g,'&lt;')}</div>`).join(''):'<div class="muted">Nothing yet.</div>'}catch(e){}
}
async function load(){
  try{
    S=demo?DEMO:await (await fetch('/api/status',{cache:'no-store'})).json();
    if(!timeSent&&!demo&&!S.clock){timeSent=true;await syncPhoneTime()}
    render();
  }catch(e){ $('policy').textContent='Disconnected. Reconnecting…';$('feedBtn').disabled=true; }
  loadLog();
}
const DEMO={fw:"2.3.0",automatic:true,storage:true,time:new Date().toTimeString().slice(0,5),date:new Date().toDateString().slice(0,10),clock:true,busy:false,target:0,delivered:0,alarm:"",
  last:"Meal: 20 g",scale:true,bowl:6,sensor:true,angle:123,today:40,limit:120,next:"18:00",nextIn:95,wifi:"home",ip:"192.168.1.42",ssid:"MyHome",
  set:{limit:120,maxbowl:30,gpt:8.2,inflight:1.5,rpm:40,back:0.25,usescale:true,screen:60},
  meals:[{on:true,t:"07:00",g:20},{on:true,t:"12:00",g:20},{on:true,t:"18:00",g:20},{on:false,t:"22:00",g:20},{on:false,t:"03:00",g:20},{on:false,t:"15:00",g:20}]};
const DEMO_LOG=["19/12 12:00  Meal: 20 g","19/12 11:58  Since the last feed the cat ate 18 g","19/12 07:00  Meal: 20 g"];
load(); setInterval(load,2500);
</script>
</body>
</html>
)HTML";
