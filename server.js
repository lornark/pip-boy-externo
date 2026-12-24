const http = require('node:http');
const fs = require('node:fs');
const path = require('node:path');

const PORT = Number(process.env.F4IC_PORT || 47831);
const HOST = process.env.F4IC_HOST || '127.0.0.1';
const ROOT = __dirname;
const allowedOrigins = new Set([
  `http://127.0.0.1:${PORT}`,
  `http://localhost:${PORT}`,
  'https://lornark.github.io'
]);
let snapshot = null;
let snapshotAt = null;
const clients = new Set();

function rejectUntrustedOrigin(req, res) {
  const origin = req.headers.origin;
  // In LAN mode, serve the page and its API from the same host. This lets an
  // older Android browser use the panel without cross-origin requests.
  if (!origin || allowedOrigins.has(origin) || origin === `http://${req.headers.host}`) return false;
  res.writeHead(403, { 'Cache-Control': 'no-store', 'Vary': 'Origin' });
  res.end('Origin not allowed');
  return true;
}

function corsHeaders(req) {
  const origin = req.headers.origin;
  return origin && allowedOrigins.has(origin)
    ? { 'Access-Control-Allow-Origin': origin, 'Access-Control-Allow-Private-Network': 'true', 'Vary': 'Origin' }
    : {};
}

function send(req, res, code, body, type = 'application/json; charset=utf-8') {
  res.writeHead(code, {
    ...corsHeaders(req),
    'Content-Type': type,
    'Cache-Control': 'no-store'
  });
  res.end(body);
}

function broadcast() {
  const payload = `data: ${JSON.stringify({ snapshot, snapshotAt })}\n\n`;
  for (const client of clients) client.write(payload);
}

const server = http.createServer((req, res) => {
  const url = new URL(req.url, `http://127.0.0.1:${PORT}`);
  if (rejectUntrustedOrigin(req, res)) return;
  if (req.method === 'OPTIONS') {
    const headers = {
      ...corsHeaders(req),
      'Access-Control-Allow-Methods': 'GET, POST, OPTIONS',
      'Access-Control-Allow-Headers': 'Content-Type'
    };
    if (req.headers['access-control-request-private-network'] === 'true') headers['Access-Control-Allow-Private-Network'] = 'true';
    res.writeHead(204, headers);
    return res.end();
  }
  if (req.method === 'GET' && url.pathname === '/api/state') {
    return send(req, res, 200, JSON.stringify({ snapshot, snapshotAt }));
  }
  if (req.method === 'GET' && url.pathname === '/api/events') {
    res.writeHead(200, {
      ...corsHeaders(req),
      'Content-Type': 'text/event-stream',
      'Cache-Control': 'no-cache',
      'Connection': 'keep-alive'
    });
    res.write(`data: ${JSON.stringify({ snapshot, snapshotAt })}\n\n`);
    clients.add(res);
    req.on('close', () => clients.delete(res));
    return;
  }
  if (req.method === 'POST' && url.pathname === '/api/snapshot') {
    let raw = '';
    req.on('data', chunk => { raw += chunk; if (raw.length > 1_000_000) req.destroy(); });
    req.on('end', () => {
      try {
        const parsed = JSON.parse(raw);
        if (!parsed || !Array.isArray(parsed.playerItems)) throw new Error('playerItems must be an array');
        if (parsed.containerItems !== null && parsed.containerItems !== undefined && !Array.isArray(parsed.containerItems)) throw new Error('containerItems must be an array or null');
        snapshot = parsed;
        snapshotAt = new Date().toISOString();
        broadcast();
        send(req, res, 200, JSON.stringify({ ok: true }));
      } catch (error) {
        send(req, res, 400, JSON.stringify({ ok: false, error: error.message }));
      }
    });
    return;
  }
  if (req.method === 'GET' && url.pathname === '/') {
    return send(req, res, 200, fs.readFileSync(path.join(ROOT, 'index.html'), 'utf8'), 'text/html; charset=utf-8');
  }
  send(req, res, 404, JSON.stringify({ error: 'Not found' }));
});

server.listen(PORT, HOST, () => {
  console.log(`Pip-Boy Externo: http://127.0.0.1:${PORT}`);
  if (HOST !== '127.0.0.1') {
    const os = require('node:os');
    for (const [name, addresses] of Object.entries(os.networkInterfaces())) {
      for (const address of addresses || []) {
        if (address.family === 'IPv4' && !address.internal) console.log(`Android (misma Wi-Fi): http://${address.address}:${PORT}`);
      }
    }
    console.log('Solo comparte este enlace con dispositivos de tu red Wi-Fi de confianza.');
  }
});

