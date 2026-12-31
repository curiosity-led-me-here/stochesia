"use strict";

const animationNames = [
  "Move", "Hit", "Critical", "Miss", "Wait", "Death fade",
  "Heal", "Mend", "Recover", "Warp", "Rescue", "Drop", "Transfer",
  "Trade", "Reinforcement from edge", "Reinforcement from building",
  "Recruitment", "Village destruction", "Full battle", "Acted unit"
];

const runtimeAsset = (path) => "runtime-assets/" + path.split("/").map(encodeURIComponent).join("/");
const spriteAsset = (path) => runtimeAsset("assets/fe8/" + path);

function loadImage(url) {
  const image = new Image();
  image.src = url;
  return image.decode().then(() => image);
}

async function loadPalette(name) {
  const url = spriteAsset("graphics/unit_icon/palette/unit_icon_pal_" + name + ".agbpal");
  const response = await fetch(url);
  if (!response.ok) throw new Error("Missing palette: " + name);
  const bytes = new DataView(await response.arrayBuffer());
  if (bytes.byteLength !== 32) throw new Error("Invalid palette: " + name);
  return Array.from({length: 16}, (_, i) => {
    const color = bytes.getUint16(i * 2, true);
    return [0, 5, 10].map((shift) => {
      const value = (color >> shift) & 31;
      return (value << 3) | (value >> 2);
    });
  });
}

function scratch(width, height) {
  const canvas = document.createElement("canvas");
  canvas.width = width;
  canvas.height = height;
  return canvas;
}

function indexedSheet(image, source) {
  const canvas = scratch(image.width, image.height);
  const ctx = canvas.getContext("2d", {willReadFrequently: true});
  ctx.drawImage(image, 0, 0);
  const {data} = ctx.getImageData(0, 0, image.width, image.height);
  const indices = new Uint8Array(image.width * image.height);
  for (let p = 0; p < indices.length; p++) {
    const o = p * 4;
    if (data[o + 3] === 0) continue;
    let best = Infinity;
    for (let i = 0; i < source.length; i++) {
      const [r,g,b] = source[i];
      const distance = (r-data[o])**2 + (g-data[o+1])**2 + (b-data[o+2])**2;
      if (distance < best) {
        best = distance;
        indices[p] = i;
      }
    }
  }
  return {width: image.width, height: image.height, indices};
}

function coloredSheet(sheet, palette, gray, white) {
  const canvas = scratch(sheet.width, sheet.height);
  const ctx = canvas.getContext("2d");
  const out = ctx.createImageData(sheet.width, sheet.height);
  for (let i = 0; i < sheet.indices.length; i++) {
    const index = sheet.indices[i];
    if (index === 0) continue;
    const color = palette[index];
    const shade = gray ? Math.round(.299 * color[0] + .587 * color[1] + .114 * color[2]) : 0;
    for (let c = 0; c < 3; c++) {
      const base = gray ? shade : color[c];
      out.data[i * 4 + c] = base + (255 - base) * white;
    }
    out.data[i * 4 + 3] = 255;
  }
  ctx.putImageData(out, 0, 0);
  return canvas;
}

async function loadTerrainPreview() {
  const terrainClasses = [1, 2, 14, 15, 17, 3, 38];
  const requests = [19, 4].map(async (theme) => {
    const r = await fetch("runtime-assets/catalogue.json?theme=" + theme);
    return r.ok ? r.json() : [];
  });
  const records = (await Promise.all(requests)).flat();
  const entries = terrainClasses.map((id) => records.find(([c]) => c === id));
  if (entries.some((entry) => !entry)) throw new Error("Sample terrain catalogue is incomplete.");
  return Promise.all(entries.map((entry) => loadImage(runtimeAsset(entry[3]))));
}

async function bootAnimationView(ctx, tileSize, requestDraw, gameSink) {
  const status = document.querySelector("#animation-status");
  const play = document.querySelector("#animation-play");
  const picker = document.querySelector("#animation-choice");
  const unitPicker = document.querySelector("#animation-unit");
  const back = document.querySelector("#animation-return");
  const entries = new Map();
  const sprites = new Map();
  const colors = new Map();
  let palettes, terrainImages, module;
  let running = false;
  let preview = false;
  let completed = 0;
  let frameReport = {poses: [], hp: [], stamps: 0, shake: 0};

  function paletteFor(scheme, rgb) {
    if (scheme < palettes.length) return palettes[scheme];
    const team = [(rgb >>> 16) & 255, (rgb >>> 8) & 255, rgb & 255];
    return palettes[0].map((color, i) =>
      [1,2,3,7,8,9,10,11].includes(i)
        ? team.map((value) => Math.round(value * Math.max(...color) / 255)) : color);
  }

  function queueSheet(id, idle) {
    const pair = entries.get(id);
    const path = idle ? pair.wait : pair.move;
    if (!path) return null;
    const key = id + ":" + idle;
    if (!sprites.has(key)) {
      const record = {sheet: null, promise: null};
      record.promise = loadImage(spriteAsset(path)).then((image) => {
        record.sheet = indexedSheet(image, palettes[0]);
      });
      sprites.set(key, record);
    }
    return sprites.get(key);
  }

  const sink = {
    ...gameSink,
    sheet(id, key, move, wait) {
      entries.set(id, {key, move, wait});
    },
    pose(id, visual, scheme, rgb, x, y, cell, flip, idle, white, opacity, gray, additive) {
      frameReport.poses.push({id, visual, scheme, x, y, cell, white, opacity, gray, additive});
      const idleArt = idle >= 0 && Boolean(entries.get(visual)?.wait);
      const record = queueSheet(visual, idleArt);
      if (!record) return;
      if (!record.sheet) {
        record.promise.catch((error) => { status.textContent = error.message; });
        return;
      }
      const quantized = Math.round(white * 16);
      const key = [visual, idleArt, scheme, rgb, !!gray && !quantized, quantized].join(":");
      if (!colors.has(key)) {
        if (colors.size >= 160) colors.delete(colors.keys().next().value);
        colors.set(key, coloredSheet(record.sheet, paletteFor(scheme, rgb), gray && !quantized, quantized / 16));
      }
      const image = colors.get(key);
      const w = idleArt ? image.width : 32;
      const h = idleArt ? image.height / 3 : 32;
      const sourceY = (idleArt ? idle : cell) * h;
      if (sourceY < 0 || sourceY + h > image.height) return;
      const scale = tileSize / 16;
      ctx.save();
      ctx.translate((x + .5) * tileSize, (y + 1) * tileSize);
      if (flip) ctx.scale(-1, 1);
      ctx.imageSmoothingEnabled = false;
      ctx.globalAlpha = opacity;
      if (additive) ctx.globalCompositeOperation = "lighter";
      ctx.drawImage(image, 0, sourceY, w, h, -w * scale / 2, -h * scale, w * scale, h * scale);
      ctx.restore();
    },
    stamp(x, y, width, height, eva, evb, rgba) {
      frameReport.stamps++;
      const scale = tileSize / 16;
      const baseX = Math.round(x * tileSize) + frameReport.shakePixels;
      const baseY = Math.round(y * tileSize);
      const left = Math.max(0, baseX), top = Math.max(0, baseY);
      const right = Math.min(ctx.canvas.width, baseX + width * scale);
      const bottom = Math.min(ctx.canvas.height, baseY + height * scale);
      if (right <= left || bottom <= top) return;
      const area = ctx.getImageData(left, top, right-left, bottom-top);
      for (let row = top; row < bottom; row++) {
        const sy = Math.floor((row - baseY) / scale);
        for (let col = left; col < right; col++) {
          const sx = Math.floor((col - baseX) / scale);
          const source = (sy * width + sx) * 4;
          if (rgba[source + 3] === 0) continue;
          const dest = ((row - top) * area.width + col - left) * 4;
          for (let c = 0; c < 3; c++)
            area.data[dest + c] = Math.min(255, (rgba[source + c] * eva + area.data[dest + c] * evb) >> 4);
        }
      }
      ctx.putImageData(area, left, top);
    },
    health(id, x, y, hp, maximum) {
      frameReport.hp.push({id, x, y, hp, maximum});
      const px = tileSize / 16;
      const left = (x+.5) * tileSize - 9*px;
      const top = y*tileSize - 1.5*px;
      ctx.fillStyle = "#141e1a";
      ctx.fillRect(left, top, px*18, px*4);
      ctx.fillStyle = "#494636";
      ctx.fillRect(left+px, top+px, px*16, px*2);
      ctx.fillStyle = hp / maximum > .4 ? "#9ed76b" : "#f5a060";
      ctx.fillRect(left+px, top+px, Math.round(px*16*hp/maximum), px*2);
    },
    tileChange(x, y, visual, opacity) {
      const image = terrainImages[visual];
      if (!image) return;
      ctx.save();
      ctx.imageSmoothingEnabled = false;
      ctx.globalAlpha = opacity;
      ctx.drawImage(image, x*tileSize, y*tileSize, tileSize, tileSize);
      ctx.restore();
    },
    overlay(x, y, blue, red) {
      ctx.fillStyle = blue ? "#2c82e97d" : "#dd423775";
      ctx.fillRect(x*tileSize, y*tileSize, tileSize, tileSize);
    },
    shake(x) {
      frameReport.shake = x;
      frameReport.shakePixels = Math.round(x * tileSize / 16);
      ctx.translate(frameReport.shakePixels, 0);
    }
  };

  [module, palettes, terrainImages] = await Promise.all([
    createStochesia({sink}),
    Promise.all(["player", "enemy", "npc", "p4"].map(loadPalette)),
    loadTerrainPreview()
  ]);
  module._animation_init();
  // Load the demo's sheets before enabling controls. Other visual IDs load on demand.
  const demoVisuals = new Set();
  const rememberPose = sink.pose;
  sink.pose = (_id, visual) => demoVisuals.add(visual);
  ctx.save();
  frameReport.shakePixels = 0;
  module._animation_draw(-1, -1);
  ctx.restore();
  sink.pose = rememberPose;
  await Promise.all([...demoVisuals].flatMap((id) => [false, true].map((idle) => queueSheet(id, idle)?.promise)));

  unitPicker.replaceChildren(...[...entries].map(([id, {key}]) => new Option(key.replaceAll("_", " "), id)));
  const soldier = [...entries].find(([, entry]) => entry.key === "Soldier");
  if (soldier) unitPicker.value = String(soldier[0]);
  let loadedVisual = unitPicker.value;

  unitPicker.addEventListener("change", async () => {
    const visual = unitPicker.value;
    play.disabled = true;
    unitPicker.disabled = true;
    running = false;
    status.textContent = "Loading unit sprite…";
    try {
      await Promise.all([false, true].map((idle) => queueSheet(Number(visual), idle)?.promise));
      if (!module._animation_choose_visual(Number(visual))) throw new Error("Unknown unit visual");
      loadedVisual = visual;
      status.textContent = unitPicker.selectedOptions[0].textContent + " ready";
      requestDraw();
    } catch (error) {
      unitPicker.value = loadedVisual;
      status.textContent = error.message;
    } finally {
      unitPicker.disabled = false;
      play.disabled = false;
    }
  });
  unitPicker.disabled = false;
  picker.replaceChildren(...animationNames.map((name, id) => new Option(name, id)));
  play.addEventListener("click", () => {
    if (!module._animation_start(Number(picker.value))) return;
    preview = true;
    back.hidden = false;
    running = true;
    status.textContent = "Playing " + picker.selectedOptions[0].textContent;
    requestDraw();
  });
  back.addEventListener("click", () => {
    preview = false;
    running = false;
    back.hidden = true;
    status.textContent = "Game view";
    requestDraw();
  });
  play.disabled = false;
  picker.disabled = false;
  status.textContent = "C++ animations ready · " + entries.size + " unit visuals";
  return {
    game: {
      width: module._board_width,
      height: module._board_height,
      render: module._render_board,
      tick: module._advance_frame,
      click: module._receive_tile_click,
      reset: module._reset_input,
    },
    terrain(col, row, kind) {
      const image = terrainImages[kind];
      ctx.imageSmoothingEnabled = false;
      ctx.drawImage(image, col*tileSize, row*tileSize, tileSize, tileSize);
    },
    draw(cursorX, cursorY) {
      frameReport = {poses: [], hp: [], stamps: 0, shake: 0, shakePixels: 0};
      ctx.save();
      if (preview) module._animation_draw(cursorX, cursorY);
      else module._render_game_units(cursorX, cursorY);
      ctx.restore();
      frameReport.village = preview ? module._animation_village_frame() : -1;
    },
    tick() {
      if (!preview) return;
      module._animation_tick();
      if (running && !module._animation_busy()) {
        running = false;
        completed++;
        status.textContent = picker.selectedOptions[0].textContent + " complete";
      }
    },
    report() { return {...frameReport, completed, running, preview}; },
    assets() { return [...entries.values()].flatMap(({move,wait}) => [move,wait]).filter(Boolean); }
  };
}
