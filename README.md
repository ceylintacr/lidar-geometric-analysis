# LIDAR Geometric Analysis

[![Tests](https://github.com/ceylintacr/lidar-geometric-analysis/actions/workflows/test-and-publish.yml/badge.svg)](https://github.com/ceylintacr/lidar-geometric-analysis/actions/workflows/test-and-publish.yml)
[![Live demo](https://img.shields.io/badge/live%20demo-open-AD5470)](https://ceylintacr.github.io/lidar-geometric-analysis/)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)

**English** · [Türkçe](README.tr.md)

Reads a 2D LIDAR scan, finds the walls and corners in it, and measures how far the robot is from the nearest corner. The geometry is written from scratch in C++17, with no libraries.

**[Open the live demo](https://ceylintacr.github.io/lidar-geometric-analysis/)**: the same C++ code runs in your browser, and you can open your own scan.

![Finding walls in a scan with missing data](docs/demo.gif)

<sub>A scan with about a quarter of its data missing. Raising the largest allowed gap joins the broken walls, lowering it splits them.</sub>

## What you can do

- Drag a scan file onto the page, or pick one of the examples.
- Point at a corner or wall in the list to find it in the plot, or at a dot to read its distance and angle.
- Change the detection settings and see the result right away.
- Zoom and pan, switch between English and Turkish, light and dark.

## Command line

Needs CMake and a C++17 compiler.

```bash
cmake -S . -B build
cmake --build build --config Release
```

The program is `build/lidar` on Linux and macOS, `build\Release\lidar.exe` with Visual Studio:

```
$ lidar examples/room.toml
720 of 720 measurements are valid

Wall 1   ( -3.00,   1.80) to (  2.50,   1.80)  229 points
...
Corner   (  2.50,   1.80)  walls 1 and 3, 90.0 degrees, 3.08 m away
```

## Scan file

```toml
angle_min = -3.141593        # angle of the first measurement, in radians
angle_increment = 0.00872665 # angle between two measurements
range_min = 0.15             # anything outside these two is ignored
range_max = 12.0
ranges = [2.104, 2.098, -1.0, 2.110]
```

## How it works

1. **Read.** Invalid measurements (`-1`, `nan`, out of range) are skipped, but each remaining one keeps its original position, because its angle is calculated from it.
2. **Convert.** Every distance and angle becomes an (x, y) point around the robot.
3. **Find walls.** RANSAC tries lines through pairs of nearby points and keeps the one with the most points on it. Least squares then refines the line. Its points are set aside and the search repeats until no wall is left.
4. **Split at gaps.** Points on the same line but far apart, such as the two sides of a doorway, become two walls.
5. **Find corners.** Two walls that meet at a large enough angle form a corner. The list is sorted by distance to the robot.

Walls are stored as a point and a direction instead of `y = mx + b`, which cannot describe a vertical wall. The random choices start from a fixed seed, so the same scan always gives the same result.

## Project structure

```
lidar-geometric-analysis/
├── src/
│   ├── core/              the analysis
│   │   ├── scan.cpp           1. reads the file, converts it to points
│   │   └── walls.cpp          2. finds walls and corners
│   ├── main.cpp           command line program
│   ├── web_api.cpp        connects the analysis to the web page
│   └── web/               the web page: HTML, CSS, JavaScript
├── examples/              scans to try
├── tests/                 automatic tests
├── tools/                 scripts that make the examples and the live demo
├── docs/                  images for this page
└── CMakeLists.txt         build settings
```

## Tests

```bash
ctest --test-dir build -C Release
```

The example scans are simulated in rooms whose corners are known. The tests check that each corner of the rectangular room is found within 5 cm, even when about a quarter of the measurements are missing.

## Limits

- Only straight walls are detected. A curved surface is split into short pieces or left out.
- A wall needs at least 8 points by default, so small or distant objects can be missed.
- It analyses one scan at a time and does not build a map.
