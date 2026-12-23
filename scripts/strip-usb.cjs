// strip-usb.cjs — Remove all USB/Web Serial code from saved PickettPLC page
const fs = require('fs');
const path = require('path');

const baseDir = __dirname;
const inputPath = path.join(baseDir, '..', 'client', 'index.html');
const outputPath = path.join(baseDir, '..', 'client', 'index-modded.html');

let html = fs.readFileSync(inputPath, 'utf8');

// ── 1. Remove USB button from UI bar ──
html = html.replace(/       <button type="button" data-hwmode="usb"[^>]*>USB<\/button>\n?/, '');

// ── 2. Default mode is always WiFi ──
html = html.replace(
  "let hwMode          = (localStorage.getItem('plcHwMode') === 'wifi') ? 'wifi' : 'usb';",
  `let hwMode          = 'wifi';`
);

// ── 3. Simplify setHwMode function ──
html = html.replace(
  /function setHwMode\(mode\) \{[\s\S]*?setHWStatus\([^;]+;\n?\}/,
  `function setHwMode(mode) {\n  // WiFi-only\n  hwMode = 'wifi';\n  localStorage.setItem('plcHwMode', hwMode);\n  document.querySelectorAll('[data-hwmode]').forEach(b => b.setAttribute('aria-pressed', String(b.dataset.hwmode === hwMode)));\n  const f = document.getElementById('hw-wifi-fields');\n  if (f) f.hidden = false;\n  setHWStatus('off', 'SIMULATOR MODE · enter ESP32 IP and press CONNECT');\n}`
);

// ── 4. connectHW — only WiFi now ──
html = html.replace(
  /function connectHW\(\) \{[\s\S]*?if \(hwMode === ['"]usb['"]\) [\s\S]*?else connectWiFi\(\);[\s\S]*?\}\n?/,
  `function connectHW() {\n  clearTimeout(hwReconnectTimer);\n  connectWiFi();\n}`
);

// ── 5. Remove connectUSB function entirely ──
const usbFn = 'async function connectUSB() {';
const usbIdx = html.indexOf(usbFn);
if (usbIdx >= 0) {
  // Find matching closing brace by counting braces
  let depth = 0;
  let end = usbIdx + usbFn.length;
  while (end < html.length) {
    if (html[end] === '{') depth++;
    if (html[end] === '}') { depth--; if (depth <= 0) break; }
    end++;
  }
  // Skip past the closing brace and any following blank lines
  while (html[end] === '\n') end++;
  html = html.substring(0, usbIdx) + html.substring(end);
}

// ── 6. Remove hwReadLoop function entirely ──
const rlFn = 'async function hwReadLoop() {';
const rlIdx = html.indexOf(rlFn);
if (rlIdx >= 0) {
  let depth = 0;
  let end = rlIdx + rlFn.length;
  while (end < html.length) {
    if (html[end] === '{') depth++;
    if (html[end] === '}') { depth--; if (depth <= 0) break; }
    end++;
  }
  while (html[end] === '\n') end++;
  html = html.substring(0, rlIdx) + html.substring(end);
}

// ── 7. Remove USB variable declarations ──
html = html.replace(/   let hwPort          = null;\s*\/\/ USB\n?/, '');
html = html.replace(/   let hwReader        = null;\n?/, '');
html = html.replace(/   let hwWriter        = null;\n?/, '');

// ── 8. Update error/status messages ──
const replacements = [
  ["No reply\\. Is the PickettPLC firmware uploaded, at 115200 baud\\? See the setup guide\\.", "No reply. Is the ESP32 powered on, connected to the same network, and running v3.0+ firmware?"],
  ["Can't reach the ESP32\\. Check the IP, that USE_WIFI is 1, and that you're on the same network\\.", "Can't reach the ESP32. Check the IP address and that the ESP32 is on the same network."],
  ["SIMULATOR MODE \\· plug the ESP32 in by USB, then CONNECT", "SIMULATOR MODE · enter ESP32 IP and press CONNECT"],
  [/Browsers block Wi-Fi links from the secure website\\. Use USB, or a saved copy of this page \\(setup guide, step 4\\)\./g, "Enter the ESP32's IP address below, then press CONNECT."],
  ['Drives a real ESP32 over USB;', 'Drives a real ESP32 over Wi-Fi;'],
];
for (const [old, nw] of replacements) {
  const re = old instanceof RegExp ? old : new RegExp(old.replace(/[.*+?^${}()|[\]\\]/g, '\\$&'), 'g');
  html = html.replace(re, nw);
}

// ── 9. Update hwSend — remove USB writer branch ──
html = html.replace(
  /\n    if \(hwMode === 'usb' && hwWriter\) hwWriter\.write\(hwEncoder\.encode\(txt \+ '\\n'\)\)\.catch\(\(\) => \{\}\);\n\s*else if \(hwSocket/g,
  '\n    if (hwSocket'
);

// ── 10. Remove USB disconnect listener ──
const disIdx = html.indexOf("// USB unplugged while connected");
if (disIdx >= 0) {
  let end = disIdx;
  let depth = 0;
  let started = false;
  for (let i = disIdx; i < html.length; i++) {
    if (html[i] === '(') { if (!started) started = true; depth++; }
    if (html[i] === ')') depth--;
    if (depth === 0 && started) { end = i + 1; break; }
  }
  // Also need the }); part
  while (end < html.length && html[end] !== ';') end++;
  end++;
  while (html[end] === '\n') end++;
  html = html.substring(0, disIdx) + html.substring(end);
}

// ── 11. Update comments and metadata ──
html = html.replace(
  /v2\.1 — real ESP32 I\/O over USB \(Web Serial\) or Wi\-Fi \(WebSocket\)\./g,
  'v3.0 — real ESP32 I/O over Wi-Fi (WebSocket) only.'
);
html = html.replace(
  /\/\/ Messages are one JSON object per line:/g,
  '// Single-line JSON objects per WebSocket frame:'
);

// Write output
fs.writeFileSync(outputPath, html, 'utf8');
console.log(`Done: ${(html.length / 1024).toFixed(1)} KB -> client/index-modded.html`);
