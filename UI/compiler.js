const { spawn, execFile } = require('node:child_process');
const fs = require('node:fs/promises');
const os = require('node:os');
const path = require('node:path');

const compiler = path.join(__dirname, '..', 'compiler.exe');
const outputLimit = 256 * 1024;
const timeLimit = 15000;
const phaseKeys = {
    'Phase 1 - Lexical analysis': 'tokens',
    'Phase 2 - Syntax analysis': 'parse',
    'Phase 3 - Semantic analysis': 'symbols',
    'Phase 4 - Intermediate code generation': 'ir',
    'Phase 5 - Optimization': 'optimized',
    'Phase 6 - Target code generation': 'target',
};

// Keep program output separate even if a MiniC program prints a phase heading.
function splitOutput(stdout) {
    const text = stdout.replace(/\r\n/g, '\n');
    const marker = '\nProgram output\n';
    const index = text.indexOf(marker);
    const details = index === -1 ? text : text.slice(0, index);
    const sections = {};
    let current;

    for (const line of details.split('\n')) {
        if (Object.hasOwn(phaseKeys, line)) {
            current = phaseKeys[line];
            sections[current] = [];
        } else if (current && !/^(Generated C\+\+|Executable): /.test(line)) {
            sections[current].push(line);
        }
    }

    const phases = Object.fromEntries(
        Object.entries(sections).map(([key, lines]) => [key, lines.join('\n').trim()]),
    );
    return { phases, output: index === -1 ? null : text.slice(index + marker.length) };
}

// The CLI starts g++ and then the compiled program. Stop the whole tree if it hangs.
function runCompiler(folder) {
    return new Promise((resolve, reject) => {
        const child = spawn(compiler, ['input.mc', '--all'], {
            cwd: folder,
            windowsHide: true,
            stdio: ['ignore', 'pipe', 'pipe'],
        });
        const stdout = [];
        const stderr = [];
        let remaining = outputLimit;
        let stopped = '';

        function stop(message) {
            if (stopped || !child.pid) {
                return;
            }
            stopped = message;
            const taskkill = path.join(process.env.SystemRoot || 'C:\\Windows', 'System32', 'taskkill.exe');
            execFile(taskkill, ['/pid', String(child.pid), '/t', '/f'], { windowsHide: true }, error => {
                if (error && child.exitCode === null) {
                    child.kill();
                }
            });
        }

        function collect(chunk, stream) {
            if (stopped) {
                return;
            }
            stream.push(chunk.subarray(0, remaining));
            remaining -= chunk.length;
            if (remaining <= 0) {
                stop('The compiler or program produced too much output.');
            }
        }

        const timer = setTimeout(() => stop('The run exceeded 15 seconds.'), timeLimit);
        child.stdout.on('data', chunk => collect(chunk, stdout));
        child.stderr.on('data', chunk => collect(chunk, stderr));
        child.once('error', error => {
            clearTimeout(timer);
            reject(error);
        });
        child.once('close', exitCode => {
            clearTimeout(timer);
            const diagnostics = Buffer.concat(stderr).toString('utf8').trim();
            resolve({
                ok: exitCode === 0 && !stopped,
                exitCode,
                diagnostics: [diagnostics, stopped].filter(Boolean).join('\n'),
                ...splitOutput(Buffer.concat(stdout).toString('utf8')),
            });
        });
    });
}

async function compile(source) {
    // Each run gets its own folder, including the executable the CLI writes there.
    const root = path.resolve(os.tmpdir());
    const folder = await fs.mkdtemp(path.join(root, 'minic-ui-'));
    try {
        await fs.writeFile(path.join(folder, 'input.mc'), source, 'utf8');
        return await runCompiler(folder);
    } finally {
        if (path.dirname(path.resolve(folder)) === root && path.basename(folder).startsWith('minic-ui-')) {
            await fs.rm(folder, { recursive: true, force: true, maxRetries: 3 }).catch(error => {
                console.error('Could not clean up a MiniC run:', error.message);
            });
        }
    }
}

module.exports = { compile };
