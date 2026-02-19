// The page this board serves. Kept in flash.
#pragma once
#include <Arduino.h>

const char PAGE[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Cat feeder</title>
<style>
:root{--bg:#f2f5f4;--card:#fff;--ink:#16201c;--dim:#56645e;--line:#d3dbd7;--accent:#0a6e4b;--on:#fff;--bad:#b3261e}
@media(prefers-color-scheme:dark){:root{--bg:#0f1412;--card:#18201d;--ink:#e6eeea;--dim:#97a69f;--line:#2b3632;--accent:#53c794;--on:#08150f;--bad:#ff8f85}}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:16px/1.45 system-ui,sans-serif}
header,main{max-width:680px;margin:auto;padding:16px}header{padding-bottom:0}h1{font-size:1.4rem;margin:0}p{margin:0}
.link,.note{color:var(--dim);font-size:.92rem}.bad{color:var(--bad)}
.grid{display:grid;grid-template-columns:repeat(auto-fit,minmax(150px,1fr));gap:12px;margin-top:12px}
.card{background:var(--card);border:1px solid var(--line);border-radius:10px;padding:14px}main>.card{margin-top:12px}
.card h2{font-size:.92rem;font-weight:600;color:var(--dim);margin:0 0 4px}
.val{font-size:2rem;font-weight:650;line-height:1.2;font-variant-numeric:tabular-nums}.val small{font-size:1rem;font-weight:500;color:var(--dim)}
button,input,select{font:inherit;color:inherit}button{background:var(--accent);color:var(--on);border:0;border-radius:8px;padding:10px 16px;min-height:44px;cursor:pointer}
button.alt{background:none;color:var(--accent);box-shadow:inset 0 0 0 1px var(--accent)}button:disabled{opacity:.45;cursor:default}
:focus-visible{outline:3px solid var(--accent);outline-offset:2px}
input,select{background:var(--bg);border:1px solid var(--line);border-radius:8px;padding:9px;min-height:44px;max-width:100%}
.row{display:flex;flex-wrap:wrap;gap:10px;align-items:end;margin-top:10px}label{display:grid;gap:4px;font-size:.92rem;color:var(--dim)}
meter{width:100%;height:18px}table{width:100%;border-collapse:collapse;font-variant-numeric:tabular-nums}td,th{text-align:left;padding:7px 4px;border-top:1px solid var(--line);font-size:.95rem}
.tank{height:150px;border:2px solid var(--line);border-top:0;border-radius:0 0 10px 10px;display:flex;align-items:end;overflow:hidden}.tank i{display:block;width:100%;background:var(--accent);transition:height .5s}
svg{display:block;width:100%;height:120px}polyline{fill:none;stroke:var(--accent);stroke-width:2;vector-effect:non-scaling-stroke}
</style>
</head>
<body>
<header><h1>Cat feeder</h1><p id="link" class="link">Connecting</p></header>
<main>
<section class="grid">
<div class="card"><h2>Bowl</h2><p class="val"><span id="level">--</span> <small>%</small></p><meter id="bar" min="0" max="100" low="20" high="50" optimum="100" value="0"></meter><p class="note" id="bowlnote"></p></div>
<div class="card"><h2>Today</h2><p class="val" id="feeds">--</p><p class="note" id="last"></p></div>
<div class="card"><h2>Clock</h2><p class="val" id="clock">--</p><p class="note" id="clocknote"></p></div>
</section>
<div class="row"><button id="feed">Feed now</button><p id="msg" class="note" role="status"></p></div>
<section class="card"><h2>Meal times</h2><div id="meals"></div></section>
</main>
<script>
const $=id=>document.getElementById(id);
const num=(v,d=1)=>v==null?'--':Number(v).toFixed(d);
const set=(id,v)=>{$(id).textContent=v};
function link(ok){$('link').textContent=ok?'Live from the device':'No answer from the device. Retrying.';$('link').className=ok?'link':'link bad'}
function poll(render,ms){const tick=async()=>{try{const r=await fetch('/api/state',{cache:'no-store'});if(!r.ok)throw 0;render(await r.json());link(true)}catch(e){link(false)}setTimeout(tick,ms||2000)};tick()}
async function send(url,form){let text='No answer from the device.',ok=false;try{const r=await fetch(url,{method:'POST',body:new URLSearchParams(form||{})});ok=r.ok;text=await r.text()}catch(e){}if($('msg')){$('msg').textContent=text;$('msg').className=ok?'note':'note bad'}return ok}
const hm=m=>String(m/60|0).padStart(2,'0')+':'+String(m%60).padStart(2,'0');
for(let i=0;i<3;i++)$('meals').insertAdjacentHTML('beforeend',`<form class="row" data-slot="${i}"><label>Meal ${i+1}<input type="time" name="t" required></label><label>Enabled<select name="on"><option value="1">Yes</option><option value="0">No</option></select></label><button class="alt">Save</button></form>`);
const forms=[...document.forms];let filled=false;
forms.forEach(f=>f.onsubmit=e=>{e.preventDefault();const[h,m]=f.t.value.split(':');send('/api/meal',{slot:f.dataset.slot,minute:h*60+ +m,enabled:f.elements.on.value})});
$('feed').onclick=()=>send('/api/feed');
poll(s=>{set('level',num(s.level,0));$('bar').value=s.level||0;set('bowlnote',s.level==null?'The bowl sensor is not answering, so top-ups are paused.':'');
set('feeds',`${s.feedsToday} of ${s.maxFeeds}`);set('last',s.lastFeed);set('clock',s.timeKnown?s.time:'--');set('clocknote',s.timeKnown?'':'Waiting for internet time. Meals start once it is known.');
$('feed').disabled=s.gateOpen;if(!filled){filled=true;s.meals.forEach((m,i)=>{forms[i].t.value=hm(m.minute);forms[i].elements.on.value=m.enabled?1:0})}});
</script>
</body>
</html>
)HTML";
