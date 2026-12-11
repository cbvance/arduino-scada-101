// page.h - the operator screen that p094-web-password serves, as one
// string. HTML, a little CSS, and a script, with nothing fetched from
// anywhere else, so it works on a network with no way out.
// The browser asks for /api/v1/tags once a second and writes the
// answers into the table. If the answers stop, the browser says so
// itself: nobody else can.
const char PAGE[] = R"HTML(<!doctype html>
<html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Pecan Flat</title>
<style>
body{font:17px sans-serif;background:#c8c8c8;color:#222;margin:0}
h1{font-size:18px;margin:0;padding:8px 12px;background:#777;color:#fff}
#old{display:none;background:#000;color:#fff;padding:8px 12px;font-weight:bold}
.old #old{display:block}
table{border-collapse:collapse;margin:12px}
td{padding:5px 12px;border-bottom:1px solid #999}
.v{text-align:right;font-weight:bold;min-width:5em}
input{width:5em;font-size:16px}
p{margin:6px 12px}
</style></head><body>
<h1>Pecan Flat Lift Station</h1>
<div id="old">NO DATA. Last answer from GW-1: <span id="age">never</span>.</div>
<table id="tb"></table>
<p>Station time: <span id="t">-</span></p>
<p>Last write: <span id="w">-</span></p>
<p id="msg"></p>
<script>
var L={LT_100:['Wet well level','ft',2],FT_100:['Flow','gpm',1],
P101_State:['Pump P-101','',0],P102_State:['Pump P-102','',0],
XA_100:['Station alarm','',0],FQ_100_Total:['Flow total','gal',0],
SP_LeadStart:['Lead start level','ft',2],SP_LagStart:['Lag start level','ft',2],
SP_Stop:['Stop level','ft',2],Output:['VFD-101 output','Hz',1],
Fault:['VFD-101 fault code','',0]};
var PS=['stopped','starting','running','stopping','FAULT'];
var last=0,data=null,built=0,busy=0;
function $(i){return document.getElementById(i)}
function build(){var h='';data.tags.forEach(function(g){var l=L[g.name];if(!l)return;
h+='<tr><td>'+l[0]+'<td class=v id=v_'+g.name+'><td>'+l[1]+'<td>'+(g.writable?
'<input id=i_'+g.name+' inputmode=decimal> <button onclick="put(\''+g.name+'\')">Set</button>':'')});
$('tb').innerHTML=h;built=1}
function text(g){var v=g.value,l=L[g.name];
if(/_State$/.test(g.name))return PS[v]||v;
if(g.name=='XA_100')return v?'ALARM':'normal';
return typeof v=='number'?v.toFixed(l[2]):v}
function show(){var old=Date.now()-last>5000;
document.body.className=old?'old':'';
$('age').textContent=last?Math.round((Date.now()-last)/1000)+' s ago':'never';
if(!data)return;if(!built)build();
data.tags.forEach(function(g){var e=$('v_'+g.name);if(e)e.textContent=old||g.stale?'-----':text(g)});
$('t').textContent=old?'-----':data.time;$('w').textContent=data.last_write}
function poll(){if(busy&&Date.now()-busy<4000)return;busy=Date.now();
fetch('/api/v1/tags').then(function(r){return r.json()})
.then(function(d){data=d;last=Date.now();busy=0;show()})
.catch(function(){busy=0})}
function put(n){var x=$('i_'+n).value,l=L[n];
if(x===''||isNaN(x)){$('msg').textContent='Not a number.';return}
if(!confirm('Set '+l[0]+' to '+x+' '+l[1]+'?'))return;
fetch('/api/v1/tags/'+n,{method:'PUT',body:JSON.stringify({value:Number(x)})})
.then(function(r){return r.json().then(function(j){
$('msg').textContent=r.status+': '+(j.status||j.error)})})
.catch(function(){$('msg').textContent='No answer from GW-1.'})}
setInterval(poll,1000);setInterval(show,1000);poll();
</script></body></html>
)HTML";
