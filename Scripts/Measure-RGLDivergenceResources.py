"""Resource observations; system-wide GPU memory is not per-capture RGL allocation."""
import argparse
import json
import math
from pathlib import Path
import statistics
import subprocess
import time
import psutil


IDLE_POLICIES = {
    'strict-v1': {'aggregation': 'max', 'cpuLimitPercent': 15, 'gpuLimitPercent': 5},
    'relaxed-v2': {'aggregation': 'mean', 'cpuLimitPercent': 30, 'gpuLimitPercent': 10},
}


def evaluate_idle(samples, policy):
    limits = IDLE_POLICIES[policy]
    valid = len(samples) == 10 and all(
        isinstance(s.get(k), (int, float)) and math.isfinite(s[k]) and 0 <= s[k] <= 100
        for s in samples for k in ('cpuPercent', 'gpuPercent'))
    cpu = [s['cpuPercent'] for s in samples] if valid else []
    gpu = [s['gpuPercent'] for s in samples] if valid else []
    mean_cpu, mean_gpu = (statistics.fmean(cpu), statistics.fmean(gpu)) if valid else (None, None)
    max_cpu, max_gpu = (max(cpu), max(gpu)) if valid else (None, None)
    selected_cpu, selected_gpu = (mean_cpu, mean_gpu) if limits['aggregation'] == 'mean' else (max_cpu, max_gpu)
    return {
        'passed': valid and selected_cpu <= limits['cpuLimitPercent'] and selected_gpu <= limits['gpuLimitPercent'],
        'policy': policy, **limits, 'sampleCount': len(samples), 'validSamples': valid,
        'meanCPU': mean_cpu, 'meanGPU': mean_gpu, 'maxCPU': max_cpu, 'maxGPU': max_gpu,
        'samples': samples,
    }


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--raw', type=Path, required=True)
    parser.add_argument('--idle', action='store_true')
    parser.add_argument('--idle-policy', choices=IDLE_POLICIES, default='strict-v1')
    args = parser.parse_args()
    samples = []
    with (args.raw / ('idle.jsonl' if args.idle else 'resources.jsonl')).open('x', encoding='utf-8') as stream:
        for _ in range(10 if args.idle else 1800):
            cpu = psutil.cpu_percent(interval=1)
            gpu = subprocess.run(['nvidia-smi', '--query-gpu=utilization.gpu,memory.used',
                                  '--format=csv,noheader,nounits'], capture_output=True,
                                 text=True, check=True).stdout.strip().split(',')
            sample = {'monotonic': time.perf_counter(), 'cpuPercent': cpu,
                      'gpuPercent': float(gpu[0]), 'gpuMemoryMiB': float(gpu[1])}
            samples.append(sample)
            stream.write(json.dumps(sample) + '\n')
            stream.flush()
            if not args.idle and (args.raw / 'finished.ready').exists():
                break
    if args.idle:
        result = evaluate_idle(samples, args.idle_policy)
        with (args.raw / 'idle-result.json').open('x', encoding='utf-8') as stream:
            json.dump(result, stream, indent=2)
        print(json.dumps({k: v for k, v in result.items() if k != 'samples'}))
        return 0 if result['passed'] else 1
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
