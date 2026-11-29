#!/usr/bin/env node
"use strict";

// Local host for the browser builds of SkExample and SkDesigner.
//   node server.js [port]
//   http://127.0.0.1:8080/SkExample
//   http://127.0.0.1:8080/SkDesigner
// This directory sits next to SkExample and SkDesigner. The module is
// wasm/bin/<App>.js. CSS and XML come from the application directory, icons
// from svg/, fonts from the macOS supplemental set (app.css asks for Arial).

const fs = require("node:fs");
const http = require("node:http");
const path = require("node:path");

const HOST = "0.0.0.0";
const PORT = 8080;
const HERE = __dirname;
const ROOT = path.resolve(HERE, "..");
const WASM = path.join(ROOT, "wasm", "bin");
const SHARED_SVG = path.join(ROOT, "svg");
const APPS = ["SkExample", "SkDesigner"];
const SYSTEM_FONTS = "/System/Library/Fonts/Supplemental";
const FAMILIES = ["Arial", "Times New Roman", "Courier New", "Georgia", "Verdana"];
const FACES = ["", " Bold", " Italic", " Bold Italic"];
const FONT_SUFFIXES = [".ttf", ".otf", ".ttc"];
const TYPES = {
    ".css": "text/css; charset=utf-8",
    ".html": "text/html; charset=utf-8",
    ".js": "text/javascript; charset=utf-8",
    ".json": "application/json; charset=utf-8",
    ".map": "application/json; charset=utf-8",
    ".otf": "font/otf",
    ".svg": "image/svg+xml",
    ".ttc": "font/collection",
    ".ttf": "font/ttf",
    ".wasm": "application/wasm",
    ".xml": "application/xml; charset=utf-8",
};

function appDir(app) {
    return path.join(ROOT, app);
}

function isFile(filePath) {
    try {
        return fs.statSync(filePath).isFile();
    } catch (error) {
        return false;
    }
}

function contentType(filePath) {
    return TYPES[path.extname(filePath).toLowerCase()] || "application/octet-stream";
}

function listFiles(directory, suffix) {
    let names;
    try {
        names = fs.readdirSync(directory);
    } catch (error) {
        return [];
    }
    return names
        .filter((name) => path.extname(name).toLowerCase() === suffix && isFile(path.join(directory, name)))
        .sort();
}

function fontFiles() {
    const files = Object.create(null);
    for (const family of FAMILIES) {
        for (const face of FACES) {
            for (const suffix of FONT_SUFFIXES) {
                const fontPath = path.join(SYSTEM_FONTS, family + face + suffix);
                if (isFile(fontPath)) {
                    files[path.basename(fontPath)] = fontPath;
                }
            }
        }
    }
    return files;
}

const FONTS = fontFiles();

function svgFile(app, name) {
    const shared = path.join(SHARED_SVG, name);
    if (isFile(shared)) {
        return shared;
    }
    const own = path.join(appDir(app), "svg", name);
    return isFile(own) ? own : null;
}

function svgNames(app) {
    const names = new Set(listFiles(SHARED_SVG, ".svg"));
    for (const name of listFiles(path.join(appDir(app), "svg"), ".svg")) {
        names.add(name);
    }
    return [...names].sort();
}

function safeName(name) {
    return name !== "" && !name.includes("/") && !name.includes("\\") && !name.includes("\0") && name !== "." && name !== "..";
}

function partsOf(url) {
    const raw = url || "/";
    const cut = raw.search(/[?#]/);
    const pathOnly = cut === -1 ? raw : raw.slice(0, cut);
    const parts = [];
    for (const part of pathOnly.split("/")) {
        if (part === "") {
            continue;
        }
        try {
            parts.push(decodeURIComponent(part));
        } catch (error) {
            return null;
        }
    }
    return parts;
}

function send(req, res, status, type, body) {
    const bytes = Buffer.isBuffer(body) ? body : Buffer.from(body);
    res.writeHead(status, {
        "Content-Type": type,
        "Content-Length": bytes.length,
        "Cache-Control": "no-store",
    });
    if (req.method === "HEAD") {
        res.end();
        return;
    }
    res.end(bytes);
}

function sendText(req, res, status, message) {
    send(req, res, status, "text/plain; charset=utf-8", message + "\n");
}

function sendJson(req, res, data) {
    send(req, res, 200, TYPES[".json"], JSON.stringify(data));
}

function sendFile(req, res, filePath) {
    if (!filePath || !isFile(filePath)) {
        sendText(req, res, 404, "Not found");
        return;
    }
    const size = fs.statSync(filePath).size;
    res.writeHead(200, {
        "Content-Type": contentType(filePath),
        "Content-Length": size,
        "Cache-Control": "no-store",
    });
    if (req.method === "HEAD") {
        res.end();
        return;
    }
    fs.createReadStream(filePath).pipe(res);
}

function chooser() {
    const links = APPS.map((app) => "<li><a href=\"/" + app + "\">" + app + "</a></li>").join("");
    return "<!DOCTYPE html><html lang=\"en\"><head><meta charset=\"utf-8\"><title>SkWidget</title>"
        + "<style>body{font:16px/1.5 Arial,sans-serif;margin:48px;background:#1A1A1A;color:#F4F7FB}"
        + "a{color:#98bff3}</style></head><body><h1>SkWidget</h1><ul>" + links + "</ul></body></html>";
}

function handle(req, res) {
    if (req.method !== "GET" && req.method !== "HEAD") {
        sendText(req, res, 405, "Method not allowed");
        return;
    }
    const parts = partsOf(req.url);
    if (!parts) {
        sendText(req, res, 400, "Bad request");
        return;
    }
    if (parts.length === 0) {
        send(req, res, 200, TYPES[".html"], chooser());
        return;
    }
    if (parts.length === 1 && parts[0] === "host.js") {
        sendFile(req, res, path.join(HERE, "host.js"));
        return;
    }
    const app = parts[0];
    if (!APPS.includes(app)) {
        sendText(req, res, 404, "Not found");
        return;
    }
    if (parts.length === 1) {
        sendFile(req, res, path.join(HERE, "index.html"));
        return;
    }
    if (parts.length === 2 && (parts[1] === app + ".js" || parts[1] === app + ".wasm" || parts[1] === app + ".wasm.map")) {
        sendFile(req, res, path.join(WASM, parts[1]));
        return;
    }
    if (parts[1] === "api" && parts.length === 3) {
        const kind = parts[2];
        if (kind === "css") {
            sendJson(req, res, { names: listFiles(path.join(appDir(app), "css"), ".css") });
            return;
        }
        if (kind === "xml") {
            sendJson(req, res, { names: listFiles(path.join(appDir(app), "xml"), ".xml") });
            return;
        }
        if (kind === "svg") {
            sendJson(req, res, { names: svgNames(app) });
            return;
        }
        if (kind === "font") {
            sendJson(req, res, { names: Object.keys(FONTS).sort() });
            return;
        }
    }
    if (parts.length === 3 && safeName(parts[2])) {
        const name = parts[2];
        if (parts[1] === "css") {
            sendFile(req, res, path.join(appDir(app), "css", name));
            return;
        }
        if (parts[1] === "xml") {
            sendFile(req, res, path.join(appDir(app), "xml", name));
            return;
        }
        if (parts[1] === "svg") {
            sendFile(req, res, svgFile(app, name));
            return;
        }
        if (parts[1] === "font") {
            sendFile(req, res, FONTS[name] || null);
            return;
        }
    }
    sendText(req, res, 404, "Not found");
}

function main() {
    const arg = process.argv[2];
    const port = arg && /^\d+$/.test(arg) ? Number(arg) : PORT;
    const server = http.createServer(handle);
    server.listen(port, HOST, () => {
        console.log("SkWidget  http://127.0.0.1:" + port + "/");
        for (const app of APPS) {
            const wasm = path.join(WASM, app + ".wasm");
            console.log(app + "  http://127.0.0.1:" + port + "/" + app + (isFile(wasm) ? "" : "  (missing " + wasm + ")"));
        }
        console.log("fonts    " + (Object.keys(FONTS).join(", ") || "(none)"));
    });
    const stop = () => server.close(() => process.exit(0));
    process.on("SIGINT", stop);
    process.on("SIGTERM", stop);
}

main();
