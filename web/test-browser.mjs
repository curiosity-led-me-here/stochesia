import assert from "node:assert/strict";
import { spawn } from "node:child_process";
import { mkdtemp, readFile, writeFile } from "node:fs/promises";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { setTimeout as delay } from "node:timers/promises";

const exe = process.env.STOCHESIA_TEST_BROWSER ??
    "/Applications/Brave Browser.app/Contents/MacOS/Brave Browser";
const profile = await mkdtemp(join(tmpdir(), "stochesia-web-browser-"));
const browser = spawn(exe, [
    "--headless=new", "--remote-debugging-port=0", "--no-first-run",
    "--disable-background-networking", "--disable-extensions", "--no-default-browser-check",
    "--disable-sync", "--user-data-dir=" + profile, "about:blank"
], { stdio: ["ignore", "ignore", "ignore"] });

async function waitFor(get) {
    for (let i = 0; i < 160; i++) {
        const result = await get();
        if (result) return result;
        await delay(60);
    }
    throw new Error("Timed out while waiting for the browser.");
}

let ws;
try {
    const port = await waitFor(async () => {
        try { return (await readFile(join(profile, "DevToolsActivePort"), "utf8")).split("\n")[0]; }
        catch { return null; }
    });
    const tabs = await (await fetch("http://127.0.0.1:" + port + "/json/list")).json();
    ws = new WebSocket(tabs.find((tab) => tab.type === "page").webSocketDebuggerUrl);
    await new Promise((resolve, reject) => {
        ws.addEventListener("open", resolve, {once: true});
        ws.addEventListener("error", reject, {once: true});
    });
    let request = 0;
    const pending = new Map();
    const wasmScripts = new Set();
    ws.addEventListener("message", (event) => {
        const message = JSON.parse(event.data);
        if (!message.id) {
            if (message.method === "Debugger.scriptParsed" && message.params.scriptLanguage === "WebAssembly")
                wasmScripts.add(message.params.scriptId);
            if (message.method === "Runtime.consoleAPICalled" && message.params.type === "error")
                console.error(message.params.args.map(arg => arg.description ?? arg.value).join(" "));
            return;
        }
        const {resolve, reject} = pending.get(message.id);
        pending.delete(message.id);
        if (message.error) reject(new Error(JSON.stringify(message.error)));
        else resolve(message.result);
    });
    const send = (method, params = {}) => new Promise((resolve, reject) => {
        const id = ++request;
        pending.set(id, {resolve, reject});
        ws.send(JSON.stringify({id, method, params}));
    });
    async function js(expression) {
        const r = await send("Runtime.evaluate", {expression, returnByValue: true});
        if (r.exceptionDetails) throw new Error(JSON.stringify(r.exceptionDetails));
        return r.result.value;
    }
    async function click(selector) {
        const {x, y} = await js(
            "(() => {const r=document.querySelector(" + JSON.stringify(selector) +
            ").getBoundingClientRect();return {x:r.x+r.width/2,y:r.y+r.height/2};})()");
        await send("Input.dispatchMouseEvent", {type: "mousePressed", x, y, button: "left", clickCount: 1});
        await send("Input.dispatchMouseEvent", {type: "mouseReleased", x, y, button: "left", clickCount: 1});
    }
    async function screenshot(name) {
        if (!process.env.STOCHESIA_PREVIEW_DIR) return;
        const {data} = await send("Page.captureScreenshot", {format: "png"});
        await writeFile(join(process.env.STOCHESIA_PREVIEW_DIR, name), Buffer.from(data, "base64"));
    }

    await send("Emulation.setDeviceMetricsOverride", {width: 1440, height: 920, deviceScaleFactor: 1, mobile: false});
    await send("Runtime.enable");
    await send("Debugger.enable");
    await send("Page.navigate", {url: process.env.STOCHESIA_TEST_URL ?? "http://127.0.0.1:8040/"});
    await waitFor(() => js("Boolean(document.querySelector('#runtime[data-ready]'))"));
    assert.equal(await js("document.querySelector('#home img').naturalWidth"), 1600);
    await screenshot("stochesia-home.png");
    await click(".primary");
    await waitFor(() => js("document.querySelector('#board')?.hidden === false"));
    assert.equal(wasmScripts.size, 1);

    if (process.env.STOCHESIA_TEST_CONNECTED === "1") {
        assert.equal(await js("document.querySelectorAll('.tile').length"), 15);
        assert.equal(await js("animationView.report().poses[0].id"), 703);
        await click('.tile[data-x="3"][data-y="1"]');
        assert.equal(await js("document.getElementById('last-input').textContent"), "on_tile_pressed(3, 1)");
        await waitFor(() => js("animationView.report().poses.some(p => p.x % 1 !== 0)"));
        await waitFor(() => js("animationView.report().poses.some(p => p.id === 703 && p.x === 3 && p.y === 1)"));
        await js("engine.click(5, 1)");
        assert.equal(await js("document.getElementById('input-count').textContent"), "1 input received");
        assert.equal(await js("animationView.report().hp[0].hp"), 21);
        assert.equal(wasmScripts.size, 1);
        console.log("PASS  One WebAssembly instance delivered the click to a C++ game-owned renderer and animated its committed move");
    } else {
    assert.equal(await js("animationView.report().preview"), false);
    assert.equal(await js("animationView.report().poses.map(p => p.id).sort().join(',')"), "101,102,201,202");
    assert.equal(await js("animationView.report().poses.find(p => p.id === 101).x"), 2);

    assert.equal(await js("document.querySelectorAll('.tile').length"), 96);
    await click('.tile[data-x="11"][data-y="7"]');
    assert.equal(await js("document.getElementById('last-input').textContent"), "on_tile_pressed(11, 7)");
    await send("Input.dispatchKeyEvent", {type:"rawKeyDown", key:"ArrowUp", code:"ArrowUp", windowsVirtualKeyCode:38});
    await send("Input.dispatchKeyEvent", {type:"keyUp", key:"ArrowUp", code:"ArrowUp", windowsVirtualKeyCode:38});
    await send("Input.dispatchKeyEvent", {type:"rawKeyDown", key:"Enter", code:"Enter", windowsVirtualKeyCode:13});
    await send("Input.dispatchKeyEvent", {type:"keyUp", key:"Enter", code:"Enter", windowsVirtualKeyCode:13});
    assert.equal(await js("document.getElementById('last-input').textContent"), "on_tile_pressed(11, 6)");
    assert.equal(await js("document.getElementById('input-count').textContent"), "2 inputs received");
    await waitFor(() => js("Boolean(animationView) || document.querySelector('#animation-status')?.textContent?.includes('could not')"));
    assert.equal(await js("Boolean(animationView)"), true, await js("document.querySelector('#animation-status').textContent"));
    assert.equal(await js("document.querySelectorAll('#animation-choice option').length"), 20);

    const assetReport = await send("Runtime.evaluate", {
        expression: `(async () => {
          const sheets = [...new Set(animationView.assets())];
          const bad = [];
          for (let i = 0; i < sheets.length; i += 12) await Promise.all(sheets.slice(i,i+12).map(async name => {
            const response = await fetch(spriteAsset(name));
            if (!response.ok || response.headers.get('content-type') !== 'image/png') bad.push(name);
            else {
              try { (await createImageBitmap(await response.blob())).close(); }
              catch { bad.push(name); }
            }
          }));
          return {sheets: sheets.length, bad};
        })()`, awaitPromise: true, returnByValue: true
    });
    assert.ok(assetReport.result.value.sheets > 200);
    assert.deepEqual(assetReport.result.value.bad, []);
    console.log("PASS  Decoded " + assetReport.result.value.sheets + " existing unit sheets");

    const demos = await js(`(() => {
      const reports = [];
      const picker = document.querySelector('#animation-choice');
      const read = () => animationView.report();
      for (let i = 0; i < picker.options.length; i++) {
        picker.value = String(i);
        const before = read().completed;
        document.querySelector('#animation-play').click();
        const seen = [read()];
        let frames = 0;
        do {
          animationView.tick();
          drawBoard();
          seen.push(read());
        } while (read().running && ++frames < 900);
        const last = seen.at(-1);
        reports.push({
          name: picker.selectedOptions[0].text, completed: last.completed === before + 1,
          moving: seen.some(frame => frame.poses.some(p => p.x % 1 || p.y % 1)),
          stamp: seen.some(frame => frame.stamps > 0),
          faded: seen.some(frame => frame.poses.some(p => p.additive && p.opacity < 1)),
          flashed: seen.some(frame => frame.poses.some(p => p.white > 0)),
          shake: seen.some(frame => frame.shake !== 0),
          first: last.poses.find(p => p.id === 101) ?? null,
          second: last.poses.find(p => p.id === 201) ?? null,
          firstHp: last.hp.find(bar => bar.id === 101)?.hp,
          secondHp: last.hp.find(bar => bar.id === 201)?.hp,
          village: last.village
        });
      }
      picker.value = '18';
      document.querySelector('#animation-play').click();
      for(let i=0;i<12;i++) animationView.tick();
      drawBoard();
      return reports;
    })()`);
    assert.equal(demos.length, 20);
    const cases = Object.fromEntries(demos.map((d) => [d.name, d]));
    assert.ok(demos.every(d => d.completed), JSON.stringify(demos.filter(d => !d.completed)));
    assert.equal(cases.Move.first.y, 6);
    assert.ok(cases.Move.moving);
    assert.equal(cases.Hit.secondHp, 19);
    assert.ok(cases.Hit.flashed);
    assert.equal(cases.Critical.secondHp, 4);
    assert.ok(cases.Critical.shake);
    assert.ok(cases.Miss.stamp);
    assert.ok(cases['Death fade'].faded);
    assert.equal(cases['Death fade'].second, null);
    for (const name of ['Heal', 'Mend', 'Recover', 'Warp'])
      assert.ok(cases[name].stamp, name);
    assert.equal(cases.Heal.firstHp, 28);
    assert.equal(cases.Recover.firstHp, 30);
    assert.equal(cases.Warp.first.x, 8);
    assert.equal(cases.Rescue.first, null);
    assert.equal(cases.Drop.first.y, 4);
    assert.equal(cases.Transfer.first, null);
    assert.ok(cases['Reinforcement from edge'].moving);
    assert.ok(cases['Reinforcement from building'].moving);
    assert.equal(cases.Recruitment.second.scheme, 0);
    assert.equal(cases['Village destruction'].village, 16);
    assert.ok(cases['Full battle'].stamp && cases['Full battle'].faded);
    assert.equal(cases['Acted unit'].first.gray, 1);
    console.log("PASS  All 20 animation previews including receipt-only trade");
    const animatedPixels = await js(`(() => {
      const selection = document.getElementById('animation-choice');
      selection.value = '17';
      document.getElementById('animation-play').click();
      const pixels = () => Array.from(ctx.getImageData(3*size, size, size, size).data);
      const start = pixels();
      for (let i=0; i<8; i++) animationView.tick();
      drawBoard();
      const middle = pixels();
      for (let i=0; i<8; i++) animationView.tick();
      drawBoard();
      const end = pixels();
      return start.some((channel, i) => channel !== middle[i] && middle[i] !== end[i]);
    })()`);
    assert.equal(animatedPixels, true);
    assert.equal(await js(`(() => {
      const picker = document.getElementById('animation-unit');
      picker.selectedIndex = [...picker.options].findIndex((item) => item.text === 'Archer');
      if (picker.selectedIndex < 0) return false;
      picker.dispatchEvent(new Event('change'));
      return true;
    })()`), true);
    await waitFor(() => js("document.getElementById('animation-status').textContent === 'Archer ready'"));
    await js(`(() => {
      document.getElementById('animation-choice').value = '0';
      document.getElementById('animation-play').click();
    })()`);
    await waitFor(() => js("document.getElementById('animation-status').textContent === 'Move complete'"));
    assert.equal(await js("animationView.report().poses.find(p => p.id === 101).y"), 6);
    await js(`(() => {
      document.getElementById('animation-choice').value = '9';
      document.getElementById('animation-play').click();
      for (let i=0; i<53; i++) animationView.tick();
      drawBoard();
    })()`);
    console.log("PASS  Canvas terrain crossfade and live 60 Hz playback with a different sprite");
    await screenshot("stochesia-unified-preview.png");
    await js("document.getElementById('animation-return').click()");
    assert.equal(await js("animationView.report().preview"), false);
    assert.equal(await js("animationView.report().poses.length"), 4);
    assert.equal(await js("animationView.report().poses.find(p => p.id === 101).x"), 2);
    await click("#reset");
    assert.equal(await js("document.getElementById('last-input').textContent"), "No tile selected");

    await send("Emulation.setDeviceMetricsOverride", {width: 390, height: 844, deviceScaleFactor: 1, mobile: true});
    assert.equal(await js("document.documentElement.scrollWidth === innerWidth"), true);
    await click('.tile[data-x="0"][data-y="0"]');
    assert.equal(await js("document.getElementById('last-input').textContent"), "on_tile_pressed(0, 0)");
    assert.equal(await js("document.getElementById('input-count').textContent"), "1 input received");
    await screenshot("stochesia-mobile.png");
    await send("Input.dispatchKeyEvent", {type:"rawKeyDown", key:"Escape", code:"Escape", windowsVirtualKeyCode:27});
    await waitFor(() => js("document.querySelector('#home')?.hidden === false"));
    assert.equal(await js("document.documentElement.scrollWidth === innerWidth"), true);

    console.log("PASS  One runtime, game-state board, previews, click, keyboard, reset and mobile layout");
    }
} finally {
    ws?.close();
    browser.kill();
}
