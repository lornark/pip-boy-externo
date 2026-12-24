const { spawn } = require('node:child_process');
const path = require('node:path');

const url = 'http://127.0.0.1:47831';
const server = path.join(__dirname, 'server.js');

async function start() {
  let ready = false;
  try {
    const response = await fetch(`${url}/api/state`);
    ready = response.ok;
  } catch {}

  if (!ready) {
    const child = spawn(process.execPath, [server], {
      cwd: __dirname,
      detached: true,
      stdio: 'ignore',
      windowsHide: true
    });
    child.unref();
    for (let i = 0; i < 25; i++) {
      await new Promise(resolve => setTimeout(resolve, 200));
      try {
        const response = await fetch(`${url}/api/state`);
        if (response.ok) { ready = true; break; }
      } catch {}
    }
  }

  if (!ready) {
    console.error('No pude iniciar el panel local. Revisa que Node.js esté instalado.');
    process.exitCode = 1;
    return;
  }
  spawn('cmd.exe', ['/c', 'start', '', url], { detached: true, stdio: 'ignore', windowsHide: true }).unref();
}

start();

