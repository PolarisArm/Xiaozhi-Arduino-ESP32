#pragma once
// The setup page (plain HTML + a little JavaScript), served by WifiPortal.
// It talks to the device with four requests: GET /scan, POST /save, GET /status (and GET / for itself).
// Network names are put into the page with textContent, never as HTML.
#include <Arduino.h>

inline const char* wifiPortalPage() {
  static const char PAGE[] PROGMEM = R"HTML(<!doctype html><html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1"><title>DeskBot Wi-Fi</title>
<style>
body{font-family:system-ui,sans-serif;margin:0;background:#101418;color:#e8eef2}
main{max-width:420px;margin:0 auto;padding:20px}
h1{font-size:1.3rem}
label{display:block;margin:14px 0 6px}
input,button{width:100%;box-sizing:border-box;padding:12px;font-size:1rem;border-radius:8px;border:1px solid #3a4650;background:#1a2128;color:inherit}
input[type=checkbox]{width:auto;margin-right:8px}
button{background:#2f8f5b;border:0;margin-top:16px;font-weight:600}
button.sec{background:#2a343c;margin-top:8px}
button:disabled{opacity:.5}
#msg{margin-top:16px;min-height:1.4em}
#nets div{padding:10px;border-bottom:1px solid #2a343c;cursor:pointer}
</style></head><body><main>
<h1>DeskBot Wi-Fi setup</h1>
<div id="nets">Scanning...</div>
<button class="sec" id="scan">Scan again</button>
<label for="s">Network name (SSID)</label><input id="s" maxlength="32" autocapitalize="none" autocomplete="off">
<label for="p">Password</label><input id="p" type="password" maxlength="63" autocomplete="off">
<label><input type="checkbox" id="show">Show password</label>
<button id="go">Connect</button><div id="msg"></div>
</main><script>
const $=id=>document.getElementById(id), wait=ms=>new Promise(r=>setTimeout(r,ms));
$('show').onchange=e=>{$('p').type=e.target.checked?'text':'password'};
function show(l){const n=$('nets');n.textContent='';l.forEach(x=>{const d=document.createElement('div');
 d.textContent=x.ssid+(x.open?' (open)':'')+'  '+x.rssi+' dBm';d.onclick=()=>{$('s').value=x.ssid;$('p').focus()};n.appendChild(d)});
 if(!l.length)n.textContent='No networks found.'}
async function scan(){$('nets').textContent='Scanning...';
 for(let i=0;i<10;i++){try{const r=await(await fetch('/scan')).json();if(!r.scanning){show(r.list);return}}catch(e){}await wait(1000)}
 $('nets').textContent='No result, press Scan again.'}
$('scan').onclick=scan;
$('go').onclick=async()=>{const s=$('s').value;if(!s){$('msg').textContent='Enter the network name.';return}
 $('msg').textContent='Connecting...';$('go').disabled=true;
 const r=await fetch('/save',{method:'POST',body:new URLSearchParams({ssid:s,pass:$('p').value})});
 if(!r.ok){$('msg').textContent=await r.text();$('go').disabled=false;return}
 for(let i=0;i<40;i++){await wait(1000);let j;
  try{j=await(await fetch('/status')).json()}catch(e){$('msg').textContent='The setup network closed. Check the DeskBot screen for the result.';return}
  if(j.state=='connected'){$('msg').textContent='Connected to '+j.ssid+'. The setup network closes in a few seconds.';return}
  if(j.state=='failed'){$('msg').textContent=j.msg;$('go').disabled=false;return}}
 $('msg').textContent='Still trying. Check the DeskBot screen.';$('go').disabled=false};
scan();
</script></body></html>)HTML";
  return PAGE;
}
