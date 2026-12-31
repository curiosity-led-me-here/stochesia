"use strict";

const byId = (id) => document.getElementById(id);
const board = byId("board");
const tiles = byId("tiles");
const canvas = byId("terrain");
const ctx = canvas.getContext("2d", {willReadFrequently: true});
const names = ["plains", "forest", "river", "bridge", "village", "rock"];
const size = 48;
let engine;
let animationView;
let width = 0;
let height = 0;
let cells = [];
let focusedTile = null;
let selectedTile = null;
let units = [];
let terrain = [];
let lastFrame = null;
let elapsed = 0;

function showPage() {
  const playing = location.hash === "#board";
  byId("home").hidden = playing;
  board.hidden = !playing;
  byId(playing ? "home-link" : "board-link").removeAttribute("aria-current");
  byId(playing ? "board-link" : "home-link").setAttribute("aria-current", "page");
  if (playing) byId("board-title").focus({preventScroll: true});
  window.scrollTo(0, 0);
}
addEventListener("hashchange", showPage);
showPage();

function createAxis(length, el) {
  el.replaceChildren(...Array.from({length}, (_, i) => {
    const label = document.createElement("span");
    label.textContent = String(i);
    return label;
  }));
}

function configureGrid() {
  const cols = engine.width();
  const rows = engine.height();
  if (cols === width && rows === height) return;
  if (cols < 1 || rows < 1) throw new Error("C++ returned an empty board.");
  width = cols;
  height = rows;
  board.style.setProperty("--cols", width);
  board.style.setProperty("--rows", height);
  canvas.width = width * size;
  canvas.height = height * size;
  createAxis(width, byId("columns"));
  createAxis(height, byId("rows"));
  const buttons = document.createDocumentFragment();
  cells = Array.from({length: width * height}, (_, i) => {
    const b = document.createElement("button");
    b.type = "button";
    b.className = "tile";
    b.dataset.x = i % width;
    b.dataset.y = Math.floor(i / width);
    b.tabIndex = i === 0 ? 0 : -1;
    buttons.append(b);
    return b;
  });
  tiles.replaceChildren(buttons);
  focusedTile = cells[0];
  selectedTile = null;
}

function drawBoard() {
  configureGrid();
  units = [];
  terrain = Array(width * height).fill(0);
  engine.render();
  const preview = animationView.report().preview;
  const unitAt = new Map();
  for (const u of units) {
    if (Number.isInteger(u.x) && Number.isInteger(u.y)) unitAt.set(u.y * width + u.x, u);
  }
  for (let i = 0; i < cells.length; ++i) {
    const x = i % width;
    const y = Math.floor(i / width);
    animationView.terrain(x, y, terrain[i]);
    const u = preview ? null : unitAt.get(i);
    const label = [x + ", " + y, names[terrain[i]], u ? "unit " + u.id : ""].filter(Boolean).join(" · ");
    if (cells[i].getAttribute("aria-label") !== label) cells[i].setAttribute("aria-label", label);
  }
  animationView.draw(Number(selectedTile?.dataset.x ?? -1), Number(selectedTile?.dataset.y ?? -1));
}

function setFocus(tile) {
  if (!tile || tile === focusedTile) return;
  if (focusedTile) focusedTile.tabIndex = -1;
  focusedTile = tile;
  focusedTile.tabIndex = 0;
}

tiles.addEventListener("focusin", (event) => {
  if (event.target.matches(".tile")) setFocus(event.target);
});
tiles.addEventListener("click", (event) => {
  const clicked = event.target.closest(".tile");
  if (!clicked) return;
  setFocus(clicked);
  clicked.focus({preventScroll: true});
  engine.click(Number(clicked.dataset.x), Number(clicked.dataset.y));
  drawBoard();
});
tiles.addEventListener("keydown", (event) => {
  if (!event.target.matches(".tile")) return;
  if (event.key === "Enter") {
    event.preventDefault();
    if (!event.repeat) event.target.click();
    return;
  }
  const delta = {ArrowUp: [0,-1], ArrowDown: [0,1], ArrowLeft: [-1,0], ArrowRight: [1,0]}[event.key];
  if (!delta) return;
  event.preventDefault();
  const x = Number(event.target.dataset.x) + delta[0];
  const y = Number(event.target.dataset.y) + delta[1];
  if (x >= 0 && x < width && y >= 0 && y < height) cells[y * width + x].focus();
});
document.addEventListener("keydown", (event) => {
  if (event.key === "Escape" && !board.hidden) location.hash = "home";
});

byId("reset").disabled = true;
byId("reset").addEventListener("click", () => {
  engine.reset();
  selectedTile?.classList.remove("selected");
  selectedTile = null;
  byId("last-input").textContent = "No tile selected";
  byId("input-count").textContent = "0 inputs received";
});

function tick(now) {
  if (board.hidden || document.hidden) {
    elapsed = 0;
    lastFrame = null;
  } else {
    const step = 1000 / 60;
    if (lastFrame !== null) elapsed += Math.min(now - lastFrame, 5 * step);
    lastFrame = now;
    let redraw = false;
    while (elapsed >= step) {
      if (engine.tick()) redraw = true;
      if (animationView) {
        animationView.tick();
        redraw = true;
      }
      elapsed -= step;
    }
    if (redraw) drawBoard();
  }
  requestAnimationFrame(tick);
}

async function boot() {
  const status = byId("runtime");
  try {
    const gameSink = {
      terrainTile(x, y, kind) {
        if (x >= 0 && x < width && y >= 0 && y < height && names[kind]) {
          terrain[y * width + x] = kind;
        }
      },
      unitLocation(id, x, y, team) {
        units.push({id, x, y, team});
      },
      confirmInput(x, y, number) {
        selectedTile?.classList.remove("selected");
        selectedTile = cells[y * width + x];
        selectedTile.classList.add("selected");
        byId("last-input").textContent = "on_tile_pressed(" + x + ", " + y + ")";
        byId("input-count").textContent = number + (number === 1 ? " input received" : " inputs received");
      }
    };
    if (location.protocol === "file:") {
      throw new Error("Start the local asset server to open the board.");
    }
    animationView = await bootAnimationView(ctx, size, drawBoard, gameSink);
    engine = animationView.game;
    drawBoard();
    status.textContent = "C++ game and renderer ready";
    status.setAttribute("data-ready", "");
    byId("reset").disabled = false;
    requestAnimationFrame(tick);
  } catch (error) {
    status.textContent = error.message;
    status.setAttribute("data-error", "");
    console.error(error);
  }
}
boot();
