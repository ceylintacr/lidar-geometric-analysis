import { loadEngine } from "./engine.js";
import { applyLanguage, format, otherLanguage, t } from "./i18n.js";
import { Plot } from "./plot.js";

const $ = id => document.getElementById(id);
const SLIDERS = { tolerance: "tolerance", maxGap: "max-gap", minPoints: "min-points", minAngle: "min-angle" };
const UNITS = { tolerance: v => `${format(v * 100, 1)} cm`, maxGap: v => `${format(v, 1)} m`, minPoints: v => `${v}`, minAngle: v => `${v}°` };

let analyze, toml = "", scan = null, problem = null;
const plot = new Plot($("plot"), showTip);

function update(animate = false) {
  if (!analyze || (!toml && problem)) return render();
  const settings = {};
  for (const [name, id] of Object.entries(SLIDERS)) settings[name] = Number($(id).value);
  const answer = analyze(toml, settings);
  problem = answer.error ? () => `${t("failed")} ${answer.error}` : null;
  scan = answer.error ? null : answer;
  plot.show(scan, animate);
  render();
}

function render() {
  for (const [name, id] of Object.entries(SLIDERS))
    $(id).parentElement.querySelector("output").textContent = UNITS[name](Number($(id).value));
  $("error").hidden = !problem;
  $("error").textContent = problem ? problem() : "";
  $("summary").textContent = scan ? t("summary")(scan.points.length, scan.measurements) : "";
  list($("corners"), scan?.corners, "noCorners", ([x, y, angle, distance, a, b], i) => ({
    cells: [`(${format(x)}; ${format(y)})`, `${format(angle, 0)}°`, `${format(distance)} m`],
    focus: { corner: i, walls: [a, b] },
  }));
  list($("walls"), scan?.walls, "noWalls", ([x1, y1, x2, y2, count], i) => ({
    cells: [`${i + 1}`, t("points")(count), `${format(Math.hypot(x2 - x1, y2 - y1))} m`],
    focus: { wall: i },
  }));
}

function list(parent, items, emptyText, describe) {
  const rows = (items || []).map((item, i) => {
    const { cells, focus } = describe(item, i);
    const button = document.createElement("button");
    for (const text of cells) button.append(Object.assign(document.createElement("span"), { textContent: text }));
    const on = () => { button.classList.add("on"); plot.setFocus(focus); };
    const off = () => { button.classList.remove("on"); plot.setFocus(null); };
    button.onpointerenter = button.onfocus = on;
    button.onpointerleave = button.onblur = off;
    const row = document.createElement("li");
    row.append(button);
    return row;
  });
  if (items && !items.length)
    rows.push(Object.assign(document.createElement("li"), { className: "none", textContent: t(emptyText) }));
  parent.replaceChildren(...rows);
}

function showTip(point, place) {
  $("tip").hidden = !point;
  if (!point) return;
  const [x, y] = point;
  $("tip").textContent = `${format(Math.hypot(x, y))} m, ${format(Math.atan2(y, x) * 180 / Math.PI, 1)}°`;
  const left = Math.min(place[0] + 14, $("stage").clientWidth - $("tip").offsetWidth - 6);
  $("tip").style.transform = `translate(${left}px, ${Math.max(6, place[1] - 36)}px)`;
}

async function openFile(file) {
  if (!file) return;
  $("examples").value = "";
  if (file.size > 5e6) {
    toml = "", scan = null, problem = () => t("tooBig");
    plot.show(null);
    return render();
  }
  toml = await file.text();
  update(true);
}

async function openExample() {
  const name = $("examples").value;
  const text = await (await fetch(`examples/${name}.toml`)).text();
  if ($("examples").value !== name) return;
  toml = text;
  update(true);
}

function setTheme(theme) {
  document.documentElement.dataset.theme = theme;
  plot.draw();
}

for (const id of Object.values(SLIDERS)) $(id).oninput = () => update();
$("reset").onclick = () => {
  for (const id of Object.values(SLIDERS)) $(id).value = $(id).defaultValue;
  update();
};
$("examples").onchange = openExample;
$("open").onclick = () => $("file").click();
$("file").onchange = () => { openFile($("file").files[0]); $("file").value = ""; };
$("fit").onclick = () => plot.fit();
$("zoom-in").onclick = () => plot.zoom(1.25);
$("zoom-out").onclick = () => plot.zoom(0.8);
$("lang").onclick = () => { applyLanguage(otherLanguage()); render(); plot.draw(); };
$("theme").onclick = () => {
  const next = document.documentElement.dataset.theme === "dark" ? "light" : "dark";
  localStorage.setItem("theme", next);
  setTheme(next);
};
addEventListener("dragover", event => { event.preventDefault(); $("stage").classList.add("drop"); });
addEventListener("dragleave", event => { if (!event.relatedTarget) $("stage").classList.remove("drop"); });
addEventListener("drop", event => {
  event.preventDefault();
  $("stage").classList.remove("drop");
  openFile(event.dataTransfer.files[0]);
});

setTheme(localStorage.getItem("theme") || (matchMedia("(prefers-color-scheme: dark)").matches ? "dark" : "light"));
applyLanguage();
$("examples").value = "l-shaped";
render();
try {
  analyze = await loadEngine();
  await openExample();
} catch {
  problem = () => t("noEngine");
  render();
}
