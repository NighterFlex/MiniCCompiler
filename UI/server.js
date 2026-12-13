const http = require('node:http');
const fs = require('node:fs/promises');
const path = require('node:path');
const { compile } = require('./compiler');

const port = Number(process.argv[2] || 8080);
const host = '127.0.0.1';
const maxSourceBytes = 32 * 1024;
const maxRequestBytes = 256 * 1024;
const allowedHosts = new Set([host + ':' + port, 'localhost:' + port]);
const pages = new Map([
    ['/', ['index.html', 'text/html']],
    ['/styles.css', ['styles.css', 'text/css']],
    ['/app.js', ['app.js', 'text/javascript']],
]);
const examples = [
    { name: 'intermediate.mc', label: 'Arithmetic' },
    { name: 'executable.mc', label: 'Loop and print' },
    { name: 'semantic-errors.mc', label: 'Semantic errors' },
];
let running = false;

function respond(res, status, type, body) {
    res.writeHead(status, {
        'Content-Type': type + '; charset=utf-8',
        'Cache-Control': 'no-store',
        'Content-Security-Policy': "default-src 'self'; frame-ancestors 'none'; base-uri 'none'",
        'X-Content-Type-Options': 'nosniff',
    });
    res.end(body);
}

function json(res, status, data) {
    respond(res, status, 'application/json', JSON.stringify(data));
}

function readBody(req) {
    return new Promise((resolve, reject) => {
        let bytes = 0;
        const chunks = [];
        req.on('data', chunk => {
            bytes += chunk.length;
            if (bytes > maxRequestBytes) {
                reject(new Error('The request is too large.'));
            } else {
                chunks.push(chunk);
            }
        });
        req.once('error', reject);
        req.once('end', () => resolve(Buffer.concat(chunks).toString('utf8')));
    });
}

async function serveCompile(req, res) {
    // Only this local page should ask the server to compile and run code.
    if (req.headers.origin && req.headers.origin !== 'http://' + req.headers.host) {
        return json(res, 403, { error: 'Open the MiniC playground to run a program.' });
    }
    if (req.headers['content-type']?.split(';')[0] !== 'application/json') {
        return json(res, 415, { error: 'The request must contain JSON.' });
    }

    let source;
    try {
        source = JSON.parse(await readBody(req))?.source;
    } catch (error) {
        return json(res, 400, { error: error.message === 'The request is too large.'
            ? error.message : 'The request could not be read.' });
    }
    if (typeof source !== 'string' || Buffer.byteLength(source) > maxSourceBytes) {
        return json(res, 400, { error: 'Provide a MiniC source file no larger than 32 KB.' });
    }
    if (running) {
        return json(res, 409, { error: 'A program is already running. Try again when it finishes.' });
    }

    // Limit the playground to one compiler run at a time.
    running = true;
    try {
        json(res, 200, await compile(source));
    } catch (error) {
        console.error(error.message);
        json(res, 500, { error: error.code === 'ENOENT'
            ? 'Could not start compiler.exe. Run .\\build.ps1 from the project folder first.'
            : 'The compiler could not be started. Check the terminal running the playground.' });
    } finally {
        running = false;
    }
}

const server = http.createServer(async (req, res) => {
    if (!allowedHosts.has(req.headers.host)) {
        return json(res, 403, { error: 'Use the local playground address.' });
    }

    try {
        const url = new URL(req.url, 'http://' + req.headers.host);
        if (req.method === 'POST' && url.pathname === '/api/compile') {
            return await serveCompile(req, res);
        }
        if (req.method === 'GET' && url.pathname === '/api/examples') {
            const samples = await Promise.all(examples.map(async sample => ({
                ...sample,
                source: await fs.readFile(path.join(__dirname, '..', 'examples', sample.name), 'utf8'),
            })));
            return json(res, 200, samples);
        }
        if (req.method === 'GET' && pages.has(url.pathname)) {
            const [filename, type] = pages.get(url.pathname);
            const contents = await fs.readFile(path.join(__dirname, 'public', filename));
            return respond(res, 200, type, contents);
        }
        return json(res, 404, { error: 'That page does not exist.' });
    } catch (error) {
        console.error(error.message);
        return json(res, 500, { error: 'The playground could not complete the request.' });
    }
});

server.on('error', error => {
    console.error(error.code === 'EADDRINUSE'
        ? 'That port is already in use. Try node .\\UI\\server.js 8081.'
        : error.message);
    process.exitCode = 1;
});

if (!Number.isInteger(port) || port < 1 || port > 65535) {
    console.error('Choose a port from 1 to 65535.');
    process.exitCode = 1;
} else {
    server.listen(port, host, () => console.log('MiniC playground is ready at http://' + host + ':' + port));
}
