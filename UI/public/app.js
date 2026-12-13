const byId = id => document.getElementById(id);
const editor = byId('source');
const exampleSelect = byId('examples');
const openFile = byId('open-file');
const fileInput = byId('source-file');
const runButton = byId('run');
const status = byId('status');
const details = byId('phase-content');
const output = byId('output');
const diagnostics = byId('diagnostics');
const jump = byId('jump-to-error');
const tabs = [...document.querySelectorAll('[role="tab"]')];
const encoder = new TextEncoder();
const maxSourceBytes = 32 * 1024;

let examples = [];
let activePhase = 'tokens';
let result = null;
let busy = false;
let errorPosition = null;

function setStatus(message, state = '') {
    status.textContent = message;
    status.dataset.state = state;
}

function setBusy(value) {
    busy = value;
    runButton.disabled = value;
    openFile.disabled = value;
    exampleSelect.disabled = value || examples.length === 0;
    editor.readOnly = value;
    byId('run-label').textContent = value ? 'Compiling…' : 'Compile & run';
}

function element(tag, text, className) {
    const node = document.createElement(tag);
    if (text !== undefined) node.textContent = text;
    if (className) node.className = className;
    return node;
}

function updateNumbers() {
    const numbers = byId('line-numbers');
    numbers.textContent = editor.value.split('\n').map((_, index) => index + 1).join('\n');
    numbers.scrollTop = editor.scrollTop;
}

function setSource(name, source) {
    byId('filename').textContent = name;
    editor.value = source;
    editor.scrollTop = 0;
    updateNumbers();
    resetResults();
}

function resetResults() {
    result = null;
    errorPosition = null;
    setStatus('Ready to compile');
    showResults();
}

// Turn the CLI token rows into a table. Keep the identifier list underneath.
function renderTokens(text) {
    const [tokens, identifiers] = text.split('\nIdentifier table (lexical)\n');
    const rows = tokens.split('\n').slice(1).map(line => line.match(/^\s*(\d+)\s+(\d+)\s+(\S+)\s+(.*)$/))
        .filter(Boolean);
    if (rows.length === 0) {
        details.append(element('pre', text));
        return;
    }

    const wrapper = element('div', undefined, 'table-wrap');
    const table = document.createElement('table');
    const head = table.createTHead().insertRow();
    for (const heading of ['Line:column', 'Token', 'Lexeme']) {
        const cell = element('th', heading);
        cell.scope = 'col';
        head.append(cell);
    }
    const body = table.createTBody();
    for (const [, line, column, token, lexeme] of rows) {
        const row = body.insertRow();
        for (const value of [line + ':' + column, token, lexeme]) {
            row.insertCell().textContent = value;
        }
    }
    wrapper.append(table);
    details.append(wrapper);
    if (identifiers) {
        details.append(element('h3', 'Identifiers', 'identifier-heading'), element('pre', identifiers));
    }
}

function showPhase() {
    const selected = tabs.find(tab => tab.dataset.phase === activePhase);
    for (const tab of tabs) {
        const isActive = tab === selected;
        tab.setAttribute('aria-selected', String(isActive));
        tab.tabIndex = isActive ? 0 : -1;
    }
    details.setAttribute('aria-labelledby', selected.id);
    details.replaceChildren();
    details.scrollTop = 0;

    const text = result?.phases?.[activePhase];
    if (!text) {
        details.append(element('p', result
            ? 'The compiler did not reach this phase.'
            : 'Run a program to see its compiler phases here.', 'empty'));
    } else if (activePhase === 'tokens') {
        renderTokens(text);
    } else if (activePhase === 'optimized') {
        // The original instructions are still available from the same compiler run.
        const comparison = element('div', undefined, 'comparison');
        for (const [heading, code] of [['Before optimization', result.phases.ir], ['After optimization', text]]) {
            const column = document.createElement('div');
            const rows = code.replace(/^\(operation, first input, second input, result\)\n/, '');
            column.append(element('h3', heading), element('pre', rows));
            comparison.append(column);
        }
        details.append(element('p', 'Each row shows the operation, two inputs, and the result.', 'quadruple-key'),
            comparison);
    } else {
        details.append(element('pre', text));
    }
}

function showResults() {
    showPhase();
    const text = result?.output;
    output.classList.toggle('empty', !text);
    output.textContent = text || (result
        ? (text === null ? 'The program did not run.' : 'The program printed nothing.')
        : 'Output will appear here.');

    const message = result?.diagnostics || '';
    const location = message.match(/\binput\.mc:(\d+):(\d+):/);
    errorPosition = location ? [Number(location[1]), Number(location[2])] : null;
    diagnostics.hidden = !message;
    jump.hidden = !errorPosition;
    byId('error-text').textContent = message.replace(/\binput\.mc(?=:)/g, () => byId('filename').textContent);
}

async function run() {
    if (busy) return;
    if (encoder.encode(editor.value).length > maxSourceBytes) {
        showError('Please use a MiniC source file no larger than 32 KB.');
        return;
    }

    setBusy(true);
    setStatus('Compiling…', 'busy');
    try {
        const response = await fetch('/api/compile', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({ source: editor.value }),
        });
        const data = await response.json();
        if (!response.ok) throw new Error(data.error);
        result = data;

        if (!result.ok && !result.diagnostics) {
            result.diagnostics = 'The compiler stopped without an error message.';
        }
        const failedPhase = result.diagnostics.match(/: (lexical|syntax|semantic) error:/)?.[1];
        if (failedPhase) {
            activePhase = { lexical: 'tokens', syntax: 'parse', semantic: 'symbols' }[failedPhase];
        }
        setStatus(result.ok ? 'Finished' : (result.output === null ? 'Compile failed' : 'Run failed'),
            result.ok ? 'success' : 'error');
        showResults();
    } catch (error) {
        showError(error.message || 'The playground could not reach the compiler.');
    } finally {
        setBusy(false);
    }
}

function showError(message) {
    result = { phases: {}, output: null, diagnostics: message };
    setStatus('Check the diagnostics', 'error');
    showResults();
}

function selectPhase(tab) {
    activePhase = tab.dataset.phase;
    showPhase();
}

// Let keyboard users move between phases with the arrow keys.
for (const tab of tabs) {
    tab.addEventListener('click', () => selectPhase(tab));
    tab.addEventListener('keydown', event => {
        const index = tabs.indexOf(tab);
        let next;
        if (event.key === 'ArrowRight') next = (index + 1) % tabs.length;
        if (event.key === 'ArrowLeft') next = (index + tabs.length - 1) % tabs.length;
        if (event.key === 'Home') next = 0;
        if (event.key === 'End') next = tabs.length - 1;
        if (next === undefined) return;
        event.preventDefault();
        selectPhase(tabs[next]);
        tabs[next].focus();
    });
}

editor.addEventListener('input', () => {
    updateNumbers();
    if (result) resetResults();
});
editor.addEventListener('scroll', () => { byId('line-numbers').scrollTop = editor.scrollTop; });
runButton.addEventListener('click', run);
document.addEventListener('keydown', event => {
    if ((event.ctrlKey || event.metaKey) && event.key === 'Enter') {
        event.preventDefault();
        run();
    }
});

exampleSelect.addEventListener('change', () => {
    const sample = examples.find(example => example.name === exampleSelect.value);
    if (sample) setSource(sample.name, sample.source);
    exampleSelect.value = '';
});

openFile.addEventListener('click', () => fileInput.click());
fileInput.addEventListener('change', async () => {
    const file = fileInput.files[0];
    fileInput.value = '';
    if (!file) return;
    if (file.size > maxSourceBytes) {
        showError('Please choose an .mc file no larger than 32 KB.');
        return;
    }
    try {
        setSource(file.name, await file.text());
    } catch {
        showError('This file could not be opened.');
    }
});

jump.addEventListener('click', () => {
    if (!errorPosition) return;
    const [line, column] = errorPosition;
    const lines = editor.value.split('\n');
    if (line > lines.length) return;
    const start = lines.slice(0, line - 1).reduce((total, text) => total + text.length + 1, 0);
    let offset = 0;
    let bytes = 1;
    // The scanner counts bytes, while the editor counts text characters.
    for (const character of lines[line - 1]) {
        if (bytes >= column) break;
        bytes += encoder.encode(character).length;
        offset += character.length;
    }
    editor.focus();
    editor.setSelectionRange(start + offset, start + offset);
    editor.scrollTop = (line - 1) * parseFloat(getComputedStyle(editor).lineHeight);
    byId('line-numbers').scrollTop = editor.scrollTop;
});

async function loadExamples() {
    setBusy(true);
    let loaded = false;
    try {
        const response = await fetch('/api/examples');
        if (!response.ok) throw new Error('The examples could not be loaded.');
        examples = await response.json();
        for (const sample of examples) {
            const option = element('option', sample.label);
            option.value = sample.name;
            exampleSelect.append(option);
        }
        setSource(examples[0].name, examples[0].source);
        loaded = true;
    } catch {
        showError('The examples could not be loaded. You can still open an .mc file or type your own program.');
    } finally {
        setBusy(false);
    }
    if (loaded) run();
}

loadExamples();
