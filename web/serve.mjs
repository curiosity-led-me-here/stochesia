import http from "node:http";
import { createReadStream } from "node:fs";
import { readFile, realpath, stat } from "node:fs/promises";
import { dirname, extname, join, resolve, sep } from "node:path";
import { fileURLToPath } from "node:url";

const site = dirname(fileURLToPath(import.meta.url));
const library = await realpath(join(process.argv[2] ?? resolve(site, ".."), "map_tile_library"));
const port = Number(process.env.STOCHESIA_PORT ?? 8040);
const bundle = process.env.STOCHESIA_WEB_BUNDLE;
const types = new Map([
    [".html", "text/html; charset=utf-8"], [".css", "text/css; charset=utf-8"],
    [".js", "text/javascript; charset=utf-8"], [".json", "application/json"],
    [".webp", "image/webp"], [".png", "image/png"], [".agbpal", "application/octet-stream"],
]);
const publicSiteFiles = new Set([
    "index.html", "style.css", "app.js", "stochesia-binary.js",
    "animation-view.js", "assets/river-basin.webp"
]);
const imagePaths = new Set();
const themes = new Map();
const catalogue = await readFile(join(library, "data/catalogue.tsv"), "utf8");
for (const line of catalogue.split(/\r?\n/).slice(1)) {
    const [theme, , classId, , subclass, orientation, , file] = line.split("\t");
    if (!file || !/^assets\/theme_[\w/-]+\.png$/.test(file)) continue;
    imagePaths.add(file);
    if (!themes.has(theme)) themes.set(theme, []);
    themes.get(theme).push([Number(classId), Number(subclass), Number(orientation), file]);
}

async function sendFile(response, base, relative) {
    const file = await realpath(resolve(base, relative));
    if (!file.startsWith(base + sep)) throw new Error("Path outside asset directory");
    const info = await stat(file);
    if (!info.isFile()) throw new Error("Asset is not a file");
    response.writeHead(200, {
        "Content-Type": types.get(extname(file)) ?? "application/octet-stream",
        "Content-Length": info.size,
        "X-Content-Type-Options": "nosniff",
    });
    createReadStream(file).on("error", () => response.destroy()).pipe(response);
}

const server = http.createServer(async (request, response) => {
    if (request.method !== "GET") {
        response.writeHead(405, { Allow: "GET" }).end();
        return;
    }
    try {
        const url = new URL(request.url, "http://localhost");
        const path = decodeURIComponent(url.pathname).slice(1) || "index.html";
        if (path === "runtime-assets/catalogue.json") {
            const theme = url.searchParams.get("theme");
            const payload = theme === null ? [...themes.keys()] : themes.get(theme);
            if (!payload) throw new Error("Unknown tileset");
            response.writeHead(200, {"Content-Type": "application/json"});
            response.end(JSON.stringify(payload));
            return;
        }
        if (path === "stochesia-binary.js" && bundle) {
            const artifact = await realpath(bundle);
            await sendFile(response, dirname(artifact), artifact);
            return;
        }
        if (publicSiteFiles.has(path)) {
            await sendFile(response, site, path);
            return;
        }
        if (path.startsWith("runtime-assets/")) {
            const asset = path.slice("runtime-assets/".length);
            const sprite = /^assets\/fe8\/graphics\/unit_icon\/(?:move|wait)\/[\w-]+\.png$/.test(asset);
            const item = /^assets\/fe8\/graphics\/item_icon\/[\w-]+\.png$/.test(asset);
            const palette = /^assets\/fe8\/graphics\/unit_icon\/palette\/unit_icon_pal_(player|enemy|npc|p4|after_action)\.agbpal$/.test(asset);
            if (sprite || item || palette || imagePaths.has(asset)) {
                await sendFile(response, library, asset);
                return;
            }
        }
        throw new Error("Unknown asset");
    } catch {
        if (!response.headersSent) response.writeHead(404, {"Content-Type": "text/plain"});
        response.end("File not found");
    }
});
server.listen(port, "127.0.0.1", () => {
    console.log("Stochesia animation playtest at http://127.0.0.1:" + server.address().port);
});
