// fix-html.cjs — Clean USB removal from saved PickettPLC page. One-pass.
const fs = require('fs');

const src = fs.readFileSync('client/index.html', 'utf8');
let html = src;

// Helper: count occurrences
function cnt(s, p) { return (s.match(new RegExp(p.replace(/[.*+?^${}()|[\]\\]/g,'\\$&'), 'g'))||[]).length; }

console.log('=== Starting HTML fix ===');
console.log(`Input size: ${(html.length/1024).toFixed(1)} KB`);
console.log();

// ── A. Remove USB button ──────────────────────────────────────────
{
  const lines = html.split('\n');
  const newLines = lines.filter(l => !(l.includes('data-hwmode="usb"') && l.includes('>USB</button>')));
  if (newLines.length !== lines.length) {
    html = newLines.join('\n');
    console.log('A. Removed USB button from UI bar');
  }
}

// ── B. Default mode variable ──────────────────────────────────────
if (html.includes("localStorage.getItem('plcHwMode') === 'wifi') ? 'wifi' : 'usb'")) {
  html = html.replace(
    "let hwMode          = (localStorage.getItem('plcHwMode') === 'wifi') ? 'wifi' : 'usb';",
    `let hwMode          = 'wifi';`
  );
  console.log('B. Default mode -> wifi-only');
}

// ── C. setHwMode function ─────────────────────────────────────────
{
  const si = html.indexOf('function setHwMode(mode) {');
  if (si >= 0) {
    // Find where this function ends: after setHWStatus('off', ...);\n}
    const ai = html.indexOf("setHWStatus('off'", si + 30);
    if (ai > 0) {
      // Find the closing of the ternary expression
      const q1 = html.lastIndexOf("?", si, ai); // ternary ? comes before ai
      const q2 = html.lastIndexOf("?", ai);     // second ?
      const ci = html.indexOf(":", ai);         // : separator
      if (ci > q2) {
        // Find the semicolon after the setHWStatus call
        const sc = html.indexOf(';', ai);
        // Function ends with }\n after that
        const fnEnd = html.indexOf('\n}', sc);
        if (fnEnd > 0) {
          const replacement = [
            'function setHwMode(mode) {',
            '  // WiFi-only — kept for backward compat',
            "  hwMode = 'wifi';",
            "  localStorage.setItem('plcHwMode', hwMode);",
            "  document.querySelectorAll('[data-hwmode]').forEach(b => b.setAttribute('aria-pressed', String(b.dataset.hwmode === hwMode)));",
            "  const f = document.getElementById('hw-wifi-fields');",
            '  if (f) f.hidden = false;',
            "  setHWStatus('off', 'SIMULATOR MODE \u00b7 enter ESP32 IP and press CONNECT');",
            '}'
          ].join('\n');
          html = html.substring(0, si) + replacement + '\n' + html.substring(fnEnd + 2);
          console.log('C. Simplified setHwMode');
        }
      }
    }
  }
}

// ── D. connectHW function ─────────────────────────────────────────
{
  const di = html.indexOf('function connectHW() {');
  if (di >= 0) {
    // Find the matching closing brace by brace-counting from here
    let depth = 0;
    let i = di;
    while (i < html.length) {
      if (html[i] === '{') depth++;
      else if (html[i] === '}') { depth--; if (depth === 0) break; }
      i++;
    }
    // i now points to the closing }, include it
    const fnEnd = i + 1;
    // Skip trailing whitespace/newlines
    let ws = fnEnd;
    while (ws < html.length && /\s/.test(html[ws])) ws++;
    const repl = [
      'function connectHW() {',
      '  clearTimeout(hwReconnectTimer);',
      '  connectWiFi();',
      '}'
    ].join('\n');
    html = html.substring(0, di) + repl + '\n\n' + html.substring(ws);
    console.log('D. Simplified connectHW');
  }
}

// ── E. connectUSB function ────────────────────────────────────────
{
  const fi = html.indexOf('async function connectUSB() {');
  if (fi >= 0) {
    let depth = 0;
    let started = false;
    let i = fi;
    while (i < html.length) {
      if (html[i] === '{') { if (!started) started = true; depth++; }
      else if (html[i] === '}') { depth--; if (started && depth <= 0) break; }
      i++;
    }
    let end = i + 1;
    while (end < html.length && /\s/.test(html[end])) end++;
    html = html.substring(0, fi) + '\n\n' + html.substring(end);
    console.log('E. Removed connectUSB function');
  }
}

// ── F. hwReadLoop function ────────────────────────────────────────
{
  const fi = html.indexOf('async function hwReadLoop() {');
  if (fi >= 0) {
    let depth = 0;
    let started = false;
    let i = fi;
    while (i < html.length) {
      if (html[i] === '{') { if (!started) started = true; depth++; }
      else if (html[i] === '}') { depth--; if (started && depth <= 0) break; }
      i++;
    }
    let end = i + 1;
    while (end < html.length && /\s/.test(html[end])) end++;
    html = html.substring(0, fi) + '\n\n' + html.substring(end);
    console.log('F. Removed hwReadLoop function');
  }
}

// ── G. Remove USB variables (each on its own line) ────────────────
html = html.replace(/let hwPort\s*=.*?\n?/, '');
html = html.replace(/let hwReader\s*=\s*null;\n?/, '');
html = html.replace(/let hwWriter\s*=\s*null;\n?/, '');
console.log('G. Removed USB variable declarations');

// ── H. Update JS messages ─────────────────────────────────────────
const updates = [
  [/No reply\. Is the PickettPLC firmware uploaded, at 115200 baud\? See the setup guide\./g, "No reply. Is the ESP32 powered on, connected to the same network, and running v3.0+ firmware?"],
  [/Can't reach the ESP32\. Check the IP, that USE_WIFI is 1, and that you're on the same network\./g, "Can't reach the ESP32. Check the IP address and that the ESP32 is on the same network."],
  [/SIMULATOR MODE \u00b7 plug the ESP32 in by USB, then CONNECT/g, 'SIMULATOR MODE \u00b7 enter ESP32 IP and press CONNECT'],
  [/Browsers block Wi\-Fi links from the secure website\. Use USB, or a saved copy of this page \(setup guide, step 4\)\./g, "Enter the ESP32's IP address below, then press CONNECT."],
];
for (const [re, rep] of updates) {
  html = html.replace(re, rep);
}
console.log('H. Updated error/status messages');

// ── I. Remove USB navigator check in connectUSB context ───────────
// This appears right at the start of connectUSB which we already removed
// But there may be orphaned references, ensure none remain
const serialCheck = `\n  if (!('serial' in navigator)) {\n    setHWStatus('error', 'USB needs Chrome or Edge on a computer. Phones and Safari/Firefox can't use Web Serial.');\n    return;\n  }\n`;
if (html.includes(serialCheck)) {
  html = html.replace(serialCheck, '');
  console.log('I. Removed Web Serial navigator check');
}

// ── J. hwSend - remove USB writer branch ──────────────────────────
const usbSend = "\n    if (hwMode === 'usb' && hwWriter) hwWriter.write(hwEncoder.encode(txt + '\\n')).catch(() => {});\n";
if (cnt(html, usbSend) > 0) {
  // Also remove the "else if" transition
  html = html.replace(/\n\s*if \(hwMode === 'usb' && hwWriter\) hwWriter\.write\(hwEncoder\.encode\(txt \+ '\\n'\)\)\.catch\(\(\) => \{\}\);\s*\n\s*else if \(hwSocket/g, '\n    if (hwSocket');
  console.log('J. Removed USB writer from hwSend');
}

// ── K. Remove USB disconnect listener ─────────────────────────────
{
  const marker = "// USB unplugged while connected";
  const mIdx = html.indexOf(marker);
  if (mIdx >= 0) {
    let depth = 0, started = false;
    let i = mIdx;
    // Find the }); pattern after this comment
    while (i < html.length) {
      if (html[i] === '(') { if (!started) started = true; depth++; }
      if (html[i] === ')') {
        depth--;
        if (started && depth === 0) {
          // Now find the );
          let j = i;
          while (j < html.length && html[j] !== ')') j++;
          j++;
          // Skip }; and whitespace
          while (j < html.length && html[j] !== '\n') j++;
          while (j < html.length && html[j] === '\n') j++;
          html = html.substring(0, mIdx) + '\n\n' + html.substring(j);
          console.log('K. Removed USB disconnect listener');
          break;
        }
      }
      i++;
    }
  }
}

// ── L. Update metadata & comments ─────────────────────────────────
html = html.replace(/Drives a real ESP32 over USB;/g, 'Drives a real ESP32 over Wi-Fi;');
html = html.replace(/v2\.1 — real ESP32 I\/O over USB \(Web Serial\) or Wi\-Fi \(WebSocket\)\./g, 'v3.0 — real ESP32 I/O over Wi-Fi (WebSocket) only.');
html = html.replace(/\/\/ Messages are one JSON object per line:/g, '// Single-line JSON objects per WebSocket frame:');
console.log('L. Updated metadata and comments');

// ── M. Update remaining HTML text (not in JS) ─────────────────────
html = html.replace(/<td>USB \/ WI-FI<\/td><td>How to reach the board\. USB works from the website; Wi\-Fi only works from a saved/g, '<td>WI-FI</td><td>Connect via WiFi after uploading v3.0 firmware');
html = html.replace(/In the ESP32 bar, leave <strong>USB<\/strong> selected and press <strong>\u26a1 CONNECT<\/strong>\./g, 'In the ESP32 bar, choose <strong>WI-FI</strong>, enter the ESP32 IP, and press <strong>\u26a1 CONNECT</strong>.');
html = html.replace(/<li><strong>Close the Serial Monitor<\/strong>(.*?)Only one program can use the USB port at a time\.<\/li>/gs, '');
console.log('M. Updated HTML documentation text');

// ── Write ─────────────────────────────────────────────────────────
fs.writeFileSync('client/index-modded.html', html, 'utf8');
console.log();
console.log(`Output: ${(html.length/1024).toFixed(1)} KB (was ${(src.length/1024).toFixed(1)} KB)`);
console.log(`Removed: ${src.length - html.length} bytes`);

// ── Verify ────────────────────────────────────────────────────────
console.log('\nVerification:');
const checks = [
  ['USB button', 'data-hwmode="usb" aria-pressed="false"'],
  ['connectUSB()', 'async function connectUSB'],
  ['hwReadLoop()', 'async function hwReadLoop'],
  ['let hwPort', 'let hwPort'],
  ['let hwReader', 'let hwReader'],
  ['let hwWriter', 'let hwWriter'],
  ['USB serial check', "'serial' in navigator"],
  ['USE_WIFI define', '#define USE_WIFI'],
];
for (const [label, pat] of checks) {
  const n = cnt(html, pat);
  console.log(`  ${n === 0 ? '\u2705' : n > 0 ? '\u26a0\uFE0F' : '?'} ${label}: ${n} ref(s)`);
}

// Count total USB mentions in entire file
const totalUsb = (html.match(/usb/gi) || []).length;
console.log(`\nTotal 'usb' mentions (case-insensitive): ${totalUsb} (expected ~50 from docs/firmware source embedded in page)`);
