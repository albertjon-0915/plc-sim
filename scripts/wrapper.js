/**
 * PickettPLC Wrapper Server — Local WiFi PLC Interface
 * 
 * Serves the PickettPLC client page over HTTP so you can connect your
 * ESP32 board via browser WebSocket without any external web server.
 * 
 * Usage:
 *   node scripts/wrapper.js              # starts on port 8080
 *   node scripts/wrapper.js 3000         # custom port
 *   npx @oven/node scripts/wrapper.js    # if node not installed globally
 *
 * This script:
 *   - Starts an HTTP server serving ./index.html + ./client/assets/*
 *   - Auto-opens your default browser
 *   - Stops cleanly with Ctrl+C or closing the terminal
 */

const http = require('http');
const fs = require('fs');
const path = require('path');
const { execSync } = require('child_process');

// ── Config ────────────────────────────────────────────────────────────
const PORT = parseInt(process.argv[2]) || 8080;
const ROOT_DIR = __dirname + '/..';          // project root (where index.html lives)
const ASSETS_DIR = path.join(ROOT_DIR, 'client', '_files', 'assets');

// Allowed MIME types
const MIME_TYPES = {
  '.html': 'text/html; charset=utf-8',
  '.css':  'text/css; charset=utf-8',
  '.js':   'application/javascript; charset=utf-8',
  '.png':  'image/png',
  '.jpg':  'image/jpeg',
  '.gif':  'image/gif',
  '.svg':  'image/svg+xml',
  '.ico':  'image/x-icon',
  '.json': 'application/json',
  '.txt':  'text/plain; charset=utf-8',
};

// ── Serve static file ────────────────────────────────────────────────
function sendFile(res, filePath, urlPath) {
  try {
    const data = fs.readFileSync(filePath);
    const ext = path.extname(filePath).toLowerCase();
    const contentType = MIME_TYPES[ext] || 'application/octet-stream';

    res.writeHead(200, {
      'Content-Type': contentType,
      'Content-Length': data.length,
      'Access-Control-Allow-Origin': '*',  // allow WebSocket cross-origin
      'Cache-Control': 'no-cache',
    });
    res.end(data);
  } catch (err) {
    console.error(`Error serving ${urlPath}: ${err.message}`);
    res.writeHead(500, { 'Content-Type': 'text/plain' });
    res.end('Internal Server Error');
  }
}

// ── Request handler ──────────────────────────────────────────────────
const server = http.createServer((req, res) => {
  // Decode URL path
  let urlPath;
  try {
    urlPath = decodeURIComponent(new URL(req.url, `http://localhost:${PORT}`).pathname);
  } catch (e) {
    urlPath = req.url;
  }

  // Normalize: strip trailing slash, remove query string
  urlPath = urlPath.split('?')[0].replace(/\/$/, '') || '/';

  // Default route → serve index.html
  if (urlPath === '/' || urlPath === '') {
    const indexPath = path.join(ROOT_DIR, 'index.html');
    if (fs.existsSync(indexPath)) {
      return sendFile(res, indexPath, urlPath);
    }
    // Fallback: serve from index.html in current dir
    const fallback = path.join(__dirname, 'index.html');
    if (fs.existsSync(fallback)) {
      return sendFile(res, fallback, urlPath);
    }
    // Nothing found — return index prompt
    res.writeHead(200, { 'Content-Type': 'text/html' });
    res.end(`<!DOCTYPE html><html><head><title>PickettPLC</title></head><body>
      <h1>PickettPLC ESP32 Bridge</h1>
      <p>Open in browser: <a href="http://localhost:${PORT}">http://localhost:${PORT}</a></p>
    </body></html>`);
    return;
  }

  // If path starts with _files, serve from assets dir
  if (urlPath.startsWith('/_files')) {
    // Map /_files/xxx -> client/_files/xxx
    const assetPath = path.join(ROOT_DIR, urlPath);
    
    // Security: prevent directory traversal
    const normalized = path.normalize(assetPath);
    if (!normalized.startsWith(path.join(ROOT_DIR, '_files'))) {
      res.writeHead(403); res.end('Forbidden');
      return;
    }

    if (fs.existsSync(normalized) && fs.statSync(normalized).isFile()) {
      return sendFile(res, normalized, urlPath);
    }
    res.writeHead(404); res.end('Not Found');
    return;
  }

  // Any other path: treat as request for index.html (SPA-style fallback)
  const indexPath = path.join(ROOT_DIR, 'index.html');
  if (fs.existsSync(indexPath)) {
    return sendFile(res, indexPath, urlPath);
  }

  res.writeHead(404); res.end('Not Found');
});

// ── Start ────────────────────────────────────────────────────────────
server.listen(PORT, () => {
  const localIP = require('os').networkInterfaces()
    ? Object.values(require('os').networkInterfaces()).flat()
        .find(n => n && n.family === 'IPv4' && !n.internal)?.address
    : '127.0.0.1';

  console.log('');
  console.log('╔══════════════════════════════════════════╗');
  console.log('║  \u{1F52C} PickettPLC ESP32 I/O Bridge        ║');
  console.log('╚══════════════════════════════════════════╝');
  console.log(``);
  console.log(`  Serving:  ${ROOT_DIR.replace(/\\/g, '/')}`);
  console.log(`  Assets:   client/_files/assets/`);
  console.log('');
  console.log(`  Browser:  http://localhost:${PORT}`);
  if (localIP !== '127.0.0.1') {
    console.log(`  Network:  http://${localIP}:${PORT}`);
    console.log(`           (access from other devices on same WiFi)`);
  }
  console.log('');
  console.log(`  Press Ctrl+C to stop`);
  console.log('');

  // Auto-open browser
  try {
    const target = `http://localhost:${PORT}`;
    let cmd;
    if (process.platform === 'win32') {
      execSync(`start "" "${target}"`, { stdio: 'ignore' });
    } else if (process.platform === 'darwin') {
      execSync(`open "${target}"`, { stdio: 'ignore' });
    } else {
      execSync(`xdg-open "${target}"`, { stdio: 'ignore' });
    }
  } catch (e) {
    console.log(`  Could not auto-open browser. Open manually:`);
    console.log(`    http://localhost:${PORT}`);
  }
});

// ── Graceful shutdown ────────────────────────────────────────────────
function shutdown() {
  console.log('\n\n  \u{1F6D1} Shutting down...\n');
  server.close(() => process.exit(0));
  setTimeout(() => process.exit(0), 3000);
}

process.on('SIGINT', shutdown);
process.on('SIGTERM', shutdown);
