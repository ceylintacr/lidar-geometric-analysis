"""Canlı demoyu _site/ klasörüne hazırlar.

pip install ziglang
python tools/build_site.py
python -m http.server -d _site
"""

import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SITE = ROOT / "_site"

if SITE.exists():
    shutil.rmtree(SITE)
shutil.copytree(ROOT / "src" / "web", SITE)
shutil.copytree(ROOT / "examples", SITE / "examples")

# C++ kodunu tarayıcının çalıştırabildiği WebAssembly'ye çevirir
subprocess.run([
    sys.executable, "-m", "ziglang", "c++", "-target", "wasm32-wasi", "-mexec-model=reactor",
    "-std=c++17", "-O2", "-fno-exceptions", "-s",
    "src/web_api.cpp", "src/core/scan.cpp", "src/core/walls.cpp",
    "-Wl,--export=analyze,--export=allocate,--export=release",
    "-o", str(SITE / "lidar.wasm"),
], cwd=ROOT, check=True)
print(f"Site ready: {SITE}")
