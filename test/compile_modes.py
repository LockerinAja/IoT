"""Compile the actual firmware translation unit in both modes using PIO IDE metadata.
Run from IOT: python test/compile_modes.py. Requires a previous successful PIO build.
Does not link/upload. All generated files remain under .pio/compile-check.
"""
import json
import pathlib
import subprocess
import sys
root = pathlib.Path(__file__).resolve().parents[1]
data = json.loads((root / '.pio/build/nodemcuv2/idedata.json').read_text())
out = root / '.pio/compile-check'
out.mkdir(parents=True, exist_ok=True)
for mode, diagnostic in ((1, 0), (0, 0), (0, 1)):
    header = out / ('mode%d-diag%d.h' % (mode, diagnostic))
    header.write_text('#include <Arduino.h>\n#include "DeviceConfig.h"\n'
                      '#undef SIMULATION_MODE\n#define SIMULATION_MODE %d\n'
                      '#undef HARDWARE_CONFIRMED\n#define HARDWARE_CONFIRMED 1\n'
                      '#undef WIFI_DIAGNOSTIC_ONLY\n#define WIFI_DIAGNOSTIC_ONLY %d\n' % (mode, diagnostic))
    command = [data['cxx_path'], *data['cxx_flags']]
    command += ['-D' + value for value in data['defines']]
    for value in data['includes']['build']:
        command += ['-I', value]
    for label, source in [('main', 'src/main.cpp'), ('wifi', 'src/wifiConnection/WifiManager.cpp')]:
        compile_command = command + ['-include', str(header), '-c', str(root / source),
                                     '-o', str(out / ('%s-mode%d-diag%d.o' % (label, mode, diagnostic)))]
        result = subprocess.run(compile_command, cwd=root)
        if result.returncode:
            sys.exit(result.returncode)
    print('PASS actual firmware compilation:', 'wifi-only' if diagnostic else 'simulation' if mode else 'hardware', flush=True)
