#pragma once

static const char STUDIO_HTML[] PROGMEM = R"HTML(
<!doctype html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<title>ESP32-S3 媒体工作室</title>
<style>

:root{color-scheme:dark;--bg:#081018;--card:#111e2b;--card2:#0b1722;--line:#2a465a;--text:#eef6ff;--muted:#95aabc;--accent:#10a7a0;--accent2:#176f99;--danger:#9c3f43;--warn:#ffd166;--ok:#73e2a7}
*{box-sizing:border-box}html{scroll-behavior:smooth}body{font-family:Arial,"Microsoft YaHei","PingFang SC",sans-serif;background:var(--bg);color:var(--text);margin:0;padding:0 0 env(safe-area-inset-bottom);font-size:14px}button,input,select,textarea{font:inherit;color:inherit;border:1px solid #3e6178;border-radius:7px;background:#09151f;padding:7px 9px;min-height:35px}button{background:var(--accent2);font-weight:700;cursor:pointer;touch-action:manipulation}button.alt{background:#394f61}button.danger{background:var(--danger)}button.good{background:#087963}button.active{outline:2px solid var(--warn);outline-offset:1px}button:disabled{opacity:.45;cursor:not-allowed}input[type=color]{padding:2px;width:40px;height:35px;min-height:35px}input[type=checkbox]{min-height:auto;transform:scale(1.05)}input[type=number]{width:78px}input[type=file]{max-width:100%}textarea{width:100%;min-height:62px;resize:vertical}.shell{max-width:1160px;margin:auto;padding:7px}.top{position:sticky;top:0;z-index:30;background:#081018f2;backdrop-filter:blur(8px);border-bottom:1px solid #20394b;padding:7px max(8px,env(safe-area-inset-left))}.topin{max-width:1160px;margin:auto}.titleline{display:flex;align-items:center;justify-content:space-between;gap:8px}.titleline h1{font-size:19px;margin:0}.subtitle{font-size:12px;color:var(--muted);margin-top:2px}.muted{color:var(--muted)}.warn{color:var(--warn)}.status{color:var(--ok);min-height:18px;margin-top:3px;font-size:12px}.tabs{display:grid;grid-template-columns:repeat(4,minmax(0,1fr));gap:5px;padding:6px 0 0}.tabs button{min-width:0;padding:6px 5px;white-space:nowrap}.tabShort{display:none}.panel{display:none}.panel.active{display:block}.card{background:var(--card);border:1px solid var(--line);border-radius:11px;padding:10px;margin:7px 0;box-shadow:0 5px 16px #0003}.compactCard{padding:7px}.card h2,.card h3{margin:0 0 7px}.card h2{font-size:18px}.card h3{font-size:15px}.row{display:flex;gap:6px;align-items:center;flex-wrap:wrap;margin:6px 0}.row label{display:flex;gap:5px;align-items:center}.grid2{display:grid;grid-template-columns:minmax(0,1.25fr) minmax(280px,.75fr);gap:9px}.controls{min-width:0}.canvasbox{min-width:0;display:flex;justify-content:center;align-items:flex-start;overflow:hidden;border-radius:9px;background:#050d13;padding:5px}.pixelcanvas{width:min(640px,100%);height:auto;aspect-ratio:2;image-rendering:pixelated;touch-action:none;background:#000;border:1px solid #67859b;border-radius:4px;display:block}.smallcanvas{width:min(512px,100%);height:auto;aspect-ratio:2;image-rendering:pixelated;background:#000;border:1px solid #67859b;border-radius:4px;display:block}.slots{display:grid;grid-template-columns:repeat(auto-fill,minmax(125px,1fr));gap:7px}.slot{background:var(--card2);border:1px solid #304d61;border-radius:8px;padding:6px;text-align:center}.preview{width:88px;height:44px;image-rendering:pixelated;background:#000;border:1px solid #567;display:block;margin:4px auto}.formgrid{display:grid;grid-template-columns:repeat(2,minmax(0,1fr));gap:6px 8px}.formgrid label{display:flex;align-items:center;justify-content:space-between;gap:6px;background:#0a1721;border:1px solid #274459;border-radius:7px;padding:5px 7px}.formgrid input,.formgrid select{max-width:135px;min-width:0}.full{grid-column:1/-1}.pill{display:inline-block;padding:4px 7px;background:#09151f;border-radius:999px;color:#9fd;font-size:12px}.help{font-size:12px;line-height:1.4;color:var(--muted);margin:6px 0}details{border:1px solid #29485d;border-radius:8px;padding:6px;margin:6px 0;background:#091620}summary{font-weight:700;cursor:pointer;min-height:27px;line-height:27px}.slotTabs{display:grid;grid-template-columns:repeat(4,1fr);gap:5px}.slotTabs button{padding:6px 4px}.kbd{font-family:monospace;background:#061019;padding:2px 5px;border-radius:4px}.hide{display:none!important}
/* 紧凑画板 */
.paintIntro{display:flex;align-items:center;justify-content:space-between;gap:8px}.paintIntro h2{margin:0}.paintWorkspace{display:grid;grid-template-columns:minmax(0,1.28fr) minmax(280px,.72fr);grid-template-areas:"toolbar toolbar" "canvas side";gap:7px}.paintToolbar{grid-area:toolbar;margin:0}.paintCanvasCard{grid-area:canvas;margin:0;padding:5px}.paintSide{grid-area:side;margin:0;min-width:0}.toolstrip{display:grid;grid-template-columns:repeat(9,38px);gap:5px;align-items:center}.iconbtn{width:38px;height:38px;min-height:38px;padding:6px;display:inline-flex;align-items:center;justify-content:center}.iconbtn svg{width:22px;height:22px;display:block;fill:none;stroke:currentColor;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round}.iconbtn .fillShape{fill:currentColor;stroke:none}.paintQuick{display:flex;align-items:center;justify-content:space-between;gap:6px;flex-wrap:wrap;margin-top:6px}.quickGroup{display:flex;align-items:center;gap:5px;flex-wrap:wrap}.miniLabel{display:inline-flex;align-items:center;gap:4px;background:#0a1721;border:1px solid #29485d;border-radius:7px;padding:2px 5px;min-height:35px}.miniLabel select{border:0;min-height:29px;padding:3px 4px;background:transparent;width:44px}.miniLabel input[type=color]{border:0}.quickToggle{display:inline-flex;align-items:center;gap:4px;min-height:35px;padding:4px 6px;border:1px solid #29485d;border-radius:7px;background:#0a1721;white-space:nowrap}.editBtns{display:flex;gap:5px}.paintPalette{display:flex;align-items:center;gap:4px;overflow-x:auto;overscroll-behavior-x:contain;margin-top:5px;padding:2px 1px 3px;scrollbar-width:thin}.colorSwatch{flex:0 0 28px;width:28px;height:28px;min-height:28px;padding:0;border:2px solid #6f8798;border-radius:6px;background:var(--swatch);box-shadow:inset 0 0 0 1px #0007;touch-action:manipulation}.colorSwatch.active{outline:2px solid #fff;outline-offset:1px;border-color:#111}.colorHex{flex:0 0 76px;width:76px;height:28px;min-height:28px;padding:3px 5px;font:12px monospace;text-transform:lowercase}.colorApply{flex:0 0 auto;height:28px;min-height:28px;padding:3px 7px;font-size:11px}.paintActions{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:5px;margin-top:6px}.paintActions button{padding:6px 4px;white-space:nowrap}.btnIcon{font-size:16px;line-height:1;margin-right:3px}.mobileOnly{display:none}.desktopOnly{display:inline}.toolHint{font-size:11px;color:var(--muted);margin-left:auto}.paintSide .help{margin-bottom:0}.projectCredit{text-align:center;color:var(--muted);font-size:12px;padding:10px 6px 16px}
@media(max-width:860px){body{font-size:13px}.top{padding:5px 6px}.titleline h1{font-size:16px}.subtitle{display:none}.pill{font-size:10px;padding:3px 5px;max-width:50vw;overflow:hidden;text-overflow:ellipsis;white-space:nowrap}.tabs{gap:3px;padding-top:4px}.tabs button{min-height:32px;padding:4px 2px;font-size:12px}.tabFull{display:none}.tabShort{display:inline}.status{font-size:10px;min-height:13px;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}.shell{padding:4px 5px}.card{padding:7px;margin:5px 0;border-radius:9px}.card h2{font-size:15px}.card h3{font-size:14px}.grid2{grid-template-columns:1fr}.controls{order:0}.formgrid{grid-template-columns:1fr}.full{grid-column:auto}.row{gap:5px;margin:5px 0}.row button{min-height:34px}.help{font-size:11px}.paintIntro{display:none}.paintWorkspace{display:flex;flex-direction:column;gap:4px}.paintToolbar{order:0;position:relative;padding:5px}.paintCanvasCard{order:1;padding:2px}.paintSide{order:2;padding:5px}.toolstrip{grid-template-columns:repeat(9,minmax(0,1fr));gap:3px}.iconbtn{width:100%;height:34px;min-height:34px;padding:5px;border-radius:6px}.iconbtn svg{width:20px;height:20px}.paintQuick{margin-top:4px;gap:3px;flex-wrap:nowrap}.quickGroup{gap:3px;flex-wrap:nowrap}.paintPalette{margin-top:3px;padding-bottom:2px}.colorSwatch{flex-basis:27px;width:27px;height:27px;min-height:27px}.colorHex,.colorApply{height:27px;min-height:27px}.miniLabel,.quickToggle{min-height:32px;height:32px;padding:2px 3px;font-size:11px}.miniLabel>span{display:none}.miniLabel select{min-height:26px;width:34px;padding:2px}.miniLabel input[type=color]{height:28px;min-height:28px;width:32px}.quickToggle{width:34px;justify-content:center}.quickToggle input{width:12px;margin:0}.quickToggle span{font-size:12px}.editBtns{gap:3px;flex-wrap:nowrap}.editBtns .iconbtn{width:32px}.pixelcanvas{width:min(calc(100vw - 16px),640px);max-height:calc(100svh - 218px);object-fit:contain}.paintActions{margin-top:4px;gap:3px}.paintActions button{min-height:34px;font-size:11px;padding:4px 2px}.paintSide details{padding:4px;margin:4px 0}.paintSide summary{min-height:25px;line-height:25px;font-size:12px}.paintSide .help{display:none}.desktopOnly{display:none}.mobileOnly{display:inline}.canvasbox{padding:2px}.slots{grid-template-columns:repeat(2,minmax(0,1fr));gap:5px}.slot{padding:5px}.preview{width:76px;height:38px}.slotTabs{gap:3px}.slotTabs button{min-height:32px}.smallcanvas{width:min(calc(100vw - 24px),512px)}input[type=file]{font-size:11px;padding:5px}.card>p.help:first-of-type{margin:3px 0}}
@media(max-width:390px){.iconbtn{height:32px;min-height:32px;padding:4px}.iconbtn svg{width:18px;height:18px}.quickToggle{padding:2px 3px}.paintActions button{font-size:10px}.pixelcanvas{max-height:calc(100svh - 205px)}}

</style>
</head>
<body>
<div class="top"><div class="topin">
  <div class="titleline"><div><h1>媒体工作室</h1><div class="subtitle">{{PROJECT_CREDIT}} · v{{PROJECT_VERSION}}</div></div><span id="device" class="pill">读取状态…</span></div>
  <div class="tabs" role="tablist"><button data-tab="carousel" class="active"><span class="tabFull">图片轮播</span><span class="tabShort">图片</span></button><button data-tab="paint"><span class="tabFull">像素画板</span><span class="tabShort">画板</span></button><button data-tab="clock"><span class="tabFull">自定义时钟</span><span class="tabShort">时钟</span></button><button data-tab="anim"><span class="tabFull">动图</span><span class="tabShort">动图</span></button><button data-tab="novel"><span class="tabFull">TXT 小说</span><span class="tabShort">TXT</span></button><button data-tab="ota"><span class="tabFull">固件升级</span><span class="tabShort">OTA</span></button><button id="backBtn" class="alt"><span class="tabFull">设备设置</span><span class="tabShort">设置</span></button></div>
  <div id="msg" class="status" aria-live="polite"></div>
</div></div>

<main class="shell">
<section id="panel-carousel" class="panel active">
  <div class="card"><h2>128×64 图片轮播</h2><p class="help">支持常见图片格式，最多保存 8 张。</p>
    <div class="row"><input id="files" type="file" accept="image/*" multiple><select id="fit"><option value="stretch">拉伸到128×64</option><option value="contain" selected>完整显示并留黑边</option><option value="cover">铺满并裁剪</option></select><button id="uploadBtn">上传到空位</button></div>
    <div class="row"><label>停留秒数 <input id="speed" type="number" min="0.2" max="60" step="0.1" value="3"></label><button id="playBtn" class="good">保存速度并轮播</button><button id="clockBtn" class="alt">返回数字时钟</button></div>
  </div>
  <div class="card"><h3>图片位置</h3><div id="slots" class="slots"></div></div>
</section>

<section id="panel-anim" class="panel">
  <div class="card"><h2>128×64 动图</h2><p class="help">支持 GIF / 动态 WebP。浏览器逐帧拆开、转成 RGB565 再上传，屏上不解码。最多 3 条，每条最多 40 帧，帧率 2~15。</p>
    <div class="row"><input id="animFile" type="file" accept="image/*"><button id="animParse">解析动图</button></div>
    <div class="row"><label>帧率 <input id="animFps" type="number" min="2" max="15" value="10"></label><label>填充 <select id="animFit"><option value="cover" selected>铺满裁剪</option><option value="contain">完整留黑边</option><option value="stretch">拉伸</option></select></label><button id="animRotate" class="alt">旋转90°</button></div>
    <div class="row"><span id="animInfo" class="pill">未解析</span><button id="animUpload" class="good" disabled>上传到空位</button><button id="animShow" class="alt">在屏上播放</button></div>
    <div class="row"><canvas id="animPrev" width="128" height="64" style="width:100%;max-width:512px;image-rendering:pixelated;border:1px solid var(--line);border-radius:6px;background:#000"></canvas></div>
  </div>
  <div class="card"><h3>动图位置</h3><div id="animSlots" class="slots"></div></div>
</section>

<section id="panel-novel" class="panel">
  <div class="card"><h2>TXT 小说</h2><p class="help">上传 .txt，屏上 8 字一行、4 行一屏，逐行向上滚。UTF-8 和 GBK 都能读，最大 2MB；超过就分卷。</p>
    <div class="row"><input id="novelFile" type="file" accept=".txt,text/plain"><button id="novelParse">读取并预览</button></div>
    <div class="row"><span id="novelInfo" class="pill">未选择</span><button id="novelUpload" class="good" disabled>上传到屏</button><button id="novelShow" class="alt">在屏上显示</button></div>
    <div class="row"><button id="novelPlay" class="alt">继续</button><button id="novelPause" class="alt">暂停</button><button id="novelSlow" class="alt">慢一点</button><button id="novelFast" class="alt">快一点</button><button id="novelResetBtn" class="danger">从头开始</button></div>
    <pre id="novelPreview" style="max-height:220px;overflow:auto;white-space:pre-wrap;background:#0b1722;border:1px solid var(--line);border-radius:6px;padding:8px;margin:0;font-size:13px;line-height:1.5;color:#cfe3f5">选了文件点“读取并预览”，这里显示开头。</pre>
  </div>
</section>

<section id="panel-ota" class="panel">
  <div class="card"><h2>固件在线升级（OTA）</h2>
    <p class="help">第一次刷这一版仍然要用 USB 线（分区表改成了两个 4MB 应用区）。从这一版起，以后改代码只要在 IDE 里「项目 → 导出已编译的二进制文件」，把生成的 .bin 传上来就行，不用再插线。</p>
    <div class="row"><span class="pill" id="otaVer">版本 -</span><span class="pill" id="otaFree">-</span><span class="pill" id="otaMsg">就绪</span></div>
    <div class="row"><label style="min-width:78px">更新地址</label><input id="otaBase" type="text" placeholder="https://.../firmware" style="flex:1"><button id="otaSaveBase" class="alt">保存</button></div>
    <div class="row"><button id="otaCheck" class="alt">检查更新</button><button id="otaPull" class="good" disabled>下载并安装</button></div>
    <div class="row"><div style="flex:1;height:8px;background:#0b1722;border:1px solid var(--line);border-radius:4px;overflow:hidden"><div id="otaBar" style="height:100%;width:0;background:#2ecc71;transition:width .3s"></div></div></div>
    <div class="row"><input id="otaFile" type="file" accept=".bin"><button id="otaUpload" class="danger">上传 .bin 升级</button></div>
    <p class="help">上传的 .bin 建议不超过 4MB（应用区大小）。升级时屏会卡一下、进度条走完自动重启，属正常。</p>
  </div>
</section>

<section id="panel-paint" class="panel">
  <div class="card paintIntro"><div><h2>128×64 像素画板</h2><div class="help">触摸绘制、几何图形、中文文字、撤销重做和实时同步</div></div><span class="pill">128×64</span></div>
  <div class="paintWorkspace">
    <div class="card compactCard paintToolbar">
      <div class="toolstrip" id="tools" aria-label="绘图工具">
        <button data-tool="pen" class="iconbtn active" title="画笔" aria-label="画笔"><svg viewBox="0 0 24 24"><path d="M4 20l4.2-1 10.9-10.9a2.1 2.1 0 0 0-3-3L5.2 16z"/><path d="M14.8 6.2l3 3"/></svg></button>
        <button data-tool="eraser" class="iconbtn" title="橡皮擦" aria-label="橡皮擦"><svg viewBox="0 0 24 24"><path d="M4.5 15.5l8.7-9a2 2 0 0 1 2.8 0l3 3a2 2 0 0 1 0 2.8l-6.8 7.2H8z"/><path d="M12 19.5h8"/></svg></button>
        <button data-tool="line" class="iconbtn" title="直线" aria-label="直线"><svg viewBox="0 0 24 24"><path d="M4 20L20 4"/><circle cx="4" cy="20" r="1.5"/><circle cx="20" cy="4" r="1.5"/></svg></button>
        <button data-tool="rect" class="iconbtn" title="矩形" aria-label="矩形"><svg viewBox="0 0 24 24"><rect x="4" y="6" width="16" height="12" rx="1"/></svg></button>
        <button data-tool="ellipse" class="iconbtn" title="圆形或椭圆" aria-label="圆形或椭圆"><svg viewBox="0 0 24 24"><ellipse cx="12" cy="12" rx="8" ry="6"/></svg></button>
        <button data-tool="triangle" class="iconbtn" title="三角形" aria-label="三角形"><svg viewBox="0 0 24 24"><path d="M12 4L21 19H3z"/></svg></button>
        <button data-tool="fill" class="iconbtn" title="油漆桶填充" aria-label="油漆桶填充"><svg viewBox="0 0 24 24"><path d="M6 4l10 10-6 6-6-6 9-9"/><path d="M17 16c0 0 3 2.3 3 4a3 3 0 0 1-6 0c0-1.7 3-4 3-4z"/></svg></button>
        <button data-tool="picker" class="iconbtn" title="取色器" aria-label="取色器"><svg viewBox="0 0 24 24"><path d="M14 5l5 5"/><path d="M12.5 6.5l5-5 5 5-5 5"/><path d="M14.5 9.5L6 18l-3 1 1-3 8.5-8.5"/></svg></button>
        <button data-tool="text" class="iconbtn" title="文字，支持中文" aria-label="文字"><svg viewBox="0 0 24 24"><path d="M5 5h14M12 5v14M8 19h8"/></svg></button>
      </div>
      <div class="paintQuick">
        <div class="quickGroup">
          <label class="miniLabel" title="自定义绘图颜色"><input id="color" type="color" value="#00ff88" aria-label="自定义绘图颜色"></label>
          <label class="miniLabel" title="线条粗细"><span>粗</span><select id="brushSize" aria-label="线条粗细"><option>1</option><option>2</option><option>3</option><option>4</option></select></label>
          <label class="quickToggle" title="填充几何图形"><input id="shapeFill" type="checkbox"><span>实心</span></label>
          <label class="quickToggle" title="显示像素网格"><input id="grid" type="checkbox" checked><span>网格</span></label>
          <label class="quickToggle" title="实时同步LED屏"><input id="live" type="checkbox" checked><span>实时</span></label>
        </div>
        <div class="editBtns">
          <button id="undoBtn" class="iconbtn alt" title="撤销" aria-label="撤销"><svg viewBox="0 0 24 24"><path d="M9 7L4 12l5 5"/><path d="M5 12h8a6 6 0 0 1 6 6"/></svg></button>
          <button id="redoBtn" class="iconbtn alt" title="重做" aria-label="重做"><svg viewBox="0 0 24 24"><path d="M15 7l5 5-5 5"/><path d="M19 12h-8a6 6 0 0 0-6 6"/></svg></button>
          <button id="clearBtn" class="iconbtn danger" title="清空画板" aria-label="清空画板"><svg viewBox="0 0 24 24"><path d="M4 7h16M9 7V4h6v3M7 7l1 13h8l1-13M10 11v5M14 11v5"/></svg></button>
        </div>
      </div>
      <div id="paintPalette" class="paintPalette" aria-label="常用绘图颜色">
        <button type="button" class="colorSwatch" data-color="#000000" style="--swatch:#000000" title="黑色" aria-label="黑色"></button>
        <button type="button" class="colorSwatch" data-color="#ffffff" style="--swatch:#ffffff" title="白色" aria-label="白色"></button>
        <button type="button" class="colorSwatch" data-color="#ff3030" style="--swatch:#ff3030" title="红色" aria-label="红色"></button>
        <button type="button" class="colorSwatch" data-color="#ff8a00" style="--swatch:#ff8a00" title="橙色" aria-label="橙色"></button>
        <button type="button" class="colorSwatch" data-color="#ffd500" style="--swatch:#ffd500" title="黄色" aria-label="黄色"></button>
        <button type="button" class="colorSwatch" data-color="#48d35b" style="--swatch:#48d35b" title="绿色" aria-label="绿色"></button>
        <button type="button" class="colorSwatch active" data-color="#00ff88" style="--swatch:#00ff88" title="亮绿色" aria-label="亮绿色"></button>
        <button type="button" class="colorSwatch" data-color="#00d8ff" style="--swatch:#00d8ff" title="青色" aria-label="青色"></button>
        <button type="button" class="colorSwatch" data-color="#2979ff" style="--swatch:#2979ff" title="蓝色" aria-label="蓝色"></button>
        <button type="button" class="colorSwatch" data-color="#8a52ff" style="--swatch:#8a52ff" title="紫色" aria-label="紫色"></button>
        <button type="button" class="colorSwatch" data-color="#ff4fc3" style="--swatch:#ff4fc3" title="粉色" aria-label="粉色"></button>
        <button type="button" class="colorSwatch" data-color="#8b5a2b" style="--swatch:#8b5a2b" title="棕色" aria-label="棕色"></button>
        <input id="colorHex" class="colorHex" type="text" value="#00ff88" maxlength="7" inputmode="text" autocomplete="off" spellcheck="false" aria-label="十六进制颜色">
        <button id="colorApply" type="button" class="colorApply alt">应用</button>
      </div>
    </div>
    <div class="card canvasbox paintCanvasCard"><canvas id="paint" class="pixelcanvas" width="128" height="64"></canvas></div>
    <div class="card paintSide">
      <details id="textOptions"><summary>文字设置（支持中文）</summary>
        <textarea id="textValue" placeholder="输入中文或英文；选择文字工具后，在画布上点一下放置"></textarea>
        <div class="formgrid"><label>字号<input id="fontSize" type="number" min="5" max="32" value="12"></label><label>字体<select id="fontFamily"><option value="sans-serif">黑体</option><option value="serif">宋体</option><option value="monospace">等宽</option></select></label><label><span>粗体</span><input id="fontBold" type="checkbox"></label><label><span>像素清晰</span><input id="fontCrisp" type="checkbox" checked></label></div>
      </details>
      <details><summary>导入与导出</summary>
        <div class="row"><input id="paintImport" type="file" accept="image/*"><select id="paintFit"><option value="contain">完整</option><option value="cover">铺满</option><option value="stretch">拉伸</option></select><button id="importPaintBtn">导入</button><button id="exportPaintBtn" class="alt">导出PNG</button></div>
      </details>
      
      <div class="paintActions"><button id="saveBtn" class="good"><span class="btnIcon">✓</span>保存显示</button><button id="showDrawingBtn"><span class="btnIcon">▣</span>仅显示</button><button id="useBgBtn" class="alt"><span class="btnIcon">◫</span>时钟背景</button></div>
    </div>
  </div>
</section>

<section id="panel-clock" class="panel">
  <div class="card"><h2>自定义静态/动态时钟</h2><p class="help">支持背景、点阵时间、内置特效和最多 12 帧精灵。</p>
    <div id="ccSlots" class="slotTabs"><button data-slot="0" class="active">表盘1</button><button data-slot="1">表盘2</button><button data-slot="2">表盘3</button><button data-slot="3">表盘4</button></div>
  </div>
  <div class="grid2">
    <div class="card"><h3>实时预览</h3><div class="canvasbox"><canvas id="clockPreview" class="smallcanvas" width="1024" height="512"></canvas></div></div>
    <div class="card controls">
      <details open><summary>背景</summary>
        <div class="row"><input id="ccBgFile" type="file" accept="image/*"><select id="ccBgFit"><option value="contain">完整显示</option><option value="cover">铺满裁剪</option><option value="stretch">拉伸</option></select><button id="ccUploadBg">上传背景</button></div>
        <div class="row"><button id="ccUseDrawing" class="alt">使用当前画板</button><button id="ccClearBg" class="danger">清空背景</button></div>
      </details>
      <details open><summary>时间</summary>
        <div class="formgrid">
          <label>格式<select id="ccTimeFormat"><option value="0">HH:MM</option><option value="1">HH:MM:SS</option><option value="2">HH MM</option></select></label>
          <label>字号<select id="ccTimeSize"><option value="1">1倍</option><option value="2">2倍</option></select></label>
          <label>点阵字体<select id="ccTimeFont"><option value="0">清晰5×7</option><option value="1">七段数码</option></select></label>
          <label>X位置<input id="ccTimeX" type="number" min="-1" max="127" value="-1"></label><label>Y位置<input id="ccTimeY" type="number" min="-16" max="63" value="14"></label>
          <label>颜色<input id="ccTimeColor" type="color" value="#ffffff"></label><label><span>冒号闪烁</span><input id="ccBlinkColon" type="checkbox" checked></label>
        </div><p class="help">X=-1 自动居中。</p>
      </details>
      <details open><summary>内置像素特效</summary>
        <div class="formgrid">
          <label>背景特效<select id="ccEffectMode"><option value="0">关闭</option><option value="1">底部火焰</option><option value="2">星光闪烁</option><option value="3">像素雨滴</option></select></label>
          <label>特效强度<input id="ccEffectIntensity" type="number" min="10" max="100" value="65"></label>
        </div>
      </details>
      <details><summary>日期和星期</summary>
        <div class="formgrid">
          <label><span>显示日期</span><input id="ccShowDate" type="checkbox" checked></label><label>日期格式<select id="ccDateFormat"><option value="0">MM-DD</option><option value="1">YYYY-MM-DD</option><option value="2">MM/DD</option></select></label>
          <label>日期X<input id="ccDateX" type="number" min="-1" max="127" value="-1"></label><label>日期Y<input id="ccDateY" type="number" min="-8" max="63" value="36"></label><label>日期颜色<input id="ccDateColor" type="color" value="#00ffff"></label>
          <label><span>显示星期</span><input id="ccShowWeekday" type="checkbox" checked></label><label>星期X<input id="ccWeekdayX" type="number" min="-1" max="127" value="-1"></label><label>星期Y<input id="ccWeekdayY" type="number" min="-8" max="63" value="49"></label><label>星期颜色<input id="ccWeekdayColor" type="color" value="#ffff00"></label>
        </div>
      </details>
      <details><summary>动态精灵</summary>
        <div class="row"><input id="ccSpriteFiles" type="file" accept="image/*" multiple><button id="ccUploadSprites">替换精灵帧</button><button id="ccClearSprites" class="danger">清空精灵</button></div>
        <div class="formgrid">
          <label><span>启用精灵</span><input id="ccSpriteEnabled" type="checkbox"></label><label><span>显示在文字前</span><input id="ccSpriteFront" type="checkbox"></label>
          <label>精灵宽<input id="ccSpriteW" type="number" min="1" max="32" value="16"></label><label>精灵高<input id="ccSpriteH" type="number" min="1" max="32" value="16"></label>
          <label>动画触发<select id="ccAnimMode"><option value="0">静态首帧</option><option value="1">持续循环</option><option value="2">每秒触发</option><option value="3">每分钟触发</option><option value="4">每小时触发</option></select></label>
          <label>运动方式<select id="ccMotionMode"><option value="0">固定位置</option><option value="1">水平移动</option><option value="2">垂直移动</option><option value="3">起终点往返</option><option value="4">跳跃</option></select></label>
          <label>起点X<input id="ccSpriteX" type="number" min="-31" max="127" value="0"></label><label>起点Y<input id="ccSpriteY" type="number" min="-31" max="63" value="46"></label>
          <label>终点X<input id="ccEndX" type="number" min="-31" max="127" value="48"></label><label>终点Y<input id="ccEndY" type="number" min="-31" max="63" value="46"></label>
          <label>跳跃高度<input id="ccJumpHeight" type="number" min="0" max="63" value="12"></label><label>帧间隔ms<input id="ccFrameMs" type="number" min="40" max="2000" value="120"></label>
          <label>动作时长ms<input id="ccDurationMs" type="number" min="200" max="60000" value="1600"></label><label><span>帧序列往返</span><input id="ccFramePingPong" type="checkbox"></label>
          <label>透明色<input id="ccTransparent" type="color" value="#ff00ff"></label><div id="ccFrameInfo" class="help">精灵帧：0</div>
        </div><p class="help">精灵最大 32×32，共 12 帧。</p>
      </details>
      <div class="stickyActions"><div class="row"><button id="ccPreviewApply" class="alt">应用到屏幕</button><button id="ccSave" class="good">保存并显示</button><button id="ccReload">重新读取</button></div></div>
    </div>
  </div>
</section>
<div class="projectCredit">ESP32-S3 Pixel Clock · v{{PROJECT_VERSION}}</div>
</main>
<script>
'use strict';
const $=id=>document.getElementById(id), CELL=8,W=128,H=64,N=W*H,VIEW=W*CELL,VH=H*CELL;
const msg=$('msg'),device=$('device');
function say(t,bad=false){msg.textContent=t;msg.style.color=bad?'#ff8a8a':'#73e2a7'}
function clamp(v,a,b){return Math.max(a,Math.min(b,v))}
function hexTo565(hex){const n=parseInt(hex.slice(1),16),r=n>>16,g=(n>>8)&255,b=n&255;return((r&248)<<8)|((g&252)<<3)|(b>>3)}
function c565ToHex(v){const r=Math.round(((v>>11)&31)*255/31),g=Math.round(((v>>5)&63)*255/63),b=Math.round((v&31)*255/31);return'#'+[r,g,b].map(x=>x.toString(16).padStart(2,'0')).join('')}
function rgb565Bytes(buf){const out=new Uint8Array(buf.length*2);for(let i=0;i<buf.length;i++){out[i*2]=buf[i]>>8;out[i*2+1]=buf[i]&255}return out}
function bytesTo565(b,count=N){const out=new Uint16Array(count);for(let i=0;i<count;i++)out[i]=(b[i*2]<<8)|b[i*2+1];return out}
async function fetchText(url,opt){const r=await fetch(url,opt);const t=await r.text();if(!r.ok)throw new Error(t||('HTTP '+r.status));return t}
function imageDataFrom565(buf,w=W,h=H){const im=new ImageData(w,h);for(let i=0;i<buf.length;i++){const v=buf[i],q=i*4;im.data[q]=((v>>11)&31)*255/31;im.data[q+1]=((v>>5)&63)*255/63;im.data[q+2]=(v&31)*255/31;im.data[q+3]=255}return im}

// ---------- 页面标签 ----------
document.querySelectorAll('[data-tab]').forEach(b=>b.onclick=()=>{document.querySelectorAll('[data-tab]').forEach(x=>x.classList.toggle('active',x===b));document.querySelectorAll('.panel').forEach(p=>p.classList.remove('active'));$('panel-'+b.dataset.tab).classList.add('active');if(b.dataset.tab==='clock')loadCustomSlot(ccSlot);if(b.dataset.tab==='anim')refreshAnimSlots();if(b.dataset.tab==='novel')refreshNovelStatus();if(b.dataset.tab==='ota')otaRefresh()});
$('backBtn').onclick=()=>location.href='/';

// ---------- 图片转换与轮播 ----------
function imageTo565(file,fit,w=W,h=H,transparent=false){return new Promise((resolve,reject)=>{const img=new Image(),u=URL.createObjectURL(file);img.onload=()=>{const c=document.createElement('canvas');c.width=w;c.height=h;const x=c.getContext('2d',{alpha:true});x.imageSmoothingEnabled=false;x.clearRect(0,0,w,h);let dx=0,dy=0,dw=w,dh=h;if(fit!=='stretch'){const scale=fit==='contain'?Math.min(w/img.width,h/img.height):Math.max(w/img.width,h/img.height);dw=img.width*scale;dh=img.height*scale;dx=(w-dw)/2;dy=(h-dh)/2}x.drawImage(img,dx,dy,dw,dh);const d=x.getImageData(0,0,w,h).data,out=new Uint16Array(w*h),key=hexTo565($('ccTransparent')?.value||'#ff00ff');for(let i=0;i<out.length;i++){const a=d[i*4+3];if(transparent&&a<128){out[i]=key;continue}const r=a<16?0:d[i*4],g=a<16?0:d[i*4+1],b=a<16?0:d[i*4+2];out[i]=((r&248)<<8)|((g&252)<<3)|(b>>3)}URL.revokeObjectURL(u);resolve(out)};img.onerror=()=>{URL.revokeObjectURL(u);reject(new Error('图片读取失败'))};img.src=u})}
async function uploadBlob(url,bytes,name='image.rgb'){const fd=new FormData();fd.append('file',new Blob([bytes],{type:'application/octet-stream'}),name);return fetchText(url,{method:'POST',body:fd})}
async function uploadSlide(slot,buf){return uploadBlob('/api/image?slot='+slot,rgb565Bytes(buf),`slide${slot}.rgb`)}
$('uploadBtn').onclick=async()=>{const fs=[...$('files').files];if(!fs.length)return say('请先选择图片',true);try{const st=await(await fetch('/api/status')).json(),empty=[];for(let i=0;i<8;i++)if(!st.slots[i])empty.push(i);if(fs.length>empty.length)throw new Error(`空闲位置只有 ${empty.length} 个`);for(let i=0;i<fs.length;i++){say(`处理 ${i+1}/${fs.length}：${fs[i].name}`);await uploadSlide(empty[i],await imageTo565(fs[i],$('fit').value))}say('图片上传完成');await refreshAll()}catch(e){say(e.message,true)}};
$('playBtn').onclick=async()=>{try{const ms=Math.round(clamp(parseFloat($('speed').value)||3,.2,60)*1000);say(await fetchText('/api/carousel?speed='+ms,{method:'POST'}));refreshStatus()}catch(e){say(e.message,true)}};
$('clockBtn').onclick=async()=>{try{await fetchText('/api/show?face=0',{method:'POST'});say('已切换回数字时钟');refreshStatus()}catch(e){say(e.message,true)}};
async function deleteSlot(i){if(!confirm(`删除位置 ${i+1} 的图片？`))return;try{say(await fetchText('/api/delete?slot='+i,{method:'POST'}));refreshAll()}catch(e){say(e.message,true)}}
async function previewSlot(i,cv){try{const r=await fetch('/api/slide?slot='+i+'&t='+Date.now());if(!r.ok)return;const b=new Uint8Array(await r.arrayBuffer());cv.getContext('2d').putImageData(imageDataFrom565(bytesTo565(b)),0,0)}catch(e){}}
async function refreshSlots(){const st=await(await fetch('/api/status?'+Date.now())).json(),box=$('slots');box.innerHTML='';for(let i=0;i<8;i++){const d=document.createElement('div');d.className='slot';d.innerHTML=`<b>位置 ${i+1}</b><canvas class="preview" width="${W}" height="${H}"></canvas><div>${st.slots[i]?'已保存':'空闲'}</div>${st.slots[i]?`<button class="danger" data-del="${i}">删除</button>`:''}`;box.appendChild(d);const del=d.querySelector('[data-del]');if(del)del.onclick=()=>deleteSlot(i);if(st.slots[i])previewSlot(i,d.querySelector('canvas'))}}

// ---------- 高级画板 ----------
const paint=$('paint'),pctx=paint.getContext('2d'),pixels=new Uint16Array(N),shadow=new Uint16Array(N);
let tool='pen',dragging=false,startPt=null,lastPt=null,basePixels=null,pending=new Map(),flushTimer=0,history=[],redoStack=[],paintRaf=0;
// 画布本身只是 128×64 位图，靠 CSS 放大；网格用 CSS 背景画，不再每帧重绘 80 条线。
const GRID_BG='repeating-linear-gradient(to right,rgba(150,180,200,.22) 0 1px,transparent 1px 100%),repeating-linear-gradient(to bottom,rgba(150,180,200,.22) 0 1px,transparent 1px 100%)';
function applyGrid(){paint.style.backgroundColor='#000';paint.style.backgroundImage=$('grid').checked?GRID_BG:'none';paint.style.backgroundSize=`calc(100% / ${W}) calc(100% / ${H})`}
function flushPaint(){pctx.putImageData(imageDataFrom565(pixels),0,0)}
function renderPaint(){flushPaint()}
function requestPaint(){if(paintRaf)return;paintRaf=requestAnimationFrame(()=>{paintRaf=0;flushPaint()})}
function normalizePaintColor(v){v=String(v||'').trim().toLowerCase();if(/^[0-9a-f]{6}$/.test(v))v='#'+v;return/^#[0-9a-f]{6}$/.test(v)?v:null}
function setPaintColor(v,notify=false){const hex=normalizePaintColor(v);if(!hex){if(notify)say('颜色格式应为 #RRGGBB',true);return false}$('color').value=hex;$('colorHex').value=hex;$('paintPalette').querySelectorAll('[data-color]').forEach(b=>b.classList.toggle('active',b.dataset.color.toLowerCase()===hex));if(notify)say('绘图颜色已切换为 '+hex);return true}
$('paintPalette').querySelectorAll('[data-color]').forEach(b=>b.addEventListener('click',e=>{e.preventDefault();setPaintColor(b.dataset.color)}));
$('color').addEventListener('input',()=>setPaintColor($('color').value));$('color').addEventListener('change',()=>setPaintColor($('color').value));
$('colorApply').onclick=()=>setPaintColor($('colorHex').value,true);$('colorHex').addEventListener('keydown',e=>{if(e.key==='Enter'){e.preventDefault();$('colorApply').click()}});setPaintColor($('color').value);
function point(e){const r=paint.getBoundingClientRect();return{x:clamp(Math.floor((e.clientX-r.left)*W/r.width),0,W-1),y:clamp(Math.floor((e.clientY-r.top)*H/r.height),0,H-1)}}
function idx(x,y){return y*W+x}function setpx(buf,x,y,c){if(x>=0&&x<W&&y>=0&&y<H)buf[idx(x,y)]=c}
function brush(buf,x,y,c,size=1){const a=Math.floor((size-1)/2),b=Math.ceil((size-1)/2);for(let yy=y-a;yy<=y+b;yy++)for(let xx=x-a;xx<=x+b;xx++)setpx(buf,xx,yy,c)}
function line(buf,x0,y0,x1,y1,c,size=1){let dx=Math.abs(x1-x0),sx=x0<x1?1:-1,dy=-Math.abs(y1-y0),sy=y0<y1?1:-1,err=dx+dy;for(;;){brush(buf,x0,y0,c,size);if(x0===x1&&y0===y1)break;const e2=2*err;if(e2>=dy){err+=dy;x0+=sx}if(e2<=dx){err+=dx;y0+=sy}}}
function rectShape(buf,a,b,c,size,fill){const x0=Math.min(a.x,b.x),x1=Math.max(a.x,b.x),y0=Math.min(a.y,b.y),y1=Math.max(a.y,b.y);if(fill){for(let y=y0;y<=y1;y++)for(let x=x0;x<=x1;x++)setpx(buf,x,y,c)}else{line(buf,x0,y0,x1,y0,c,size);line(buf,x1,y0,x1,y1,c,size);line(buf,x1,y1,x0,y1,c,size);line(buf,x0,y1,x0,y0,c,size)}}
function ellipseShape(buf,a,b,c,size,fill){const cx=(a.x+b.x)/2,cy=(a.y+b.y)/2,rx=Math.abs(a.x-b.x)/2,ry=Math.abs(a.y-b.y)/2;if(rx<.5||ry<.5){line(buf,a.x,a.y,b.x,b.y,c,size);return}if(fill){for(let y=Math.ceil(cy-ry);y<=Math.floor(cy+ry);y++){const q=(y-cy)/ry,span=rx*Math.sqrt(Math.max(0,1-q*q));for(let x=Math.ceil(cx-span);x<=Math.floor(cx+span);x++)setpx(buf,x,y,c)}}else{let prev=null,steps=Math.max(36,Math.ceil(2*Math.PI*Math.max(rx,ry)*2));for(let i=0;i<=steps;i++){const t=2*Math.PI*i/steps,p={x:Math.round(cx+rx*Math.cos(t)),y:Math.round(cy+ry*Math.sin(t))};if(prev)line(buf,prev.x,prev.y,p.x,p.y,c,size);prev=p}}}
function triPoints(a,b){return[a,{x:b.x,y:b.y},{x:2*a.x-b.x,y:b.y}]}
function sign(p1,p2,p3){return(p1.x-p3.x)*(p2.y-p3.y)-(p2.x-p3.x)*(p1.y-p3.y)}
function triangleShape(buf,a,b,c,size,fill){const t=triPoints(a,b);if(fill){const minX=clamp(Math.min(...t.map(p=>p.x)),0,W-1),maxX=clamp(Math.max(...t.map(p=>p.x)),0,W-1),minY=clamp(Math.min(...t.map(p=>p.y)),0,H-1),maxY=clamp(Math.max(...t.map(p=>p.y)),0,H-1);for(let y=minY;y<=maxY;y++)for(let x=minX;x<=maxX;x++){const p={x,y},d1=sign(p,t[0],t[1]),d2=sign(p,t[1],t[2]),d3=sign(p,t[2],t[0]),neg=d1<0||d2<0||d3<0,pos=d1>0||d2>0||d3>0;if(!(neg&&pos))setpx(buf,x,y,c)}}else{line(buf,t[0].x,t[0].y,t[1].x,t[1].y,c,size);line(buf,t[1].x,t[1].y,t[2].x,t[2].y,c,size);line(buf,t[2].x,t[2].y,t[0].x,t[0].y,c,size)}}
function flood(buf,x,y,newC){const old=buf[idx(x,y)];if(old===newC)return;const q=[[x,y]];buf[idx(x,y)]=newC;for(let n=0;n<q.length;n++){const[pX,pY]=q[n];for(const[dX,dY]of[[1,0],[-1,0],[0,1],[0,-1]]){const nx=pX+dX,ny=pY+dY;if(nx>=0&&nx<W&&ny>=0&&ny<H&&buf[idx(nx,ny)]===old){buf[idx(nx,ny)]=newC;q.push([nx,ny])}}}}
function pushHistory(){history.push(new Uint16Array(pixels));if(history.length>20)history.shift();redoStack=[];updateUndo()}
function updateUndo(){$('undoBtn').disabled=!history.length;$('redoBtn').disabled=!redoStack.length}
function selectedColor(){return tool==='eraser'?0:hexTo565($('color').value)}
function brushSize(){const n=+$('brushSize').value||1;return tool==='eraser'?Math.min(8,n*2):n}
// 只比对本次落笔碰到的矩形区域，不再每次 pointermove 整块 diff 8192 像素
function syncRange(x0,y0,x1,y1,pad){const minX=clamp(Math.min(x0,x1)-pad,0,W-1),maxX=clamp(Math.max(x0,x1)+pad,0,W-1),minY=clamp(Math.min(y0,y1)-pad,0,H-1),maxY=clamp(Math.max(y0,y1)+pad,0,H-1);let n=0;for(let y=minY;y<=maxY;y++)for(let x=minX;x<=maxX;x++){const i=y*W+x,v=pixels[i];if(v!==shadow[i]){shadow[i]=v;pending.set(i,{x,y,c:v});n++}}return n}
function syncAll(){let n=0;for(let i=0;i<N;i++){const v=pixels[i];if(v!==shadow[i]){shadow[i]=v;pending.set(i,{x:i%W,y:(i/W)|0,c:v});n++}}return n}
function resetShadow(){shadow.set(pixels);pending.clear()}
function commitLive(n){if(n>560){pending.clear();uploadDrawingFrame($('live').checked).catch(e=>say(e.message,true));return}if(n)scheduleFlush()}
function drawShape(buf,a,b){const c=selectedColor(),sz=brushSize(),fill=$('shapeFill').checked;if(tool==='line')line(buf,a.x,a.y,b.x,b.y,c,sz);else if(tool==='rect')rectShape(buf,a,b,c,sz,fill);else if(tool==='ellipse')ellipseShape(buf,a,b,c,sz,fill);else if(tool==='triangle')triangleShape(buf,a,b,c,sz,fill)}
function placeText(x,y){const text=$('textValue').value;if(!text)return say('请先输入文字',true);const base=document.createElement('canvas');base.width=W;base.height=H;const bx=base.getContext('2d');bx.putImageData(imageDataFrom565(pixels),0,0);const ov=document.createElement('canvas');ov.width=W;ov.height=H;const ox=ov.getContext('2d');const size=clamp(+$('fontSize').value||12,5,32),family=$('fontFamily').value,bold=$('fontBold').checked?'bold ':'';ox.font=`${bold}${size}px ${family}`;ox.textBaseline='top';ox.fillStyle=$('color').value;const lines=$('textValue').value.split(/\r?\n/);lines.forEach((s,i)=>ox.fillText(s,x,y+i*(size+1)));const d=ox.getImageData(0,0,W,H).data,c=hexTo565($('color').value),crisp=$('fontCrisp').checked;for(let i=0;i<N;i++){const a=d[i*4+3];if(a<24)continue;if(crisp)pixels[i]=c;else pixels[i]=((d[i*4]&248)<<8)|((d[i*4+1]&252)<<3)|(d[i*4+2]>>3)}}
paint.addEventListener('pointerdown',e=>{e.preventDefault();const p=point(e);if(tool==='picker'){setPaintColor(c565ToHex(pixels[idx(p.x,p.y)]));say('已取色');return}pushHistory();if(tool==='fill'){flood(pixels,p.x,p.y,selectedColor());renderPaint();commitLive(syncAll());return}if(tool==='text'){placeText(p.x,p.y);renderPaint();commitLive(syncAll());return}dragging=true;startPt=lastPt=p;basePixels=new Uint16Array(pixels);paint.setPointerCapture?.(e.pointerId);if(tool==='pen'||tool==='eraser'){const sz=brushSize();brush(pixels,p.x,p.y,selectedColor(),sz);renderPaint();commitLive(syncRange(p.x,p.y,p.x,p.y,sz))}});
paint.addEventListener('pointermove',e=>{if(!dragging)return;e.preventDefault();const p=point(e);if(tool==='pen'||tool==='eraser'){const sz=brushSize();line(pixels,lastPt.x,lastPt.y,p.x,p.y,selectedColor(),sz);const from=lastPt;lastPt=p;requestPaint();commitLive(syncRange(from.x,from.y,p.x,p.y,sz))}else{pixels.set(basePixels);drawShape(pixels,startPt,p);requestPaint()}});
function finishPointer(e){if(!dragging)return;const p=point(e);dragging=false;if(tool!=='pen'&&tool!=='eraser'){pixels.set(basePixels);drawShape(pixels,startPt,p);renderPaint();commitLive(syncAll())}}
paint.addEventListener('pointerup',finishPointer);paint.addEventListener('pointercancel',()=>{if(!dragging)return;dragging=false;if(tool!=='pen'&&tool!=='eraser'&&basePixels){pixels.set(basePixels);renderPaint();resetShadow()}});window.addEventListener('pointerup',e=>{if(dragging)finishPointer(e)});
$('tools').querySelectorAll('[data-tool]').forEach(b=>b.onclick=()=>{$('tools').querySelectorAll('[data-tool]').forEach(x=>x.classList.toggle('active',x===b));tool=b.dataset.tool;if(tool==='eraser')say('橡皮：擦成黑色，笔触按当前粗细翻倍');$('textOptions').open=tool==='text'||$('textOptions').open});$('grid').onchange=applyGrid;applyGrid();
function scheduleFlush(){if(!flushTimer)flushTimer=setTimeout(flushPixels,70)}
async function flushPixels(){clearTimeout(flushTimer);flushTimer=0;if(!pending.size||!$('live').checked){pending.clear();return}const arr=[...pending.values()];pending.clear();const data=arr.map(p=>`${p.x},${p.y},${p.c.toString(16).padStart(4,'0')}`).join(';');try{await fetchText('/api/pixels',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'live=1&d='+encodeURIComponent(data)})}catch(e){say(e.message,true)}}
async function uploadDrawingFrame(live=true){const fd=new FormData();fd.append('file',new Blob([rgb565Bytes(pixels)],{type:'application/octet-stream'}),'drawing.rgb');await fetchText('/api/drawing/frame?live='+(live?'1':'0'),{method:'POST',body:fd})}
async function loadDrawing(){try{const r=await fetch('/api/drawing?'+Date.now());if(r.ok){const b=new Uint8Array(await r.arrayBuffer());if(b.length===N*2)pixels.set(bytesTo565(b))}renderPaint();resetShadow();history=[];redoStack=[];updateUndo()}catch(e){renderPaint()}}
$('undoBtn').onclick=async()=>{if(!history.length)return;redoStack.push(new Uint16Array(pixels));pixels.set(history.pop());renderPaint();updateUndo();resetShadow();if($('live').checked)await uploadDrawingFrame(true)};$('redoBtn').onclick=async()=>{if(!redoStack.length)return;history.push(new Uint16Array(pixels));pixels.set(redoStack.pop());renderPaint();updateUndo();resetShadow();if($('live').checked)await uploadDrawingFrame(true)};
$('clearBtn').onclick=async()=>{if(!confirm('清空整个画板？'))return;pushHistory();pixels.fill(0);resetShadow();renderPaint();if($('live').checked)await uploadDrawingFrame(true);say('画板已清空，尚未写入Flash')};
$('saveBtn').onclick=async()=>{try{resetShadow();await uploadDrawingFrame(false);say(await fetchText('/api/drawing/save',{method:'POST'}));refreshStatus()}catch(e){say(e.message,true)}};
$('showDrawingBtn').onclick=async()=>{try{resetShadow();await uploadDrawingFrame(true);await fetchText('/api/show?face=6',{method:'POST'});say('已切换到画板显示');refreshStatus()}catch(e){say(e.message,true)}};
$('useBgBtn').onclick=()=>{document.querySelector('[data-tab="clock"]').click();say('请选择表盘槽位，然后点击“使用当前画板”')};
$('importPaintBtn').onclick=async()=>{const f=$('paintImport').files[0];if(!f)return say('请选择要导入的图片',true);try{pushHistory();pixels.set(await imageTo565(f,$('paintFit').value));renderPaint();resetShadow();if($('live').checked)await uploadDrawingFrame(true);say('图片已导入画板，点击保存后写入Flash')}catch(e){say(e.message,true)}};
$('exportPaintBtn').onclick=()=>{const c=document.createElement('canvas');c.width=W;c.height=H;c.getContext('2d').putImageData(imageDataFrom565(pixels),0,0);c.toBlob(blob=>{const a=document.createElement('a');a.href=URL.createObjectURL(blob);a.download='clockwise-paint-128x64.png';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),1000)},'image/png')};
// ---------- 自定义时钟 ----------
let ccSlot=0,ccCfg=null,ccBg=new Uint16Array(N),ccSprites=[],ccPreviewStart=performance.now();const ccCanvas=$('clockPreview'),ccCtx=ccCanvas.getContext('2d');
let ccFire=new Uint8Array(W*20),ccFxLast=0,ccFxFrame=0;
const CC_GLYPHS={
'0':['01110','10001','10011','10101','11001','10001','01110'],'1':['00100','01100','00100','00100','00100','00100','01110'],'2':['01110','10001','00001','00010','00100','01000','11111'],'3':['11110','00001','00001','01110','00001','00001','11110'],'4':['00010','00110','01010','10010','11111','00010','00010'],'5':['11111','10000','10000','11110','00001','00001','11110'],'6':['01110','10000','10000','11110','10001','10001','01110'],'7':['11111','00001','00010','00100','01000','01000','01000'],'8':['01110','10001','10001','01110','10001','10001','01110'],'9':['01110','10001','10001','01111','00001','00001','01110'],
':':['0','0','1','0','0','1','0'],'-':['000','000','000','111','000','000','000'],'/':['00001','00010','00010','00100','01000','01000','10000'],' ':['000','000','000','000','000','000','000'],
'A':['01110','10001','10001','11111','10001','10001','10001'],'D':['11110','10001','10001','10001','10001','10001','11110'],'E':['11111','10000','10000','11110','10000','10000','11111'],'F':['11111','10000','10000','11110','10000','10000','10000'],'H':['10001','10001','10001','11111','10001','10001','10001'],'I':['11111','00100','00100','00100','00100','00100','11111'],'M':['10001','11011','10101','10101','10001','10001','10001'],'N':['10001','11001','10101','10011','10001','10001','10001'],'O':['01110','10001','10001','10001','10001','10001','01110'],'R':['11110','10001','10001','11110','10100','10010','10001'],'S':['01111','10000','10000','01110','00001','00001','11110'],'T':['11111','00100','00100','00100','00100','00100','00100'],'U':['10001','10001','10001','10001','10001','10001','01110'],'W':['10001','10001','10001','10101','10101','11011','10001'],'Y':['10001','10001','01010','00100','00100','00100','00100']};
const SEG_MASK={'0':0x3f,'1':0x06,'2':0x5b,'3':0x4f,'4':0x66,'5':0x6d,'6':0x7d,'7':0x07,'8':0x7f,'9':0x6f,'-':0x40};
function resetCcEffect(){ccFire.fill(0);ccFxLast=0;ccFxFrame=0}
function ccCharWidth(ch,font,scale){if(font===1)return(ch===':'?1:ch===' '?3:5)*scale;return((CC_GLYPHS[ch]||CC_GLYPHS[' '])[0].length)*scale}
function ccTextWidth(text,font,scale){let w=0;[...text].forEach((ch,i)=>{w+=ccCharWidth(ch,font,scale);if(i<text.length-1)w+=scale});return w}
function ccBlockGlyph(x,ch,px,py,color,scale){const rows=CC_GLYPHS[ch]||CC_GLYPHS[' '];x.fillStyle=color;rows.forEach((row,yy)=>[...row].forEach((v,xx)=>{if(v==='1')x.fillRect(px+xx*scale,py+yy*scale,scale,scale)}))}
function ccSegGlyph(x,ch,px,py,color,scale){x.fillStyle=color;if(ch===':'){x.fillRect(px,py+2*scale,scale,scale);x.fillRect(px,py+6*scale,scale,scale);return}const m=SEG_MASK[ch]||0;if(m&1)x.fillRect(px+scale,py,3*scale,scale);if(m&2)x.fillRect(px+4*scale,py+scale,scale,3*scale);if(m&4)x.fillRect(px+4*scale,py+5*scale,scale,3*scale);if(m&8)x.fillRect(px+scale,py+8*scale,3*scale,scale);if(m&16)x.fillRect(px,py+5*scale,scale,3*scale);if(m&32)x.fillRect(px,py+scale,scale,3*scale);if(m&64)x.fillRect(px+scale,py+4*scale,3*scale,scale)}
function ccPixelText(x,text,px,py,color,scale=1,font=0){scale=clamp(scale,1,2);let dx=px<0?Math.floor((W-ccTextWidth(text,font,scale))/2):px;[...text].forEach(ch=>{font===1?ccSegGlyph(x,ch,dx,py,color,scale):ccBlockGlyph(x,ch,dx,py,color,scale);dx+=ccCharWidth(ch,font,scale)+scale})}
function ccFireColor(v){if(v<18)return null;if(v<70)return`rgb(${Math.round(40+(v-18)*110/51)},0,0)`;if(v<135)return`rgb(255,${Math.round((v-70)*72/64)},0)`;if(v<200)return`rgb(255,${Math.round(72+(v-135)*118/64)},0)`;if(v<238)return`rgb(255,220,${Math.round((v-200)*90/37)})`;return'rgb(255,255,190)'}
function ccHash(v){v=(v^(v>>>16))>>>0;v=Math.imul(v,0x7feb352d)>>>0;v=(v^(v>>>15))>>>0;v=Math.imul(v,0x846ca68b)>>>0;return(v^(v>>>16))>>>0}
function drawCcEffect(x,c,nowMs){if(!c.effectMode)return;const step=c.effectMode===1?55:85;if(!ccFxLast||nowMs-ccFxLast>=step){ccFxLast=nowMs;ccFxFrame++;if(c.effectMode===1){const h=20,intensity=clamp(c.effectIntensity,10,100);for(let xx=0;xx<W;xx++)ccFire[(h-1)*W+xx]=Math.random()*100<intensity?150+Math.floor(Math.random()*106):Math.floor(Math.random()*70);for(let yy=0;yy<h-1;yy++){const b=yy+1,b2=Math.min(yy+2,h-1);for(let xx=0;xx<W;xx++){const xl=xx?xx-1:W-1,xr=xx===W-1?0:xx+1,sum=ccFire[b*W+xl]+ccFire[b*W+xx]+ccFire[b*W+xr]+ccFire[b2*W+xx];ccFire[yy*W+xx]=Math.max(0,Math.floor(sum/4)-Math.floor(Math.random()*5))}}}}if(c.effectMode===1){for(let yy=0;yy<20;yy++)for(let xx=0;xx<W;xx++){const col=ccFireColor(ccFire[yy*W+xx]);if(col){x.fillStyle=col;x.fillRect(xx,44+yy,1,1)}}}else if(c.effectMode===2){const count=6+Math.floor(c.effectIntensity/5);for(let i=0;i<count;i++){const seed=ccHash(i*7919+ccSlot*131),xx=seed%W,yy=(seed>>>8)%46,phase=(ccFxFrame+(seed>>>16))%20;if(phase<2){x.fillStyle=phase===0?'#ffffff':'#82beff';x.fillRect(xx,yy,1,1);if(phase===0&&i%3===0){x.fillRect(xx-1,yy,1,1);x.fillRect(xx+1,yy,1,1);x.fillRect(xx,yy-1,1,1);x.fillRect(xx,yy+1,1,1)}}}}else if(c.effectMode===3){const count=8+Math.floor(c.effectIntensity/4);for(let i=0;i<count;i++){const seed=ccHash(i*3571+ccSlot*173),xx=seed%W,yy=(ccFxFrame*(2+(seed&1))+(seed>>>8))%72-6;x.fillStyle='#237dff';if(yy>=0&&yy<H)x.fillRect(xx,yy,1,1);x.fillStyle='#0a3782';if(yy-1>=0&&yy-1<H)x.fillRect(xx,yy-1,1,1);if(c.effectIntensity>60&&yy-2>=0&&yy-2<H)x.fillRect(xx,yy-2,1,1)}}}
const cfgIds=['TimeFormat','TimeSize','TimeFont','TimeX','TimeY','TimeColor','BlinkColon','ShowDate','DateFormat','DateX','DateY','DateColor','ShowWeekday','WeekdayX','WeekdayY','WeekdayColor','SpriteEnabled','SpriteFront','AnimMode','MotionMode','SpriteW','SpriteH','SpriteX','SpriteY','EndX','EndY','JumpHeight','FrameMs','DurationMs','FramePingPong','Transparent','EffectMode','EffectIntensity'];
function cfgForm(){return{timeFormat:+$('ccTimeFormat').value,timeSize:+$('ccTimeSize').value,timeFont:+$('ccTimeFont').value,timeX:+$('ccTimeX').value,timeY:+$('ccTimeY').value,timeColor:hexTo565($('ccTimeColor').value),blinkColon:$('ccBlinkColon').checked?1:0,showDate:$('ccShowDate').checked?1:0,dateFormat:+$('ccDateFormat').value,dateX:+$('ccDateX').value,dateY:+$('ccDateY').value,dateColor:hexTo565($('ccDateColor').value),showWeekday:$('ccShowWeekday').checked?1:0,weekdayX:+$('ccWeekdayX').value,weekdayY:+$('ccWeekdayY').value,weekdayColor:hexTo565($('ccWeekdayColor').value),spriteEnabled:$('ccSpriteEnabled').checked?1:0,spriteFront:$('ccSpriteFront').checked?1:0,animationMode:+$('ccAnimMode').value,motionMode:+$('ccMotionMode').value,spriteW:+$('ccSpriteW').value,spriteH:+$('ccSpriteH').value,spriteX:+$('ccSpriteX').value,spriteY:+$('ccSpriteY').value,endX:+$('ccEndX').value,endY:+$('ccEndY').value,jumpHeight:+$('ccJumpHeight').value,frameIntervalMs:+$('ccFrameMs').value,durationMs:+$('ccDurationMs').value,framePingPong:$('ccFramePingPong').checked?1:0,transparentColor:hexTo565($('ccTransparent').value),effectMode:+$('ccEffectMode').value,effectIntensity:+$('ccEffectIntensity').value,frameCount:ccCfg?.frameCount||0}}
function setCfgForm(c){$('ccTimeFormat').value=c.timeFormat;$('ccTimeSize').value=c.timeSize;$('ccTimeFont').value=c.timeFont??0;$('ccTimeX').value=c.timeX;$('ccTimeY').value=c.timeY;$('ccTimeColor').value=c565ToHex(c.timeColor);$('ccBlinkColon').checked=!!c.blinkColon;$('ccShowDate').checked=!!c.showDate;$('ccDateFormat').value=c.dateFormat;$('ccDateX').value=c.dateX;$('ccDateY').value=c.dateY;$('ccDateColor').value=c565ToHex(c.dateColor);$('ccShowWeekday').checked=!!c.showWeekday;$('ccWeekdayX').value=c.weekdayX;$('ccWeekdayY').value=c.weekdayY;$('ccWeekdayColor').value=c565ToHex(c.weekdayColor);$('ccSpriteEnabled').checked=!!c.spriteEnabled;$('ccSpriteFront').checked=!!c.spriteFront;$('ccAnimMode').value=c.animationMode;$('ccMotionMode').value=c.motionMode;$('ccSpriteW').value=c.spriteW;$('ccSpriteH').value=c.spriteH;$('ccSpriteX').value=c.spriteX;$('ccSpriteY').value=c.spriteY;$('ccEndX').value=c.endX;$('ccEndY').value=c.endY;$('ccJumpHeight').value=c.jumpHeight;$('ccFrameMs').value=c.frameIntervalMs;$('ccDurationMs').value=c.durationMs;$('ccFramePingPong').checked=!!c.framePingPong;$('ccTransparent').value=c565ToHex(c.transparentColor);$('ccEffectMode').value=c.effectMode??0;$('ccEffectIntensity').value=c.effectIntensity??65;$('ccFrameInfo').textContent=`精灵帧：${c.frameCount}/12`;resetCcEffect()}
function cfgBody(save,show){const c=cfgForm(),u=new URLSearchParams({slot:ccSlot,save:save?'1':'0',show:show?'1':'0'});Object.entries(c).forEach(([k,v])=>u.set(k,String(v)));return u}
async function applyCustom(save,show){const t=await fetchText('/api/custom/config',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:cfgBody(save,show)});say(t);ccCfg={...ccCfg,...cfgForm()};if(show)refreshStatus()}
async function loadCustomSlot(slot){ccSlot=slot;resetCcEffect();document.querySelectorAll('#ccSlots [data-slot]').forEach(b=>b.classList.toggle('active',+b.dataset.slot===slot));try{ccCfg=await(await fetch('/api/custom/config?slot='+slot+'&t='+Date.now())).json();setCfgForm(ccCfg);ccBg.fill(0);if(ccCfg.background){const r=await fetch('/api/custom/bg?slot='+slot+'&t='+Date.now());if(r.ok)ccBg=bytesTo565(new Uint8Array(await r.arrayBuffer()))}ccSprites=[];for(let i=0;i<ccCfg.frameCount;i++){const r=await fetch(`/api/custom/sprite?slot=${slot}&frame=${i}&t=${Date.now()}`);if(r.ok)ccSprites.push(bytesTo565(new Uint8Array(await r.arrayBuffer()),ccCfg.spriteW*ccCfg.spriteH))}ccPreviewStart=performance.now();say(`已读取自定义表盘 ${slot+1}`)}catch(e){say('读取表盘失败：'+e.message,true)}}
$('ccSlots').querySelectorAll('[data-slot]').forEach(b=>b.onclick=()=>loadCustomSlot(+b.dataset.slot));cfgIds.forEach(id=>{const e=$('cc'+id);if(e){e.addEventListener('input',()=>{ccCfg={...ccCfg,...cfgForm()}});e.addEventListener('change',()=>{ccCfg={...ccCfg,...cfgForm()}})}});
$('ccPreviewApply').onclick=()=>applyCustom(false,true).catch(e=>say(e.message,true));$('ccSave').onclick=()=>applyCustom(true,true).catch(e=>say(e.message,true));$('ccReload').onclick=()=>loadCustomSlot(ccSlot);
$('ccUploadBg').onclick=async()=>{const f=$('ccBgFile').files[0];if(!f)return say('请选择背景图片',true);try{const b=await imageTo565(f,$('ccBgFit').value);say(await uploadBlob('/api/custom/bg?slot='+ccSlot,rgb565Bytes(b),`cc${ccSlot}_bg.rgb`));await loadCustomSlot(ccSlot)}catch(e){say(e.message,true)}};
$('ccUseDrawing').onclick=async()=>{try{await uploadDrawingFrame(false);say(await fetchText('/api/custom/use-drawing?slot='+ccSlot,{method:'POST'}));await loadCustomSlot(ccSlot)}catch(e){say(e.message,true)}};
$('ccClearBg').onclick=async()=>{if(!confirm('清空当前自定义时钟背景？'))return;try{say(await fetchText('/api/custom/bg/clear?slot='+ccSlot,{method:'POST'}));loadCustomSlot(ccSlot)}catch(e){say(e.message,true)}};
$('ccClearSprites').onclick=async()=>{if(!confirm('删除当前表盘所有精灵帧？'))return;try{say(await fetchText('/api/custom/sprites/clear?slot='+ccSlot,{method:'POST'}));loadCustomSlot(ccSlot)}catch(e){say(e.message,true)}};
$('ccUploadSprites').onclick=async()=>{const fs=[...$('ccSpriteFiles').files];if(!fs.length)return say('请选择精灵帧图片',true);if(fs.length>12)return say('最多12帧',true);try{await applyCustom(false,false);await fetchText('/api/custom/sprites/clear?slot='+ccSlot,{method:'POST'});const w=clamp(+$('ccSpriteW').value||16,1,32),h=clamp(+$('ccSpriteH').value||16,1,32);for(let i=0;i<fs.length;i++){say(`上传精灵 ${i+1}/${fs.length}`);const b=await imageTo565(fs[i],'contain',w,h,true);await uploadBlob(`/api/custom/sprite/upload?slot=${ccSlot}&frame=${i}&w=${w}&h=${h}`,rgb565Bytes(b),`sp${i}.rgb`)}$('ccSpriteEnabled').checked=true;await applyCustom(true,false);await loadCustomSlot(ccSlot);say(`已保存 ${fs.length} 帧精灵动画`)}catch(e){say(e.message,true)}};
function drawClockPreview(){requestAnimationFrame(drawClockPreview);if(!ccCfg)return;const c=cfgForm(),off=document.createElement('canvas');off.width=W;off.height=H;const x=off.getContext('2d');x.imageSmoothingEnabled=false;x.putImageData(imageDataFrom565(ccBg),0,0);const perf=performance.now(),now=new Date(),elapsed=perf-ccPreviewStart,duration=Math.max(c.durationMs,c.frameIntervalMs*Math.max(1,c.frameCount)),continuous=c.animationMode===1;drawCcEffect(x,c,perf);let active=c.animationMode===0||continuous,phase=duration?((continuous?elapsed%duration:elapsed)/duration):0;if(c.animationMode>=2){const period=c.animationMode===2?1000:c.animationMode===3?60000:3600000,q=Date.now()%period;active=q<duration;phase=active?q/duration:0}let fi=0;if(c.frameCount&&active){let raw=Math.floor((phase*duration)/c.frameIntervalMs);if(c.framePingPong&&c.frameCount>1){const seq=c.frameCount*2-2,q=raw%seq;fi=q<c.frameCount?q:seq-q}else fi=raw%c.frameCount}let sx=c.spriteX,sy=c.spriteY,p=clamp(phase,0,1);if(c.motionMode===1)sx=Math.round(c.spriteX+(c.endX-c.spriteX)*p);else if(c.motionMode===2)sy=Math.round(c.spriteY+(c.endY-c.spriteY)*p);else if(c.motionMode===3){const q=p<=.5?p*2:(1-p)*2;sx=Math.round(c.spriteX+(c.endX-c.spriteX)*q);sy=Math.round(c.spriteY+(c.endY-c.spriteY)*q)}else if(c.motionMode===4){sx=Math.round(c.spriteX+(c.endX-c.spriteX)*p);sy=Math.round(c.spriteY+(c.endY-c.spriteY)*p-c.jumpHeight*4*p*(1-p))}function sprite(){if(!c.spriteEnabled||!ccSprites.length||!active)return;const sp=ccSprites[Math.min(fi,ccSprites.length-1)],im=new ImageData(c.spriteW,c.spriteH);for(let i=0;i<sp.length;i++){const v=sp[i],q=i*4;if(v===c.transparentColor){im.data[q+3]=0;continue}im.data[q]=((v>>11)&31)*255/31;im.data[q+1]=((v>>5)&63)*255/63;im.data[q+2]=(v&31)*255/31;im.data[q+3]=255}const sc=document.createElement('canvas');sc.width=c.spriteW;sc.height=c.spriteH;sc.getContext('2d').putImageData(im,0,0);x.drawImage(sc,Math.round(sx),Math.round(sy))}if(!c.spriteFront)sprite();let ts=c.timeFormat===1?String(now.getHours()).padStart(2,'0')+':'+String(now.getMinutes()).padStart(2,'0')+':'+String(now.getSeconds()).padStart(2,'0'):String(now.getHours()).padStart(2,'0')+(c.timeFormat===2?' ':':')+String(now.getMinutes()).padStart(2,'0');if(c.blinkColon&&now.getSeconds()%2)ts=ts.replaceAll(':',' ');ccPixelText(x,ts,c.timeX,c.timeY,c565ToHex(c.timeColor),c.timeFormat===1?1:c.timeSize,c.timeFont);if(c.showDate){const mm=String(now.getMonth()+1).padStart(2,'0'),dd=String(now.getDate()).padStart(2,'0'),ds=c.dateFormat===1?`${now.getFullYear()}-${mm}-${dd}`:c.dateFormat===2?`${mm}/${dd}`:`${mm}-${dd}`;ccPixelText(x,ds,c.dateX,c.dateY,c565ToHex(c.dateColor),1,0)}if(c.showWeekday)ccPixelText(x,['SUN','MON','TUE','WED','THU','FRI','SAT'][now.getDay()],c.weekdayX,c.weekdayY,c565ToHex(c.weekdayColor),1,0);if(c.spriteFront)sprite();ccCtx.imageSmoothingEnabled=false;ccCtx.clearRect(0,0,VIEW,VH);ccCtx.drawImage(off,0,0,VIEW,VH)}drawClockPreview();

// ---------- 动图 ----------
const AN_MAX=40,AN_MIN=2,AN_MAXFPS=15,AN_BYTES=16384;
let animFrames=null,animRot=0,animPreviewOn=false;
function animFrameCanvas(vf,fit){
  const sw=vf.displayWidth||vf.width,sh=vf.displayHeight||vf.height,t=document.createElement('canvas');
  if(animRot%180===0){t.width=sw;t.height=sh}else{t.width=sh;t.height=sw}
  const tx=t.getContext('2d');tx.save();
  if(animRot===90){tx.translate(t.width,0);tx.rotate(Math.PI/2)}
  else if(animRot===180){tx.translate(t.width,t.height);tx.rotate(Math.PI)}
  else if(animRot===270){tx.translate(0,t.height);tx.rotate(-Math.PI/2)}
  tx.drawImage(vf,0,0,sw,sh);tx.restore();
  const c=document.createElement('canvas');c.width=W;c.height=H;
  const x=c.getContext('2d');x.imageSmoothingEnabled=false;x.fillStyle='#000';x.fillRect(0,0,W,H);
  let dw=W,dh=H;
  if(fit!=='stretch'){const s=fit==='contain'?Math.min(W/t.width,H/t.height):Math.max(W/t.width,H/t.height);dw=t.width*s;dh=t.height*s}
  x.drawImage(t,(W-dw)/2,(H-dh)/2,dw,dh);
  return c}
function canvasTo565Bytes(c){const d=c.getContext('2d').getImageData(0,0,W,H).data,out=new Uint8Array(W*H*2);
  for(let i=0;i<W*H;i++){const v=((d[i*4]&248)<<8)|((d[i*4+1]&252)<<3)|(d[i*4+2]>>3);out[i*2]=v>>8;out[i*2+1]=v&255}
  return out}
// 纯 JS GIF 解码器：给不支持 ImageDecoder 的浏览器兜底（http 局域网地址属非安全上下文，Chrome 不暴露 WebCodecs）。
// 返回 {width,height,frames:[{canvas,delay}]}，canvas 为已合成好的整帧。
function decodeGifFallback(buf, makeCanvas) {
  const d = new Uint8Array(buf);
  let p = 0;
  const u8 = () => d[p++];
  const u16 = () => d[p++] | (d[p++] << 8);

  if (String.fromCharCode(d[0], d[1], d[2]) !== 'GIF') throw new Error('不是 GIF 文件');
  p = 6;
  const W = u16(), H = u16();
  const packed = u8();
  u8(); u8();
  let gct = null;
  if (packed & 0x80) {
    const n = 1 << ((packed & 0x07) + 1);
    gct = d.subarray(p, p + n * 3);
    p += n * 3;
  }

  const screen = new Uint8ClampedArray(W * H * 4);
  const frames = [];
  let gce = { delay: 0, transparent: -1, disposal: 0 };

  while (p < d.length) {
    const block = u8();
    if (block === 0x3b) break;
    if (block === 0x21) {
      const label = u8();
      if (label === 0xf9) {
        const size = u8();
        const flags = d[p];
        const delay = d[p + 1] | (d[p + 2] << 8);
        gce = {
          delay: delay * 10,
          transparent: flags & 1 ? d[p + 3] : -1,
          disposal: (flags >> 2) & 7,
        };
        p += size;
        p++;
      } else {
        while (d[p] !== 0) p += d[p] + 1;
        p++;
      }
      continue;
    }
    if (block !== 0x2c) throw new Error('GIF 数据块异常');

    const left = u16(), top = u16(), fw = u16(), fh = u16();
    const fpacked = u8();
    const interlaced = !!(fpacked & 0x40);
    let lct = gct;
    if (fpacked & 0x80) {
      const n = 1 << ((fpacked & 0x07) + 1);
      lct = d.subarray(p, p + n * 3);
      p += n * 3;
    }
    if (!lct) throw new Error('GIF 缺少调色板');

    const minCode = u8();
    const chunks = [];
    let total = 0;
    while (d[p] !== 0) {
      const n = d[p++];
      chunks.push(d.subarray(p, p + n));
      total += n;
      p += n;
    }
    p++;
    const data = new Uint8Array(total);
    let off = 0;
    for (const c of chunks) { data.set(c, off); off += c.length; }

    const indices = gifLzw(minCode, data, fw * fh);
    if (interlaced) gifDeinterlace(indices, fw, fh);

    for (let y = 0; y < fh; y++) {
      const sy = top + y;
      if (sy < 0 || sy >= H) continue;
      for (let x = 0; x < fw; x++) {
        const sx = left + x;
        if (sx < 0 || sx >= W) continue;
        const idx = indices[y * fw + x];
        if (idx === gce.transparent) continue;
        const o = (sy * W + sx) * 4;
        screen[o] = lct[idx * 3];
        screen[o + 1] = lct[idx * 3 + 1];
        screen[o + 2] = lct[idx * 3 + 2];
        screen[o + 3] = 255;
      }
    }

    const snap = makeCanvas(W, H);
    const sctx = snap.getContext('2d');
    const img = sctx.createImageData(W, H);
    img.data.set(screen);
    sctx.putImageData(img, 0, 0);
    frames.push({ canvas: snap, delay: gce.delay > 0 ? gce.delay : 100 });

    if (gce.disposal === 2) {
      for (let y = top; y < top + fh; y++) {
        if (y < 0 || y >= H) continue;
        for (let x = left; x < left + fw; x++) {
          if (x < 0 || x >= W) continue;
          const o = (y * W + x) * 4;
          screen[o] = screen[o + 1] = screen[o + 2] = screen[o + 3] = 0;
        }
      }
    }
    gce = { delay: 0, transparent: -1, disposal: 0 };
  }
  return { width: W, height: H, frames };
}

function gifDeinterlace(indices, fw, fh) {
  const out = new Uint8Array(indices.length);
  const offsets = [0, 4, 2, 1];
  const steps = [8, 8, 4, 2];
  let src = 0;
  for (let pass = 0; pass < 4; pass++) {
    for (let y = offsets[pass]; y < fh; y += steps[pass]) {
      out.set(indices.subarray(src, src + fw), y * fw);
      src += fw;
    }
  }
  indices.set(out);
}

function gifLzw(minCode, data, pixelCount) {
  const clear = 1 << minCode;
  const eoi = clear + 1;
  let codeSize = minCode + 1;
  let next = clear + 2;
  let dict = [];
  const reset = () => {
    dict = new Array(4096);
    for (let i = 0; i < clear; i++) dict[i] = [i];
    next = clear + 2;
    codeSize = minCode + 1;
  };
  reset();

  const out = new Uint8Array(pixelCount);
  let outPos = 0;
  let bitPos = 0;
  let prev = null;

  const readCode = () => {
    let code = 0;
    for (let i = 0; i < codeSize; i++) {
      const byte = data[bitPos >> 3];
      if (byte === undefined) return eoi;
      code |= ((byte >> (bitPos & 7)) & 1) << i;
      bitPos++;
    }
    return code;
  };

  while (outPos < pixelCount) {
    const code = readCode();
    if (code === eoi) break;
    if (code === clear) { reset(); prev = null; continue; }
    let entry;
    if (code < next && dict[code]) entry = dict[code];
    else if (prev) entry = prev.concat(prev[0]);
    else break;
    for (let i = 0; i < entry.length && outPos < pixelCount; i++) out[outPos++] = entry[i];
    if (prev && next < 4096) {
      dict[next++] = prev.concat(entry[0]);
      if (next === (1 << codeSize) && codeSize < 12) codeSize++;
    }
    prev = entry;
  }
  return out;
}

function parseAnim(){
  const f=$('animFile').files[0];
  if(!f)return say('请先选择 GIF 文件',true);
  say('正在解析 '+f.name+' …');
  return (async()=>{
    try{
      let total=0,frames=[],avgMs=100;
      const buf=await f.arrayBuffer();
      const fit=$('animFit').value;
      if(typeof ImageDecoder!=='undefined'){
        // WebCodecs 可用：GIF / 动态 WebP 都能拆
        const dec=new ImageDecoder({data:buf,type:f.type||'image/gif'});
        try{await dec.completed}catch(e){}
        const track=dec.tracks.selectedTrack;
        total=track&&track.frameCount?track.frameCount:0;
        if(!total||!isFinite(total))throw new Error('读不到帧数，可能不是动图');
        const step=Math.max(1,Math.ceil(total/AN_MAX));
        let durSum=0,durN=0;
        for(let i=0;i<total&&frames.length<AN_MAX;i+=step){
          const r=await dec.decode({frameIndex:i});
          const vf=r.image;
          frames.push(canvasTo565Bytes(animFrameCanvas(vf,fit)));
          if(vf.duration){durSum+=vf.duration;durN++}
          vf.close();
        }
        try{dec.close()}catch(e){}
        if(durN)avgMs=(durSum/durN)/1000;
      }else if(/gif/i.test(f.type||'')||/\.gif$/i.test(f.name||'')){
        // 非安全上下文（http://192.168.x.x）Chrome 不暴露 WebCodecs：用内置纯 JS 解码器
        const g=decodeGifFallback(buf,(w,h)=>{const c=document.createElement('canvas');c.width=w;c.height=h;return c});
        total=g.frames.length;
        if(!total)throw new Error('读不到帧');
        const step=Math.max(1,Math.ceil(total/AN_MAX));
        let dsum=0,dn=0;
        for(let i=0;i<total&&frames.length<AN_MAX;i+=step){
          frames.push(canvasTo565Bytes(animFrameCanvas(g.frames[i].canvas,fit)));
          dsum+=g.frames[i].delay||100;dn++;
        }
        if(dn)avgMs=dsum/dn;
      }else{
        throw new Error('当前地址是 http 局域网地址，浏览器不开放 WebCodecs，只能拆 GIF。动态 WebP 请用 https 地址打开');
      }
      if(!frames.length)throw new Error('没有取到帧');
      animFrames=frames;
      const suggest=clamp(Math.round(1000/avgMs),AN_MIN,AN_MAXFPS);
      $('animFps').value=suggest;
      $('animInfo').textContent=`${total} 帧 → 取 ${frames.length} 帧 · 建议 ${suggest}fps · ${Math.round((8+frames.length*AN_BYTES)/1024)}KB`;
      $('animUpload').disabled=false;
      startAnimPreview();
      say('解析完成，预览无误就点上传');
    }catch(e){animFrames=null;$('animUpload').disabled=true;say('解析失败：'+e.message,true)}
  })()}
function stopAnimPreview(){animPreviewOn=false}
function startAnimPreview(){
  stopAnimPreview();
  if(!animFrames||!animFrames.length)return;
  animPreviewOn=true;
  const cv=$('animPrev'),x=cv.getContext('2d');
  let i=0,last=0;
  const loop=ts=>{if(!animPreviewOn)return;const iv=1000/clamp(+$('animFps').value||10,AN_MIN,AN_MAXFPS);
    if(ts-last>=iv){last=ts;x.putImageData(imageDataFrom565(bytesTo565(animFrames[i%animFrames.length])),0,0);i++}
    requestAnimationFrame(loop)};
  requestAnimationFrame(loop)}
async function animUpload(){
  if(!animFrames||!animFrames.length){say('请先解析动图',true);return}
  let target=-1;
  try{
    const st=await(await fetch('/api/status?'+Date.now())).json();
    for(let i=0;i<3;i++)if(!st.anims[i].ok){target=i;break}
  }catch(e){}
  if(target<0){target=0;if(!confirm('3 个位置都满了，覆盖动图 1 吗？'))return}
  const fps=clamp(Math.round(+$('animFps').value||10),AN_MIN,AN_MAXFPS);
  const hdr=new Uint8Array(8);hdr[0]=65;hdr[1]=78;hdr[2]=1;hdr[3]=fps;hdr[4]=animFrames.length&255;hdr[5]=(animFrames.length>>8)&255;
  const kb=Math.round((8+animFrames.length*AN_BYTES)/1024);
  say(`正在上传 ${kb}KB（${animFrames.length} 帧），大动图要十几秒，别关页面…`);
  try{
    const blob=new Blob([hdr,...animFrames],{type:'application/octet-stream'});
    const t=await uploadBlob('/api/anim/upload?slot='+target,blob,`anim${target}.bin`);
    say(t+'，正在播放');
    await refreshAnimSlots();
    try{await fetchText('/api/anim/show?slot='+target,{method:'POST'})}catch(e){}
    refreshStatus();
  }catch(e){say(e.message,true)}}
async function playAnim(i){try{say(await fetchText('/api/anim/show?slot='+i,{method:'POST'}));refreshStatus()}catch(e){say(e.message,true)}}
async function deleteAnim(i){if(!confirm(`删除动图 ${i+1}？`))return;try{say(await fetchText('/api/anim/delete?slot='+i,{method:'POST'}));refreshAnimSlots()}catch(e){say(e.message,true)}}
async function refreshAnimSlots(){
  let st;try{st=await(await fetch('/api/status?'+Date.now())).json()}catch(e){return}
  const box=$('animSlots');if(!box)return;box.innerHTML='';
  for(let i=0;i<3;i++){
    const a=(st.anims&&st.anims[i])||{ok:false},d=document.createElement('div');
    d.className='slot';
    d.innerHTML=`<b>动图 ${i+1}</b><div>${a.ok?`${a.frames} 帧 · ${a.fps}fps · ${a.kb}KB`:'空闲'}</div>${a.ok?`<button class="good" data-show="${i}">播放</button><button class="danger" data-del="${i}">删除</button>`:''}`;
    box.appendChild(d);
    const s=d.querySelector('[data-show]');if(s)s.onclick=()=>playAnim(i);
    const dl=d.querySelector('[data-del]');if(dl)dl.onclick=()=>deleteAnim(i);
  }}
$('animParse').onclick=()=>parseAnim();
$('animRotate').onclick=()=>{animRot=(animRot+90)%360;say('已设为旋转 '+animRot+'°，重新点“解析动图”生效')};
$('animUpload').onclick=()=>animUpload();
$('animFps').addEventListener('change',()=>{if(animPreviewOn)startAnimPreview()});
$('animShow').onclick=async()=>{let st;try{st=await(await fetch('/api/status?'+Date.now())).json()}catch(e){return say(e.message,true)}
  for(let i=0;i<3;i++)if(st.anims[i].ok){playAnim(i);return}
  say('还没有动图，先上传一条',true)};

// ---------- TXT 小说 ----------
let novelText=null;
async function readNovelFile(file){
  const buf=await file.arrayBuffer();
  let text=null;
  try{text=new TextDecoder('utf-8',{fatal:true}).decode(buf)}
  catch(e){try{text=new TextDecoder('gbk').decode(buf)}catch(e2){text=new TextDecoder('utf-8').decode(buf)}}
  if(text.charCodeAt(0)===0xFEFF)text=text.slice(1);
  return text}
$('novelParse').onclick=async()=>{
  const f=$('novelFile').files[0];
  if(!f)return say('请先选择 txt 文件',true);
  try{
    say('正在读取 '+f.name+' …');
    novelText=await readNovelFile(f);
    const kb=(new TextEncoder().encode(novelText).length/1024);
    $('novelInfo').textContent=`${novelText.length} 字 · ${kb.toFixed(0)}KB · ${kb>2048?'超过 2MB，请分卷':'可以上传'}`;
    $('novelUpload').disabled=kb>2048;
    $('novelPreview').textContent=novelText.replace(/\r/g,'').slice(0,400)+'\n……';
    say('读取完成');
  }catch(e){novelText=null;$('novelUpload').disabled=true;say('读取失败：'+e.message,true)}};
$('novelUpload').onclick=async()=>{
  if(!novelText){say('请先读取 txt',true);return}
  const bytes=new TextEncoder().encode(novelText);
  say(`正在上传 ${(bytes.length/1024).toFixed(0)}KB，大文件要几十秒，别关页面…`);
  try{
    const t=await uploadBlob('/api/novel/upload',new Blob([bytes],{type:'text/plain'}),'novel.txt');
    say(t);
    await refreshNovelStatus();refreshStatus();
    try{await fetchText('/api/show?face=9',{method:'POST'})}catch(e){}
  }catch(e){say(e.message,true)}};
async function novelCtrl(q){
  try{say(await fetchText('/api/novel/ctrl?'+q,{method:'POST'}));refreshNovelStatus()}catch(e){say(e.message,true)}}
$('novelPlay').onclick=()=>novelCtrl('action=play');
$('novelPause').onclick=()=>novelCtrl('action=pause');
$('novelResetBtn').onclick=()=>{if(confirm('回到小说开头？'))novelCtrl('action=reset')};
$('novelSlow').onclick=async()=>{const s=await novelSpeedNow();novelCtrl('action=speed&v='+clamp(s-1,1,10))};
$('novelFast').onclick=async()=>{const s=await novelSpeedNow();novelCtrl('action=speed&v='+clamp(s+1,1,10))};
$('novelShow').onclick=async()=>{try{say(await fetchText('/api/show?face=9',{method:'POST'}));refreshStatus()}catch(e){say(e.message,true)}};
let novelCache={size:0,pos:0,speed:3,pause:false,ok:false};
async function novelSpeedNow(){try{const st=await(await fetch('/api/status?'+Date.now())).json();novelCache=st.novel||novelCache}catch(e){}return novelCache.speed}
async function refreshNovelStatus(){
  try{
    const st=await(await fetch('/api/status?'+Date.now())).json();
    const n=st.novel||{};novelCache=n;
    if(!n.ok){$('novelInfo').textContent='设备里还没有 txt';return}
    const pct=n.size?Math.round(n.pos*100/n.size):0;
    $('novelInfo').textContent=`${(n.size/1024).toFixed(0)}KB · 已读 ${pct}% · 速度 ${n.speed}/10 · ${n.pause?'已暂停':'播放中'}`;
  }catch(e){}
}

// ---------- 固件升级 ----------
let otaTimer=null,otaLatestVer='';
function otaSetMsg(t,bad){const e=$('otaMsg');e.textContent=t;e.style.color=bad?'#ff8a8a':''}
async function otaRefresh(){
  try{
    const j=await (await fetch('/api/ota?'+Date.now())).json();
    $('otaVer').textContent='当前 '+j.ver;
    $('otaFree').textContent='可用 '+(j.free/1024/1024).toFixed(1)+'MB';
    if(!$('otaBase').value)$('otaBase').value=j.base;
    otaLatestVer=j.latest||'';
    $('otaBar').style.width=(j.pct||0)+'%';
    otaSetMsg(j.msg||'就绪',j.state===4);
    $('otaPull').disabled=!(otaLatestVer&&otaLatestVer!==j.ver);
    if(j.state===2){if(!otaTimer)otaTimer=setInterval(otaRefresh,1200)}
    else if(otaTimer){clearInterval(otaTimer);otaTimer=null}
  }catch(e){}
}
$('otaSaveBase').onclick=async()=>{
  const b=$('otaBase').value.trim();
  if(!/^https?:\/\//.test(b))return say('地址要 http(s) 开头',true);
  try{await fetchText('/api/ota/base',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'base='+encodeURIComponent(b)});say('更新地址已保存');otaRefresh()}catch(e){say(e.message,true)}
};
$('otaCheck').onclick=async()=>{
  otaSetMsg('检查中…');
  try{
    const r=await fetchText('/api/ota/check');
    const j=JSON.parse(r);
    otaLatestVer=j.latest||'';
    $('otaPull').disabled=!(otaLatestVer&&otaLatestVer!==j.ver);
    otaSetMsg(j.msg,j.state===4);
    say(j.msg,!j.state);
  }catch(e){otaSetMsg(e.message,true)}
};
$('otaPull').onclick=async()=>{
  if(!confirm('开始下载并安装 '+otaLatestVer+' ？装完会自动重启。'))return;
  try{
    say(await fetchText('/api/ota/pull',{method:'POST'}));
    if(!otaTimer)otaTimer=setInterval(otaRefresh,1200);
  }catch(e){say(e.message,true)}
};
$('otaUpload').onclick=async()=>{
  const f=$('otaFile').files[0];
  if(!f)return say('先选一个 .bin 文件',true);
  if(!/\.bin$/i.test(f.name))return say('要 .bin 文件（IDE 导出的二进制）',true);
  if(!confirm('把 '+f.name+'（'+(f.size/1024/1024).toFixed(1)+'MB）写进设备？'))return;
  say('正在上传 '+f.name+'，别关页面…');
  try{
    const t=await uploadBlob('/api/ota/upload',f,'fw.bin');
    say(t);
    otaSetMsg(t,t.indexOf('OK')<0);
    if(!otaTimer)otaTimer=setInterval(otaRefresh,1200);
  }catch(e){say(e.message,true);otaSetMsg(e.message,true)}
};

async function refreshStatus(){try{const s=await(await fetch('/api/status?'+Date.now())).json();device.textContent=`模式 ${s.face}｜图片 ${s.count}/8｜存储 ${s.storage?'正常':'异常'}｜屏幕 ${s.sleep?'已息屏':'已亮屏'}｜动图 ${(s.anims||[]).filter(a=>a.ok).length}/3｜自定义表盘 ${s.customSlot+1}`;$('speed').value=(s.speed/1000).toFixed(1);ccSlot=s.customSlot??ccSlot}catch(e){device.textContent='状态读取失败'}}
async function refreshAll(){await Promise.all([refreshStatus(),refreshSlots()])}
loadDrawing();refreshAll().then(()=>loadCustomSlot(ccSlot));updateUndo();
</script>
</body></html>
)HTML";
