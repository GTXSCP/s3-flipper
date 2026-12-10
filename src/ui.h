#pragma once
#include <Arduino.h>

// 单页 Web UI，全部内嵌在 flash，无需上传文件系统也能用
const char INDEX_HTML[] PROGMEM = R"RAW(<!DOCTYPE html>
<html lang="zh-CN"><head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,maximum-scale=1,user-scalable=no">
<meta name="theme-color" content="#080c10">
<meta name="apple-mobile-web-app-capable" content="yes">
<title>S3-Flipper</title>
<style>
*{box-sizing:border-box;-webkit-tap-highlight-color:transparent}
html,body{margin:0;padding:0}
body{background:#080c10;color:#d9e4ef;font:14px/1.55 -apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,"PingFang SC","Microsoft YaHei",sans-serif;
padding-bottom:84px}
.hdr{position:sticky;top:0;z-index:20;display:flex;align-items:center;gap:11px;padding:13px 15px 11px;
background:linear-gradient(180deg,#0d151d,#080c10);border-bottom:1px solid #16222d}
.logo{width:36px;height:36px;border-radius:11px;display:flex;align-items:center;justify-content:center;
font-weight:800;font-size:13px;letter-spacing:.5px;color:#04120c;background:linear-gradient(135deg,#35e0a1,#4d9bff)}
.hdr .t{font-size:15px;font-weight:700;letter-spacing:.2px}
.hdr .s{font-size:11px;color:#7d93a6;font-family:ui-monospace,Menlo,Consolas,monospace}
.pill{margin-left:auto;font-size:10px;letter-spacing:.8px;padding:5px 9px;border-radius:20px;
border:1px solid rgba(53,224,161,.35);color:#35e0a1;background:rgba(53,224,161,.08)}
.pill.off{border-color:#3a4a58;color:#7d93a6;background:rgba(125,147,166,.08)}
.tabs{position:fixed;left:0;right:0;bottom:0;z-index:20;display:flex;background:rgba(10,16,22,.94);
border-top:1px solid #16222d;backdrop-filter:blur(12px);padding-bottom:env(safe-area-inset-bottom)}
.tab{flex:1;border:0;background:none;color:#6f8496;font-size:11px;padding:9px 0 11px;display:flex;
flex-direction:column;align-items:center;gap:3px;font-family:inherit;cursor:pointer}
.tab b{font-size:17px;font-weight:400;line-height:1}
.tab.on{color:#35e0a1}
main{padding:14px 14px 8px;max-width:760px;margin:0 auto}
.pane{display:none}
.pane.on{display:block;animation:fade .18s ease}
@keyframes fade{from{opacity:0;transform:translateY(4px)}to{opacity:1;transform:none}}
.card{background:#0f1822;border:1px solid #1a2833;border-radius:16px;padding:14px;margin-bottom:12px}
.card h3{margin:0 0 10px;font-size:13px;font-weight:600;color:#a9bccd;display:flex;align-items:center;gap:7px}
.card h3 i{width:6px;height:6px;border-radius:50%;background:#35e0a1;display:inline-block}
.grid{display:grid;grid-template-columns:repeat(2,1fr);gap:9px}
.kv{background:#0b131a;border:1px solid #16232e;border-radius:11px;padding:10px 11px}
.kv .k{font-size:10px;color:#6f8496;letter-spacing:.4px;text-transform:uppercase}
.kv .v{font-size:16px;font-weight:600;font-family:ui-monospace,Menlo,Consolas,monospace;margin-top:2px}
.kv .v small{font-size:10px;color:#6f8496;font-weight:400}
.row{display:flex;gap:8px;flex-wrap:wrap}
.row>*{flex:1 1 120px}
input,select,textarea{width:100%;background:#0a1218;border:1px solid #1d2c38;color:#dbe6f0;border-radius:10px;
padding:10px 11px;font-size:13px;font-family:inherit;outline:none}
input:focus,textarea:focus,select:focus{border-color:#4d9bff;box-shadow:0 0 0 3px rgba(77,155,255,.14)}
textarea{min-height:74px;resize:vertical;font-family:ui-monospace,Menlo,Consolas,monospace;font-size:12px}
label.lb{display:block;font-size:11px;color:#7d93a6;margin:0 0 5px}
button{font-family:inherit;cursor:pointer;border-radius:11px;border:1px solid #22323f;background:#152130;
color:#cfe0ef;font-size:13px;padding:10px 13px;transition:.12s}
button:active{transform:scale(.985);background:#1b2b3c}
button.pri{background:linear-gradient(135deg,#35e0a1,#24b98a);color:#04120c;border:0;font-weight:700}
button.dg{background:rgba(255,95,109,.12);border-color:rgba(255,95,109,.4);color:#ff8d97}
button.bl{background:rgba(77,155,255,.12);border-color:rgba(77,155,255,.35);color:#8dbdff}
button:disabled{opacity:.4}
.mini{padding:6px 9px;font-size:11px;border-radius:9px}
.tbl{width:100%;border-collapse:collapse}
.tbl td{padding:8px 6px;border-bottom:1px solid #14202a;vertical-align:middle;font-size:12px}
.tbl tr:last-child td{border-bottom:0}
.nm{font-size:13px;color:#e2ecf6;font-weight:500;word-break:break-all}
.m{font-size:10px;color:#6f8496;font-family:ui-monospace,Menlo,Consolas,monospace;margin-top:1px;word-break:break-all}
.r{text-align:right;font-family:ui-monospace,Menlo,Consolas,monospace;color:#9fb4c6;white-space:nowrap;font-size:11px}
.act{text-align:right;white-space:nowrap}
.act button{margin-left:4px}
.empty{color:#5a6f81;font-size:12px;text-align:center;padding:16px 0}
pre{background:#060a0e;border:1px solid #16232e;border-radius:12px;padding:11px;font-size:11px;line-height:1.5;
color:#9fd0b8;max-height:44vh;overflow:auto;font-family:ui-monospace,Menlo,Consolas,monospace;margin:0}
.toast{position:fixed;left:50%;bottom:96px;transform:translate(-50%,14px);background:#132030;color:#e4eefa;
border:1px solid #24384a;padding:9px 16px;border-radius:12px;font-size:12px;opacity:0;pointer-events:none;
transition:.2s;z-index:50;max-width:80vw;text-align:center}
.toast.on{opacity:1;transform:translate(-50%,0)}
.badge{display:inline-block;font-size:9px;padding:2px 6px;border-radius:6px;background:rgba(77,155,255,.16);
color:#8dbdff;font-family:ui-monospace,monospace;margin-left:4px}
.badge.g{background:rgba(53,224,161,.14);color:#59e3b0}
.badge.r{background:rgba(255,95,109,.15);color:#ff8d97}
.hint{font-size:11px;color:#63788a;line-height:1.5;margin:8px 0 0}
.hr{height:1px;background:#14202a;margin:12px 0}
</style></head>
<body>

<div class="hdr">
  <div class="logo">S3</div>
  <div>
    <div class="t">S3-Flipper</div>
    <div class="s" id="hsub">192.168.4.1</div>
  </div>
  <div class="pill off" id="pill">LINK</div>
</div>

<nav class="tabs">
  <button class="tab on" data-t="home">概览</button>
  <button class="tab" data-t="wifi">Wi-Fi</button>
  <button class="tab" data-t="ble">蓝牙</button>
  <button class="tab" data-t="portal">门户</button>
  <button class="tab" data-t="tools">外设</button>
  <button class="tab" data-t="term">终端</button>
</nav>

<main>
  <!-- ================= 概览 ================= -->
  <section id="home" class="pane on">
    <div class="grid">
      <div class="kv"><div class="k">运行时间</div><div class="v" id="k_up">--</div></div>
      <div class="kv"><div class="k">空闲内存</div><div class="v" id="k_heap">--<small> KB</small></div></div>
      <div class="kv"><div class="k">连接设备</div><div class="v" id="k_cli">--</div></div>
      <div class="kv"><div class="k">热点</div><div class="v" id="k_ap" style="font-size:12px">--</div></div>
    </div>

    <div class="card">
      <h3><i></i>当前状态</h3>
      <div id="statelist" class="hint">—</div>
    </div>

    <div class="card">
      <h3><i></i>快速动作</h3>
      <div class="row">
        <button class="pri" onclick="q('/api/scan/start');toast('开始扫描 Wi-Fi')">扫描 Wi-Fi</button>
        <button class="bl" onclick="q('/api/ble/scan/start?sec=12');toast('扫描 BLE 12s')">扫描 BLE</button>
      </div>
      <div class="row" style="margin-top:8px">
        <button class="dg" onclick="q('/api/deauth/stop');q('/api/beacon/stop');q('/api/ble/spam/stop');q('/api/ble/scan/stop');q('/api/sniff/stop');toast('已全部停止')">全部停止</button>
        <button onclick="if(confirm('重启开发板?'))q('/api/reboot')">重启</button>
      </div>
      <p class="hint">ESP32-S3 只有一个 2.4G 射频，Wi-Fi 与 BLE 共用；攻击任务占用信道时手机页面会短暂卡顿，属正常现象。</p>
    </div>
  </section>

  <!-- ================= Wi-Fi ================= -->
  <section id="wifi" class="pane">
    <div class="card">
      <h3><i></i>周边热点 <span class="badge" id="scanst">空闲</span></h3>
      <button class="pri" style="width:100%" onclick="q('/api/scan/start')">扫描网络</button>
      <table class="tbl"><tbody id="aprows"><tr><td class="empty">还没有扫描结果</td></tr></tbody></table>
      <p class="hint">点 Deauth 会对该 AP 发解除认证帧；点 抓包 会锁定该 AP 的信道记录 EAPOL 握手到 pcap。</p>
    </div>

    <div class="card">
      <h3><i></i>Deauth 解除认证</h3>
      <div class="grid">
        <div><label class="lb">目标 BSSID</label><input id="d_bssid" placeholder="aa:bb:cc:dd:ee:ff"></div>
        <div><label class="lb">信道</label><input id="d_ch" type="number" value="1" min="1" max="14"></div>
        <div><label class="lb">目标客户端(可选)</label><input id="d_mac" placeholder="留空=广播"></div>
        <div><label class="lb">帧数(0=无限)</label><input id="d_cnt" type="number" value="0"></div>
      </div>
      <div class="row" style="margin-top:10px">
        <button class="dg" onclick="startDeauth()">开始</button>
        <button onclick="q('/api/deauth/stop');toast('已停止')">停止</button>
      </div>
      <p class="hint" id="d_stat">已发送 0 帧</p>
    </div>

    <div class="card">
      <h3><i></i>Beacon 洪水</h3>
      <label class="lb">SSID 列表（每行一个）</label>
      <textarea id="b_ssids">Free_WiFi
Starbucks
CMCC-Free
Airport_WiFi
FreeWiFi_5G
Guest_Network</textarea>
      <div class="row" style="margin-top:9px">
        <div><label class="lb">间隔 ms</label><input id="b_delay" type="number" value="5" min="1" max="500"></div>
      </div>
      <div class="row" style="margin-top:9px">
        <button class="pri" onclick="startBeacon()">开始广播</button>
        <button onclick="q('/api/beacon/stop');toast('已停止')">停止</button>
      </div>
      <p class="hint" id="b_stat">已发送 0 个 Beacon</p>
    </div>

    <div class="card">
      <h3><i></i>EAPOL / 握手抓包</h3>
      <div class="row">
        <div><label class="lb">信道</label><input id="s_ch" type="number" value="1" min="1" max="14"></div>
      </div>
      <div class="row" style="margin-top:9px">
        <button class="pri" onclick="q('/api/sniff/start?ch='+val('s_ch')).then(r=>toast(r.ok?'抓包开始':'启动失败'))">开始抓包</button>
        <button onclick="q('/api/sniff/stop');toast('抓包已停止')">停止</button>
      </div>
      <p class="hint" id="s_stat">0 包 / EAPOL 0</p>
      <div class="hr"></div>
      <label class="lb">文件</label>
      <div id="fslist" class="hint">—</div>
    </div>
  </section>

  <!-- ================= BLE ================= -->
  <section id="ble" class="pane">
    <div class="card">
      <h3><i></i>BLE 扫描 <span class="badge" id="blest">空闲</span></h3>
      <div class="row">
        <button class="pri" onclick="q('/api/ble/scan/start?sec=15');toast('扫描 15 秒')">扫描 15s</button>
        <button onclick="q('/api/ble/scan/start?sec=0');toast('持续扫描')">持续</button>
        <button onclick="q('/api/ble/scan/stop');toast('已停止')">停止</button>
      </div>
      <table class="tbl"><tbody id="blerows"><tr><td class="empty">还没有设备</td></tr></tbody></table>
      <p class="hint">标记 <span class="badge r">tracker</span> 的是 Apple Find My 网络设备（AirTag 一类）。
      点 <b>学</b> 会把该设备的原始广播存成模板并立刻连发——型号 ID 对不上时用这个最稳。</p>
    </div>

    <div class="card">
      <h3><i></i>广播洪水</h3>
      <div class="row" style="margin-top:9px">
        <button class="dg" onclick="spamGo('apple-conn')">⚡ 耳机(可连接)</button>
        <button class="dg" onclick="spamGo('apple')">🎧 耳机(纯广播)</button>
      </div>
      <div class="row" style="margin-top:8px">
        <button class="dg" onclick="spamGo('apple-action')">📺 电视/动作</button>
        <button onclick="q('/api/ble/spam/stop');toast('已停止')">停止</button>
      </div>
      <p class="hint" id="sp_stat">已发送 0 包</p>
      <div class="hr"></div>
      <div class="row">
        <div><label class="lb">类型</label>
          <select id="sp_set">
            <option value="apple-conn">耳机 · 可连接（弹"连接请求"）</option>
            <option value="apple">耳机 · 纯广播</option>
            <option value="apple-action">电视 / 动作弹窗</option>
            <option value="apple-all">耳机 + AirTag</option>
            <option value="windows">Windows Swift Pair</option>
            <option value="google">Google Fast Pair</option>
            <option value="samsung">Samsung Buds/Watch</option>
            <option value="xiaomi">小米 MiBeacon（米家可发现，MIUI 不弹）</option>
          </select></div>
      </div>
      <div class="row" style="margin-top:9px">
        <div><label class="lb">广播窗口 ms</label><input id="sp_adv" type="number" value="80" min="20" max="400"></div>
        <div><label class="lb">空档 ms</label><input id="sp_gap" type="number" value="20" min="3" max="500"></div>
      </div>
      <div class="row" style="margin-top:9px">
        <button class="dg" onclick="spamGo(val('sp_set'))">开始</button>
        <button onclick="q('/api/ble/spam/stop');toast('已停止')">停止</button>
      </div>
      <p class="hint">「可连接」用的是 ADV_IND，手机会当成真设备弹配对/连接框；「纯广播」是 NONCONN_IND。
      哪个能弹就用哪个，两个都试一下最直观。</p>
    </div>

    <div class="card">
      <h3><i></i>自定义广播</h3>
      <label class="lb">设备名称</label>
      <input id="adv_name" value="AirPods Pro" maxlength="26">
      <div class="row" style="margin-top:9px">
        <button class="bl" onclick="q('/api/ble/adv/start?name='+encodeURIComponent(val('adv_name')));toast('开始广播')">广播</button>
        <button onclick="q('/api/ble/adv/stop');toast('已停止')">停止</button>
      </div>
    </div>
  </section>

  <!-- ================= 门户 ================= -->
  <section id="portal" class="pane">
    <div class="card">
      <h3><i></i>钓鱼门户 / Evil Twin</h3>
      <label class="lb">热点名称（改成目标 Wi-Fi 名即为仿冒）</label>
      <input id="p_ssid" value="Free_WiFi">
      <div class="row" style="margin-top:9px">
        <button class="pri" onclick="startPortal()">开启门户</button>
        <button onclick="q('/api/portal/stop');toast('门户已关闭')">关闭</button>
      </div>
      <p class="hint">开启后热点会改名（开放网络，无密码），手机需要重新连上新热点再回到 http://192.168.4.1；其它设备连上来一律被跳到认证页，提交内容记录在下方。</p>
    </div>

    <div class="card">
      <h3><i></i>捕获记录 <span class="badge" id="p_cnt">0</span></h3>
      <table class="tbl"><tbody id="prows"><tr><td class="empty">暂无</td></tr></tbody></table>
      <div class="row" style="margin-top:9px">
        <button onclick="window.location='/api/fs/get?f=/creds.txt'">下载 creds.txt</button>
        <button class="dg" onclick="if(confirm('清空记录?'))q('/api/portal/creds/clear').then(()=>refreshCreds())">清空</button>
      </div>
    </div>
  </section>

  <!-- ================= 外设 ================= -->
  <section id="tools" class="pane">
    <div class="card">
      <h3><i></i>BadUSB 键盘注入</h3>
      <label class="lb">脚本（一行一条：STRING / DELAY ms / ENTER / GUI r / CTRL c）</label>
      <textarea id="bs_body" style="min-height:120px">DELAY 900
GUI r
DELAY 700
STRING notepad
ENTER
DELAY 900
STRING hello from S3-Flipper
ENTER</textarea>
      <div class="row" style="margin-top:9px">
        <div><label class="lb">保存为</label><input id="bs_name" value="demo.duck"></div>
      </div>
      <div class="row" style="margin-top:9px">
        <button class="bl" onclick="bsSave()">保存脚本</button>
        <button class="dg" onclick="q('/api/badusb/run?name='+encodeURIComponent(val('bs_name'))).then(r=>toast(r.ok?'注入中…':'失败'))">运行</button>
        <button onclick="q('/api/badusb/stop');toast('已停止')">停止</button>
      </div>
      <p class="hint" id="bs_list">—</p>
      <p class="hint">要用板子的<b>原生 USB 口</b>（不是 CH343 那个串口口）；运行瞬间板子会被识别成键盘。</p>
    </div>

    <div class="card">
      <h3><i></i>红外发射（38kHz NEC）</h3>
      <div id="ir_btns" style="display:flex;flex-wrap:wrap;gap:8px;margin-bottom:6px"></div>
      <div class="row" style="margin-top:9px">
        <div><label class="lb">地址 addr (hex)</label><input id="ir_addr" value="0x07"></div>
        <div><label class="lb">命令 cmd (hex)</label><input id="ir_cmd" value="0x02"></div>
      </div>
      <div class="row" style="margin-top:9px">
        <button class="dg" onclick="irSend()">发送自定义 NEC</button>
      </div>
      <p class="hint">接线：GPIO4 → 100Ω → 红外 LED 正极，负极 → GND。预设码是示例值，不通就去查你设备的 NEC 码再填上面两格。</p>
    </div>
  </section>

  <!-- ================= 终端 ================= -->
  <section id="term" class="pane">
    <div class="card">
      <h3><i></i>日志</h3>
      <pre id="logbox">—</pre>
    </div>
    <div class="card">
      <h3><i></i>文件系统</h3>
      <pre id="fsbox">—</pre>
      <div class="row" style="margin-top:9px">
        <button onclick="loadFs()">刷新</button>
        <button class="dg" onclick="if(confirm('删除所有抓包文件?'))q('/api/fs/clean');loadFs()">清空抓包</button>
      </div>
    </div>
  </section>
</main>

<div class="toast" id="toast"></div>

<script>
var $=function(s){return document.querySelector(s)};
function val(id){return $('#'+id).value}
function esc(s){return String(s).replace(/[&<>"']/g,function(c){return {'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]})}
var tt=null;
function toast(m){var e=$('#toast');e.textContent=m;e.classList.add('on');clearTimeout(tt);tt=setTimeout(function(){e.classList.remove('on')},1600)}
async function q(p){try{var r=await fetch(p,{cache:'no-store'});var j=await r.json();return j}catch(e){return {ok:false}}}
async function qq(p){var j=await q(p);toast(j.ok?'已执行':'失败');return j}

document.querySelectorAll('.tab').forEach(function(b){b.onclick=function(){
  document.querySelectorAll('.tab').forEach(function(x){x.classList.remove('on')});
  document.querySelectorAll('.pane').forEach(function(x){x.classList.remove('on')});
  b.classList.add('on');$('#'+b.dataset.t).classList.add('on');
}});

/* ---------- 事件委托 ---------- */
document.addEventListener('click',function(e){
  var b=e.target.closest('button');if(!b)return;
  if(b.dataset.bssid){    $('#d_bssid').value=b.dataset.bssid;$('#d_ch').value=b.dataset.ch;
    startDeauth();return;
  }
  if(b.dataset.sniff){
    $('#s_ch').value=b.dataset.sniff;
    q('/api/sniff/start?ch='+b.dataset.sniff).then(function(r){toast(r.ok?'抓包 ch'+b.dataset.sniff:'启动失败')});
    return;
  }
  if(b.dataset.learn!==undefined){
    q('/api/ble/spam/learn?i='+b.dataset.learn+'&delay=25').then(function(r){
      toast(r.ok?'已开始学包连发':'没有广播数据/正忙');
    });
    return;
  }
  if(b.dataset.ir!==undefined){
    q('/api/ir/preset?n='+b.dataset.ir).then(function(r){toast(r.ok?'红外已发送':'发送失败')});
    return;
  }
});

function startDeauth(){
  var b=$('#d_bssid').value.trim();
  if(!/^([0-9a-fA-F]{2}:){5}[0-9a-fA-F]{2}$/.test(b)){toast('BSSID 格式不对');return}
  q('/api/deauth?bssid='+b+'&ch='+val('d_ch')+'&target='+encodeURIComponent(val('d_mac'))+
    '&count='+val('d_cnt')+'&delay=20').then(function(r){toast(r.ok?'Deauth 进行中':'启动失败')});
}
function startBeacon(){
  var ss=$('#b_ssids').value.split('\n').map(function(s){return s.trim()}).filter(Boolean).join('|');
  if(!ss){toast('先填 SSID');return}
  q('/api/beacon?ssids='+encodeURIComponent(ss)+'&delay='+val('b_delay')).then(function(r){toast(r.ok?'Beacon 洪水已开始':'启动失败')});
}
function spamGo(set){
  var a=val('sp_adv'), g=val('sp_gap');
  q('/api/ble/spam/start?set='+encodeURIComponent(set)+'&adv='+a+'&gap='+g).then(function(r){
    toast(r.ok?('已开始: '+set):'启动失败');
  });
}
function startPortal(){
  q('/api/portal/start?ssid='+encodeURIComponent(val('p_ssid'))).then(function(r){
    toast(r.ok?'门户已开启':'启动失败');setTimeout(refreshCreds,800);
  });
}

/* ---------- 渲染 ---------- */
function sig(r){return r>=-55?'强':r>=-70?'中':'弱'}
function renderAps(j){
  var st=$('#scanst');
  if(j.state===1){st.textContent='扫描中';return}
  st.textContent=j.state===2?(j.aps.length+' 个'):j.state===3?'失败':'空闲';
  if(!j.aps||!j.aps.length){$('#aprows').innerHTML='<tr><td class="empty">没有结果</td></tr>';return}
  $('#aprows').innerHTML=j.aps.map(function(a){
    return '<tr><td><div class="nm">'+esc(a.ssid)+'</div><div class="m">'+a.bssid+' · ch'+a.ch+
      (a.enc?'':' · <span style="color:#59e3b0">开放</span>')+'</div></td>'+
      '<td class="r">'+a.rssi+'dBm<div class="m">'+sig(a.rssi)+'</div></td>'+
      '<td class="act"><button class="mini dg" data-bssid="'+a.bssid+'" data-ch="'+a.ch+'">Deauth</button>'+
      '<button class="mini" data-sniff="'+a.ch+'">抓包</button></td></tr>';
  }).join('');
}
function renderBle(j){
  $('#blest').textContent=j.scan?'扫描中':(j.dev.length+' 台');
  if(!j.dev.length){$('#blerows').innerHTML='<tr><td class="empty">没有设备</td></tr>';return}
  $('#blerows').innerHTML=j.dev.map(function(d,i){
    return '<tr><td><div class="nm">'+(d.name?esc(d.name):'<span style="color:#5a6f81">未命名</span>')+
      (d.t?'<span class="badge r">tracker</span>':'')+'</div><div class="m">'+d.mac+'</div></td>'+
      '<td class="r">'+d.rssi+'dBm<div class="m">x'+d.seen+'</div></td>'+
      '<td class="act"><button class="mini bl" data-learn="'+i+'">学</button></td></tr>';
  }).join('');
}
async function refreshCreds(){
  var j=await q('/api/portal/creds');
  if(!j.list)return;
  $('#p_cnt').textContent=j.list.length;
  if(!j.list.length){$('#prows').innerHTML='<tr><td class="empty">暂无</td></tr>';return}
  $('#prows').innerHTML=j.list.map(function(c){
    return '<tr><td><div class="nm" style="font-size:12px">'+esc(c.d)+'</div><div class="m">'+c.ip+' · '+c.t+'</div></td></tr>';
  }).join('');
}
async function loadFs(){
  var j=await q('/api/fs/list');
  if(!j.files)return;
  var t=j.files.map(function(f){return f.n+'  '+(f.sz/1024).toFixed(1)+' KB'}).join('\n');
  $('#fsbox').textContent=t||'空';
  var c=j.files.filter(function(f){return /\.pcap$/.test(f.n)});
  $('#fslist').innerHTML=c.length?c.map(function(f){
    return '<a style="color:#8dbdff" href="/api/fs/get?f=/'+f.n+'">'+f.n+'</a> '+(f.sz/1024).toFixed(0)+'KB'}).join('<br>'):'暂无抓包文件';
}

/* ---------- 外设 ---------- */
async function loadIr(){
  var j=await q('/api/ir/presets');
  if(!j.list)return;
  var box=$('#ir_btns');
  if(!box)return;
  box.innerHTML=j.list.map(function(n,i){
    return '<button class="mini bl" data-ir="'+i+'">'+esc(n)+'</button>';
  }).join('');
}
function irSend(){
  var a=val('ir_addr'), c=val('ir_cmd');
  q('/api/ir/nec?addr='+encodeURIComponent(a)+'&cmd='+encodeURIComponent(c)+'&rep=2').then(function(){toast('已发送')});
}
function bsSave(){
  var p=new URLSearchParams(); p.append('name',val('bs_name')); p.append('body',$('#bs_body').value);
  fetch('/api/badusb/save',{method:'POST',body:p}).then(function(r){return r.json()}).then(function(j){
    toast(j.ok?'已保存':'保存失败'); loadBs();
  });
}
async function loadBs(){
  var j=await q('/api/badusb/list');
  if(!j.files)return;
  var box=$('#bs_list'); if(!box)return;
  box.textContent = j.files.length ? ('已存脚本: '+j.files.map(function(f){return f.n}).join(' · ')) : '还没有脚本，先在上面保存一个';
}

/* ---------- 主循环 ---------- */
async function refresh(){
  var s=await q('/api/status');
  if(!s.fw){$('#pill').classList.add('off');$('#pill').textContent='OFF';return}
  $('#pill').classList.remove('off');$('#pill').textContent='ONLINE';
  $('#hsub').textContent=s.ip;
  $('#k_up').textContent=(s.up/60|0)+'m '+(s.up%60)+'s';
  $('#k_heap').innerHTML=(s.heap/1024).toFixed(0)+'<small> KB</small>';
  $('#k_cli').textContent=s.cli;
  $('#k_ap').textContent=s.ap;

  var arr=[];
  arr.push(s.portal?'<span style="color:#59e3b0">● 门户运行中</span>':'○ 门户关闭');
  arr.push(s.deauth.run?'<span style="color:#ff8d97">● Deauth '+s.deauth.sent+' 帧</span>':'○ Deauth 停止');
  arr.push(s.beacon.run?'<span style="color:#ff8d97">● Beacon '+s.beacon.sent+'</span>':'○ Beacon 停止');
  arr.push(s.sniff.run?'<span style="color:#8dbdff">● 抓包 ch'+s.sniff.ch+' '+s.sniff.pkt+'包 / EAPOL '+s.sniff.eapol+'</span>':'○ 抓包停止');
  arr.push(s.ble.spam?'<span style="color:#ff8d97">● BLE 广播 '+s.ble.sent+' 包 · '+s.ble.rate+'/s</span>':'○ BLE 广播停止');
  arr.push(s.ble.scan?'<span style="color:#8dbdff">● BLE 扫描中</span>':'○ BLE 空闲');
  $('#statelist').innerHTML=arr.join('<br>');
  $('#d_stat').textContent='已发送 '+s.deauth.sent+' 帧';
  $('#b_stat').textContent='已发送 '+s.beacon.sent+' 个 Beacon';
  $('#s_stat').textContent=s.sniff.pkt+' 包 / EAPOL '+s.sniff.eapol;
  $('#sp_stat').textContent='已发送 '+s.ble.sent+' 包 · '+s.ble.rate+' 包/秒';

  var sr=await q('/api/scan/result'); if(sr.aps) renderAps(sr);
  var bl=await q('/api/ble/list');  if(bl.dev) renderBle(bl);

  var lg=await q('/api/log');
  var box=$('#logbox');
  if(lg.log!==undefined){box.textContent=lg.log||'—';box.scrollTop=box.scrollHeight}
}
refresh();refreshCreds();loadFs();loadIr();loadBs();
setInterval(refresh,1500);
setInterval(refreshCreds,4000);
</script>
</body></html>)RAW";
