"""Kompilasi dan jalankan tes host (logika murni) dengan g++.

Jalankan dari folder project:  python test/run_host_tests.py
Butuh: g++ dan header OpenSSL (untuk SHA-256), serta ArduinoJson yang sudah diunduh PlatformIO
(.pio/libdeps/nodemcuv2/ArduinoJson) — cukup Build firmware sekali sebelumnya.
"""
import pathlib
import subprocess
import sys

root = pathlib.Path(__file__).resolve().parents[1]
sources = [
    "test/host_tests.cpp",
    "src/protocol/IsoTime.cpp",
    "src/protocol/Uuid.cpp",
    "src/protocol/PinHash.cpp",
    "src/protocol/Messages.cpp",
    "src/demo/DemoShortcuts.cpp",
]
output = root / ".pio" / "host_tests"
output.parent.mkdir(parents=True, exist_ok=True)

command = [
    "g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-Wno-deprecated-declarations",
    "-DENABLE_DEMO_SHORTCUTS=1",
    "-I", "test/stubs",
    "-I", "src",
    "-I", ".pio/libdeps/nodemcuv2/ArduinoJson/src",
    *sources,
    "-lcrypto",
    "-o", str(output),
]
print(" ".join(command))
subprocess.run(command, cwd=root, check=True)
sys.exit(subprocess.run([str(output)], cwd=root).returncode)
