// Taramayı üstten çizer. Metre cinsinden konumlar, y yukarı; robot (0, 0).
import { format } from "./i18n.js";

const SWEEP_MS = 900;

export class Plot {
  constructor(canvas, onHover) {
    this.canvas = canvas;
    this.context = canvas.getContext("2d");
    this.onHover = onHover;
    this.scan = null;
    this.focus = null;  // { wall } ya da { corner }
    this.sweep = 1;     // açılışta noktalar sensörün dönüşü gibi sırayla belirir
    this.auto = true;   // kullanıcı yakınlaştırana kadar hep sığdır
    this.view = { x: 0, y: 0, scale: 80 };
    new ResizeObserver(() => (this.auto ? this.fit() : this.draw())).observe(canvas);
    this.listen();
  }

  show(scan, animate) {
    this.scan = scan;
    this.focus = null;
    cancelAnimationFrame(this.frame);
    this.sweep = 1;
    if (animate) this.auto = true;
    if (this.auto) this.fit();
    if (animate && !matchMedia("(prefers-reduced-motion: reduce)").matches && !document.hidden) {
      const start = performance.now();
      const step = now => {
        this.sweep = Math.min(1, Math.max(0, (now - start) / SWEEP_MS));
        this.draw();
        if (this.sweep < 1) this.frame = requestAnimationFrame(step);
      };
      this.frame = requestAnimationFrame(step);
    } else {
      this.draw();
    }
  }

  setFocus(focus) {
    this.focus = focus;
    this.draw();
  }

  fit() {
    const { clientWidth: width, clientHeight: height } = this.canvas;
    const xs = [0], ys = [0];
    for (const [x, y] of this.scan?.points || []) xs.push(x), ys.push(y);
    const min = list => list.reduce((a, b) => Math.min(a, b)), max = list => list.reduce((a, b) => Math.max(a, b));
    const spanX = Math.max(max(xs) - min(xs), 1), spanY = Math.max(max(ys) - min(ys), 1);
    this.view = {
      x: (max(xs) + min(xs)) / 2, y: (max(ys) + min(ys)) / 2,
      scale: Math.max(5, Math.min((width - 90) / spanX, (height - 110) / spanY)),
    };
    this.auto = true;
    this.draw();
  }

  zoom(factor, atX = this.canvas.clientWidth / 2, atY = this.canvas.clientHeight / 2) {
    const [x, y] = this.toWorld(atX, atY);
    const scale = Math.min(2000, Math.max(5, this.view.scale * factor));
    const ratio = this.view.scale / scale;
    this.view = { x: x + (this.view.x - x) * ratio, y: y + (this.view.y - y) * ratio, scale };
    this.auto = false;
    this.draw();
  }

  toScreen(x, y) {
    const { x: cx, y: cy, scale } = this.view;
    return [this.canvas.clientWidth / 2 + (x - cx) * scale, this.canvas.clientHeight / 2 - (y - cy) * scale];
  }

  toWorld(px, py) {
    const { x, y, scale } = this.view;
    return [x + (px - this.canvas.clientWidth / 2) / scale, y - (py - this.canvas.clientHeight / 2) / scale];
  }

  listen() {
    const pointers = new Map();
    const { canvas } = this;
    const place = event => {
      const box = canvas.getBoundingClientRect();
      return [event.clientX - box.left, event.clientY - box.top];
    };
    canvas.addEventListener("pointerdown", event => {
      canvas.setPointerCapture(event.pointerId);
      pointers.set(event.pointerId, place(event));
    });
    canvas.addEventListener("pointermove", event => {
      const now = place(event), before = pointers.get(event.pointerId);
      if (!before) return this.onHover(this.nearest(...now), now);
      const other = [...pointers].find(([id]) => id !== event.pointerId)?.[1];
      if (other) {
        const distance = point => Math.hypot(point[0] - other[0], point[1] - other[1]);
        this.zoom(distance(now) / Math.max(1, distance(before)), (now[0] + other[0]) / 2, (now[1] + other[1]) / 2);
      } else {
        this.view.x -= (now[0] - before[0]) / this.view.scale;
        this.view.y += (now[1] - before[1]) / this.view.scale;
        this.auto = false;
        this.draw();
      }
      this.onHover(null);
      pointers.set(event.pointerId, now);
    });
    for (const name of ["pointerup", "pointercancel"])
      canvas.addEventListener(name, event => pointers.delete(event.pointerId));
    canvas.addEventListener("pointerleave", () => this.onHover(null));
    canvas.addEventListener("wheel", event => {
      event.preventDefault();
      this.zoom(Math.exp(-event.deltaY * 0.0015), ...place(event));
    }, { passive: false });
    canvas.addEventListener("keydown", event => {
      const move = { ArrowLeft: [-1, 0], ArrowRight: [1, 0], ArrowUp: [0, 1], ArrowDown: [0, -1] }[event.key];
      if (event.key === "+" || event.key === "=") this.zoom(1.25);
      else if (event.key === "-") this.zoom(0.8);
      else if (event.key === "0") this.fit();
      else if (move) {
        this.view.x += move[0] * 40 / this.view.scale;
        this.view.y += move[1] * 40 / this.view.scale;
        this.auto = false;
        this.draw();
      } else return;
      event.preventDefault();
    });
  }

  // İmlece en yakın ölçüm; 14 pikselden uzaksa null.
  nearest(px, py) {
    let best = null, limit = 14;
    for (const point of this.scan?.points || []) {
      const [x, y] = this.toScreen(point[0], point[1]);
      const distance = Math.hypot(x - px, y - py);
      if (distance < limit) limit = distance, best = point;
    }
    return best;
  }

  draw() {
    const { canvas, context: c } = this;
    const ratio = devicePixelRatio || 1, width = canvas.clientWidth, height = canvas.clientHeight;
    if (canvas.width !== Math.round(width * ratio) || canvas.height !== Math.round(height * ratio)) {
      canvas.width = Math.round(width * ratio);
      canvas.height = Math.round(height * ratio);
    }
    c.setTransform(ratio, 0, 0, ratio, 0, 0);
    c.clearRect(0, 0, width, height);
    c.lineCap = "round";
    const style = getComputedStyle(document.documentElement);
    const color = name => style.getPropertyValue(`--${name}`);
    this.drawGrid(color, width, height);
    if (!this.scan) return;

    const { points, walls, corners } = this.scan;
    const line = (x1, y1, x2, y2) => {
      c.beginPath();
      c.moveTo(...this.toScreen(x1, y1));
      c.lineTo(...this.toScreen(x2, y2));
      c.stroke();
    };
    const dot = (x, y, radius) => {
      c.beginPath();
      c.arc(...this.toScreen(x, y), radius, 0, 7);
      c.fill();
    };

    const done = this.sweep === 1;
    const visible = done ? points : points.slice(0, Math.ceil(points.length * this.sweep));
    if (!done && visible.length) {
      c.strokeStyle = color("axis");
      c.lineWidth = 1.5;
      line(0, 0, ...visible.at(-1).slice(0, 2));
    }
    if (done) {
      walls.forEach(([x1, y1, x2, y2], i) => {
        const chosen = this.focus?.wall === i || this.focus?.walls?.includes(i);
        c.strokeStyle = color("wall");
        c.globalAlpha = !this.focus || chosen ? 1 : 0.35;
        c.lineWidth = chosen ? 6 : 3;
        line(x1, y1, x2, y2);
      });
      c.globalAlpha = 1;
    }
    for (const [x, y, wall] of visible) {
      c.fillStyle = color(done && wall >= 0 ? "wall" : "point");
      dot(x, y, 2);
    }

    if (done && corners.length) {
      const shown = this.focus?.corner ?? 0;
      c.fillStyle = c.strokeStyle = color("mark");
      corners.forEach(([x, y], i) => dot(x, y, i === shown ? 7 : 4));
      const [x, y, , distance] = corners[shown];
      c.lineWidth = 2;
      c.setLineDash([2, 7]);
      line(0, 0, x, y);
      c.setLineDash([]);
      this.label(`${format(distance)} m`, x / 2, y / 2, color);
    }
    c.fillStyle = color("ink");
    dot(0, 0, 7);
    c.fillStyle = color("paper");
    dot(0, 0, 3);
  }

  label(text, x, y, color) {
    const c = this.context, [px, py] = this.toScreen(x, y);
    c.font = "600 14px system-ui, sans-serif";
    c.textAlign = "center";
    c.textBaseline = "middle";
    const width = c.measureText(text).width + 14;
    c.fillStyle = color("paper");
    c.beginPath();
    c.roundRect(px - width / 2, py - 12, width, 24, 6);
    c.fill();
    c.fillStyle = color("mark");
    c.fillText(text, px, py + 1);
  }

  drawGrid(color, width, height) {
    const c = this.context, { scale } = this.view;
    const step = [0.1, 0.25, 0.5, 1, 2, 5, 10, 25].find(size => size * scale >= 55) || 50;
    const [left, top] = this.toWorld(0, 0), [right, bottom] = this.toWorld(width, height);
    c.lineWidth = 1;
    c.font = "12px system-ui, sans-serif";
    c.fillStyle = color("soft");
    const digits = step < 1 ? (step === 0.25 ? 2 : 1) : 0;
    const name = value => (value === 0 ? "0 m" : format(value, digits));
    c.textAlign = "center";
    c.textBaseline = "top";
    for (let i = Math.ceil(left / step); i * step <= right; i++) {
      const x = Math.round(this.toScreen(i * step, 0)[0]) + 0.5;
      c.strokeStyle = color(i ? "grid" : "axis");
      c.beginPath(), c.moveTo(x, 0), c.lineTo(x, height), c.stroke();
      if (x > 40) c.fillText(name(i * step), x, 8);
    }
    c.textAlign = "left";
    c.textBaseline = "middle";
    for (let i = Math.ceil(bottom / step); i * step <= top; i++) {
      const y = Math.round(this.toScreen(0, i * step)[1]) + 0.5;
      c.strokeStyle = color(i ? "grid" : "axis");
      c.beginPath(), c.moveTo(0, y), c.lineTo(width, y), c.stroke();
      if (y > 30 && y < height - 62) c.fillText(name(i * step), 8, y);
    }
  }
}
