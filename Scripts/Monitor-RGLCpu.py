"""Low-overhead Windows machine CPU telemetry; no process control."""
import argparse, csv, ctypes, time
from datetime import datetime
from pathlib import Path

p = argparse.ArgumentParser()
p.add_argument('--raw', type=Path, required=True)
a = p.parse_args()

class FileTime(ctypes.Structure):
    _fields_ = [('low', ctypes.c_uint32), ('high', ctypes.c_uint32)]

def times():
    values = [FileTime() for _ in range(3)]
    if not ctypes.windll.kernel32.GetSystemTimes(*[ctypes.byref(v) for v in values]):
        raise ctypes.WinError()
    return [v.low + (v.high << 32) for v in values]

previous = times()
with (a.raw / 'cpu-telemetry.csv').open('x', newline='', encoding='utf8') as f:
    w = csv.writer(f)
    w.writerow(['timestamp', 'system_cpu_percent', 'interval_seconds'])
    while not (a.raw / 'gpu-monitor-stop.txt').exists():
        begin = time.monotonic()
        time.sleep(2)
        current = times()
        delta = [x - y for x, y in zip(current, previous)]
        total = delta[1] + delta[2]
        w.writerow([datetime.now().astimezone().isoformat(),
                    100 * (total - delta[0]) / total if total else 0,
                    time.monotonic() - begin])
        f.flush()
        previous = current
