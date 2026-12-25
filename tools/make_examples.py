"""examples/ klasöründeki taramaları üretir: bilinen bir odada sensörü taklit eder."""

import math
import random
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "examples"
BEAMS = 720


def polygon(*corners):
    return list(zip(corners, corners[1:] + corners[:1]))


def cast(walls, angle):
    dx, dy = math.cos(angle), math.sin(angle)
    hits = []
    for (x1, y1), (x2, y2) in walls:
        ex, ey = x2 - x1, y2 - y1
        cross = dx * ey - dy * ex
        if abs(cross) < 1e-12:
            continue
        distance = (x1 * ey - y1 * ex) / cross
        if distance > 0 and 0 <= (x1 * dy - y1 * dx) / cross <= 1:
            hits.append(distance)
    return min(hits, default=-1.0)


def write(name, note, walls, noise=0.006, missing=0.0, stray=0.0, blind=()):
    rng = random.Random(name)
    step = 2 * math.pi / BEAMS
    ranges = []
    for i in range(BEAMS):
        angle = -math.pi + i * step
        distance = cast(walls, angle)
        if any(a <= math.degrees(angle) <= b for a, b in blind) or rng.random() < missing or distance < 0:
            distance = -1.0
        elif rng.random() < stray:
            distance *= rng.uniform(0.3, 0.9)
        else:
            distance += rng.gauss(0, noise)
        ranges.append(f"{distance:.3f}")
    rows = "\n".join("  " + ", ".join(ranges[i:i + 12]) + "," for i in range(0, BEAMS, 12))
    (OUT / f"{name}.toml").write_text(
        f"# {note}\n[scan]\nangle_min = {-math.pi:.6f}\nangle_increment = {step:.8f}\n"
        f"range_min = 0.15\nrange_max = 12.0\nranges = [\n{rows}\n]\n", encoding="utf-8", newline="\n")


room = polygon((-3.0, -2.0), (2.5, -2.0), (2.5, 1.8), (-3.0, 1.8))
write("room", "A rectangular room", room)
write("l-shaped", "An L-shaped room with a box in it",
      polygon((-2.5, -2.0), (4.0, -2.0), (4.0, 0.8), (1.2, 0.8), (1.2, 3.0), (-2.5, 3.0))
      + polygon((1.6, -1.4), (2.4, -1.4), (2.4, -0.8), (1.6, -0.8)))
write("missing-data", "The same room as room.toml, with dropped and wrong measurements", room,
      noise=0.01, missing=0.12, stray=0.05, blind=((-70, -50), (100, 125)))
