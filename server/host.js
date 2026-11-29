// Loads SkExample or SkDesigner into the canvas. The first URL segment is the
// application. CSS, XML and fonts are copied into the module file system under
// /<App>. Shared icons go to /svg, which is what the wasm build opens.

const CANVAS_ID = "skui";
const APPLE = /Mac|iPhone|iPad/.test(navigator.platform);
const SHORTCUTS = new Set(["s", "o"]);

const canvas = document.getElementById(CANVAS_ID);
const status = document.getElementById("status");
const loading = document.getElementById("loading");

const appName = location.pathname.split("/").filter(Boolean)[0];
const base = "/" + appName;
const root = "/" + appName;

let Module = null;
let started = false;
let appliedRatio = 0;

function setStatus(text) {
    if (status) {
        status.textContent = text;
    }
}

function ratio() {
    return window.devicePixelRatio || 1;
}

function fitCanvas() {
    const scale = ratio();
    const cssWidth = Math.max(1, Math.round(canvas.clientWidth));
    const cssHeight = Math.max(1, Math.round(canvas.clientHeight));
    const pixelWidth = Math.max(1, Math.round(cssWidth * scale));
    const pixelHeight = Math.max(1, Math.round(cssHeight * scale));
    if (canvas.width !== pixelWidth || canvas.height !== pixelHeight) {
        canvas.width = pixelWidth;
        canvas.height = pixelHeight;
    }
    if (started) {
        if (scale !== appliedRatio) {
            appliedRatio = scale;
            Module._SkUI_Zoom(scale);
        }
        Module._SkUI_Resize(pixelWidth, pixelHeight);
    }
    return { cssWidth, cssHeight, pixelWidth, pixelHeight, scale };
}

async function fetchJson(url) {
    const response = await fetch(url);
    if (!response.ok) {
        throw new Error(response.status + " " + url);
    }
    return response.json();
}

async function fetchBytes(url) {
    const response = await fetch(url);
    if (!response.ok) {
        throw new Error(response.status + " " + url);
    }
    return new Uint8Array(await response.arrayBuffer());
}

async function writeTree(route, directory) {
    const FS = Module.FS;
    FS.mkdirTree(directory);
    const catalog = await fetchJson(base + "/api/" + route);
    await Promise.all(catalog.names.map(async (name) => {
        const bytes = await fetchBytes(base + "/" + route + "/" + encodeURIComponent(name));
        FS.writeFile(directory + "/" + name, bytes);
    }));
    return catalog.names.length;
}

function modifiers(event) {
    const command = APPLE ? event.metaKey : (event.ctrlKey || event.metaKey);
    const control = APPLE ? event.ctrlKey : false;
    return (event.shiftKey ? 1 : 0) | (control ? 2 : 0) | (event.altKey ? 4 : 0) | (command ? 8 : 0);
}

function pointOf(event) {
    const rect = canvas.getBoundingClientRect();
    const scale = ratio();
    return {
        x: Math.round((event.clientX - rect.left) * scale),
        y: Math.round((event.clientY - rect.top) * scale),
    };
}

function sendMouse(state, event) {
    if (!started) {
        return;
    }
    const point = pointOf(event);
    Module._SkUI_Mouse(state, point.x, point.y, event.buttons, modifiers(event));
}

function installEvents() {
    canvas.addEventListener("pointerdown", (event) => {
        canvas.focus();
        try {
            canvas.setPointerCapture(event.pointerId);
        } catch (error) {
            // A synthetic event has no pointer to capture.
        }
        if (event.button === 0) {
            sendMouse(0, event);
        }
        event.preventDefault();
    });
    canvas.addEventListener("pointermove", (event) => sendMouse(2, event));
    canvas.addEventListener("pointerup", (event) => {
        if (event.button === 0) {
            sendMouse(1, event);
        }
    });
    canvas.addEventListener("contextmenu", (event) => event.preventDefault());
    canvas.addEventListener("wheel", (event) => {
        event.preventDefault();
        if (!started) {
            return;
        }
        const point = pointOf(event);
        let deltaX = event.deltaX;
        let deltaY = event.deltaY;
        let pixels = 1;
        if (event.deltaMode === 1) {
            pixels = 0;
        } else if (event.deltaMode === 2) {
            deltaX *= canvas.clientWidth;
            deltaY *= canvas.clientHeight;
        }
        if (pixels) {
            deltaX *= ratio();
            deltaY *= ratio();
        }
        Module._SkUI_Wheel(deltaX, deltaY, point.x, point.y, pixels, modifiers(event));
    }, { passive: false });
    canvas.addEventListener("keydown", (event) => {
        if (!started || event.isComposing) {
            return;
        }
        const mods = modifiers(event);
        const handled = Module.ccall("SkUI_Key", "number", ["string", "number", "number"], [event.key, 0, mods]);
        if (!event.ctrlKey && !event.metaKey && [...event.key].length === 1) {
            Module._SkUI_Char(event.key.codePointAt(0), mods);
            event.preventDefault();
            return;
        }
        const command = APPLE ? event.metaKey : (event.ctrlKey || event.metaKey);
        if (command && SHORTCUTS.has(event.key.toLowerCase())) {
            Module._SkUI_Char(event.key.toLowerCase().codePointAt(0), mods);
            event.preventDefault();
            return;
        }
        if (handled || (!event.ctrlKey && !event.metaKey)) {
            event.preventDefault();
        }
    });
    canvas.addEventListener("keyup", (event) => {
        if (!started) {
            return;
        }
        Module.ccall("SkUI_Key", "number", ["string", "number", "number"], [event.key, 1, modifiers(event)]);
    });
    window.addEventListener("resize", fitCanvas);
    if (window.ResizeObserver) {
        new ResizeObserver(fitCanvas).observe(canvas);
    }
}

async function main() {
    if (appName !== "SkExample" && appName !== "SkDesigner") {
        throw new Error("Open /SkExample or /SkDesigner");
    }
    document.title = appName;
    setStatus("Downloading " + appName + "…");
    const create = (await import(base + "/" + appName + ".js")).default;
    Module = await create({
        canvas,
        print: (text) => console.log(text),
        printErr: (text) => console.error(text),
    });
    setStatus("Downloading files…");
    const files = await writeTree("css", root + "/css")
        + await writeTree("xml", root + "/xml")
        + await writeTree("svg", "/svg")
        + await writeTree("font", root + "/font");
    const size = fitCanvas();
    const ok = Module.ccall("SkUI_Start", "number", ["string", "string", "number", "number", "number"],
        ["#" + CANVAS_ID, root + "/font", size.pixelWidth, size.pixelHeight, size.scale]);
    if (!ok) {
        throw new Error("SkUI_Start failed (WebGL?)");
    }
    started = true;
    appliedRatio = size.scale;
    installEvents();
    canvas.focus();
    setStatus(appName + "  ·  " + files + " files");
    if (loading) {
        loading.hidden = true;
    }
}

main().catch((error) => {
    console.error(error);
    setStatus(String(error));
});
