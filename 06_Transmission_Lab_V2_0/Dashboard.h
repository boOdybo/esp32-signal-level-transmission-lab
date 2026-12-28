#pragma once
#include <Arduino.h>
const char DASHBOARD[] PROGMEM = R"GRID(<!doctype html>
<html lang="en"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1"><title>TronicsHub | Grid Lab</title>
<style>
:root{color-scheme:light;--bg:#f3f5f2;--surface:#fff;--ink:#172522;--muted:#62716c;--border:#d8dfda;--green:#14764f;--red:#bd392e;--gold:#9a6215;--shadow:0 8px 24px #17252208}*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:15px system-ui,-apple-system,sans-serif}header{background:#1c322b;color:#fff;padding:19px max(20px,calc((100vw - 1120px)/2));display:flex;align-items:center;justify-content:space-between;gap:12px}header small{color:#c3d2c9;font-size:12px}header strong{display:block;font-size:21px;letter-spacing:-.4px}.connection{white-space:nowrap;font-weight:600;padding:7px 12px;border:1px solid #789486;border-radius:7px;color:#e1f5e7}.connection.off{color:#ffd9d6;border-color:#b97a78}main{max-width:1160px;margin:auto;padding:22px 20px 40px}section{background:var(--surface);border:1px solid var(--border);border-radius:12px;padding:18px;box-shadow:var(--shadow);min-width:0}.overview{display:grid;grid-template-columns:1.15fr 1fr 1fr;gap:12px}.label{font-size:12px;color:var(--muted);font-weight:600;text-transform:uppercase;letter-spacing:.06em}.value{font-size:29px;font-weight:700;letter-spacing:-.7px;margin:5px 0;overflow-wrap:anywhere}.sub{color:var(--muted);font-size:13px}.ok{color:var(--green)}.bad{color:var(--red)}.warn{color:var(--gold)}.diagram{margin-top:14px}h2{font-size:16px;margin:0 0 12px}.linecards{display:grid;grid-template-columns:repeat(4,1fr);gap:8px;margin-top:10px}.linecard{border:1px solid var(--border);border-radius:8px;padding:10px;display:flex;align-items:center;gap:8px}.dot{display:inline-block;width:13px;height:13px;border-radius:50%;border:1px solid #0002;flex:none}.linecard b{display:block}.linecard small{color:var(--muted)}.details{display:grid;grid-template-columns:1fr 1fr;gap:14px;margin-top:14px}.metrics{display:grid;grid-template-columns:1fr 1fr;gap:12px}.metrics>div{border-bottom:1px solid var(--border);padding-bottom:9px}.metrics strong{display:block;font-size:20px;font-variant-numeric:tabular-nums;margin-top:4px}.scroll{overflow-x:auto}table{width:100%;border-collapse:collapse;font-variant-numeric:tabular-nums;white-space:nowrap}th,td{text-align:right;padding:9px 8px;border-bottom:1px solid #e8eeea;font-size:13px}th:first-child,td:first-child{text-align:left}th{color:var(--muted);font-size:12px}td.coupled{background:#e2f3e9;color:#075c3b;font-weight:700}.actions{display:flex;gap:8px;flex-wrap:wrap;margin:12px 0}button{border:1px solid #bac7bf;background:#fff;border-radius:7px;padding:10px 13px;font:600 14px system-ui;color:#1a362a;cursor:pointer}button.primary{background:#14764f;color:white;border-color:#14764f}button:disabled{opacity:.45;cursor:not-allowed}#msg{font-size:13px;color:var(--muted);margin:10px 0}#history{margin-top:14px}.note{font-size:12px;color:var(--muted);line-height:1.5;margin:10px 0 0}svg{width:100%;height:auto;display:block;max-height:290px}.meta{display:flex;gap:16px;color:var(--muted);font-size:12px;flex-wrap:wrap;margin-top:16px}.stale main{opacity:.72}.stale .dot{background:#c3c9c5!important}@media(max-width:720px){main{padding:14px 10px}.overview{grid-template-columns:1fr 1fr}.overview section:first-child{grid-column:span 2}.details{grid-template-columns:1fr}section{padding:13px}.value{font-size:23px}.linecards{grid-template-columns:repeat(2,1fr)}header{padding:14px 10px}.linecard{padding:8px}.metrics strong{font-size:18px}}
</style></head><body>
<header><div><small>TRONICSHUB / ELECTRONICS LAB</small><strong>Transmission Line Monitor</strong></div><div class="connection off" id="connection">Connecting</div></header>
<main>
<div class="overview">
<section><div class="label">Network state</div><div class="value" id="status">Waiting…</div><div class="sub" id="fault">Awaiting hardware data</div></section>
<section><div class="label">Fault location</div><div class="value" id="km">—</div><div class="sub" id="tower">—</div></section>
<section><div class="label">Excitation current</div><div class="value" id="current">—</div><div class="sub">Estimated source current, mA</div></section>
</div>
<section class="diagram"><h2>Four-conductor line model</h2>
<svg viewBox="0 0 760 240" role="img" aria-label="Four towers and four independently tested lines">
<g id="towers"></g><g id="wires"></g><g id="marker"></g>
</svg><div class="linecards" id="linecards"></div>
<p class="note">3.3 V sequential excitation. LEDs show the detected short-circuit state; they do not verify line continuity or perform power isolation.</p></section>
<div class="details">
<section><h2>Live voltage matrix</h2><div class="scroll"><table><thead><tr><th>Excite</th><th>R</th><th>Y</th><th>B</th><th>N</th></tr></thead><tbody id="matrix"></tbody></table></div><p class="note">Volts at ADC nodes. Off-diagonal values are used to estimate faults. Diagonal values near 3.3 V can saturate.</p></section>
<section><h2>Model measurements</h2><div class="metrics">
<div><div class="label">Sense voltage</div><strong id="sense">—</strong></div><div><div class="label">Return branch</div><strong id="return">—</strong></div>
<div><div class="label">Nominal distance estimate</div><strong id="estimate">—</strong></div><div><div class="label">Model error</div><strong id="error">—</strong></div>
<div><div class="label">Match margin</div><strong id="margin">—</strong></div><div><div class="label">LCD 20×4</div><strong id="lcd">—</strong></div>
</div><div class="actions"><button id="cal" class="primary" disabled>Calibrate</button><button id="reset" disabled>Recheck</button></div><div id="msg">Connecting…</div><p class="note">Remove every fault jumper before calibration. The baseline is stored in ESP32 flash; the history below is volatile.</p></section>
</div>
<section id="history"><h2>Recent confirmed faults</h2><div class="scroll"><table><thead><tr><th>Uptime (s)</th><th>Fault</th><th>Tower</th><th>Distance (km)</th><th>Source (mA)</th><th>Error (mV)</th></tr></thead><tbody id="log"><tr><td colspan="6">No data</td></tr></tbody></table></div></section>
<div class="meta"><span id="scan">Scans: —</span><span id="uptime">Uptime: —</span><span id="clients">Clients: —</span><span>V2.0 · 16 line resistors / 44 short models</span></div>
</main>
<script>
'use strict';
const $=id=>document.getElementById(id), line=['R','Y','B','N'], color=['#d6493d','#bb8a13','#3475c3','#238957'], ns='http://www.w3.org/2000/svg';
const tx=[190,355,520,685], ly=[52,78,104,130];let connected=false;
function el(tag,attr={},text){const n=document.createElementNS(ns,tag);for(const [k,v]of Object.entries(attr))n.setAttribute(k,v);if(text!==undefined)n.textContent=text;return n}
function add(parent,tag,a,t){parent.appendChild(el(tag,a,t))}
function diagram(d){
 const tw=$('towers'),w=$('wires'),mark=$('marker');tw.replaceChildren();w.replaceChildren();mark.replaceChildren();
 for(let i=0;i<4;i++){let x=tx[i],active=d.state==='FAULT'&&d.tower===i+1,c=active?'#c94237':'#9ba9a0';
 add(tw,'path',{d:'M'+x+' 18 L'+(x-19)+' 194 H'+(x+19)+' Z M'+(x-12)+' 136 H'+(x+12)+' M'+(x-8)+' 88 H'+(x+8)+' M'+(x-19)+' 194 L'+(x+12)+' 136 L'+(x-8)+' 88 L'+x+' 18',fill:'none',stroke:c,'stroke-width':1.8});
 add(tw,'text',{x,y:219,'text-anchor':'middle',fill:active?'#b23830':'#53665b','font-size':14,'font-weight':active?'700':'500'},'T'+(i+1)+' · '+(i+1)*2+' km')}
 for(let i=0;i<4;i++){let y=ly[i];add(w,'text',{x:15,y:y+5,fill:color[i],'font-weight':'700','font-size':16},line[i]);add(w,'path',{d:'M42 '+y+' H725',stroke:color[i],'stroke-width':2.5,fill:'none'});for(let x of tx)add(w,'circle',{cx:x,cy:y,r:4.5,fill:color[i]})}
 if(d.state==='FAULT'&&d.tower>=1&&d.tower<=4){let members=line.map((_,i)=>i).filter(i=>d.mask&(1<<i)),x=tx[d.tower-1]+16;if(members.length>=2){add(mark,'path',{d:'M'+x+' '+ly[members[0]]+' V'+ly[members.at(-1)],stroke:'#be362e','stroke-width':5});for(let i of members){add(mark,'path',{d:'M'+(x-16)+' '+ly[i]+' h16',stroke:'#be362e','stroke-width':5});add(mark,'circle',{cx:x-16,cy:ly[i],r:7,fill:'#be362e',stroke:'#fff','stroke-width':1.5})}}}
}
function fmt(v,d=3,unit=''){return typeof v==='number'&&Number.isFinite(v)?v.toFixed(d)+unit:'—'}
function text(id,v){$(id).textContent=v}
function render(d){
 const state=d.state, fault=state==='FAULT', normal=state==='NORMAL';
 const labels={NORMAL:'No short detected',FAULT:'Fault detected',UNKNOWN:'Uncertain fault',VERIFYING:'Verifying',CAL_REQUIRED:'Calibration needed',CALIBRATING:'Calibrating'};
 text('status',labels[state]||state);$('status').className='value '+(normal?'ok':fault?'bad':'warn');
 text('fault',fault?d.fault+' · '+d.category:state==='CALIBRATING'?d.calProgress+'/'+d.calTotal+' scans':state==='VERIFYING'?d.streak+'/'+d.confirmTotal+' stable scans':'Resistive test network');
 text('km',fmt(d.km,0,' km'));text('tower',fault?'Tower T'+d.tower:'—');text('current',fmt(d.sourceMA,3,' mA'));
 text('sense',fmt(d.senseV,3,' V'));text('return',fmt(d.returnMA,3,' mA'));text('estimate',fmt(d.estimatedKM,2,' km'));text('error',fmt(d.errorMV,1,' mV'));text('margin',fmt(d.marginMV,1,' mV'));text('lcd',d.lcd?'Ready':'Unavailable');
 text('msg',d.message);text('scan','Scans: '+d.scan);text('uptime','Uptime: '+d.uptime+' s');text('clients','Clients: '+d.clients);
 $('cal').disabled=state==='CALIBRATING';$('reset').disabled=!d.calibrated||state==='CALIBRATING';
 diagram(d);
 const cards=$('linecards');cards.replaceChildren();line.forEach((name,i)=>{let c=document.createElement('div');c.className='linecard';let dot=document.createElement('span');dot.className='dot';dot.style.background=d.leds[i]?color[i]:'#aab1ae';c.append(dot);let v=document.createElement('div'),b=document.createElement('b'),s=document.createElement('small');b.textContent=name;s.textContent=normal?'No short':fault?(d.mask&(1<<i)?'Fault':'Not implicated'):'Unverified';v.append(b,s);c.append(v);cards.append(c)});
 let body=$('matrix');body.replaceChildren();d.matrix.forEach((row,i)=>{let tr=body.insertRow();tr.insertCell().textContent=line[i];row.forEach((v,j)=>{let td=tr.insertCell();td.textContent=fmt(v);if(d.calibrated&&i!==j&&v-d.baseline[i][j]>=.1)td.className='coupled'})});
 body=$('log');body.replaceChildren();if(!d.history.length){let td=body.insertRow().insertCell();td.colSpan=6;td.textContent='No confirmed faults this session'}else d.history.forEach(e=>{let tr=body.insertRow();[e.seconds,e.fault,'T'+e.tower,e.km,fmt(e.sourceMA),fmt(e.errorMV,1)].forEach(v=>tr.insertCell().textContent=v)});
}
function offline(){connected=false;document.body.classList.add('stale');$('connection').className='connection off';text('connection','Offline / stale');$('cal').disabled=true;$('reset').disabled=true}
async function poll(){let ctrl=new AbortController(),timer=setTimeout(()=>ctrl.abort(),2500);try{let r=await fetch('/api/status',{cache:'no-store',signal:ctrl.signal});if(!r.ok)throw Error();let d=await r.json();render(d);connected=true;document.body.classList.remove('stale');$('connection').className='connection';text('connection','Connected')}catch{offline()}finally{clearTimeout(timer);setTimeout(poll,500)}}
async function command(url,body=''){if(!connected)return;try{let r=await fetch(url,{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body});let j=await r.json();if(!r.ok)throw Error(j.message||'Request rejected');text('msg',j.message||'Rechecking…')}catch(e){alert(e.message)}}
$('cal').onclick=()=>{if(confirm('All fault jumpers must be removed. Start calibration?'))command('/api/calibrate','confirm=1')};$('reset').onclick=()=>command('/api/reset');poll();
</script></body></html>)GRID";
