"""Recompute protocol mean/std gates from preserved prototype raw angles."""
import argparse
import csv
import json
import math
from pathlib import Path


def analyze(directory):
    result = {}
    for path, summary, native in (
        ('injected-angles.csv', 'distribution-summary.csv', False),
        ('native-angles.csv', 'native-distribution-summary.csv', True),
    ):
        groups = {}
        with (directory / path).open(encoding='utf-8-sig', newline='') as file:
            for row in csv.DictReader(file):
                for axis in ([int(row['axis'])] if native else [0, 1]):
                    key = (int(row['repeat']), int(row['sensor']), axis)
                    angle = float(row['angle_rad'] if native else row['h_rad' if axis == 0 else 'v_rad'])
                    degrees = math.degrees(angle)
                    group = groups.setdefault(key, {'n': 0, 'mean': 0., 'm2': 0., 'rays': set()})
                    ray = int(row['ray'])
                    if ray in group['rays']:
                        raise ValueError(f'Duplicate original ray: {key}, {ray}')
                    group['rays'].add(ray)
                    group['n'] += 1
                    delta = degrees - group['mean']
                    group['mean'] += delta / group['n']
                    group['m2'] += delta * (degrees - group['mean'])
        with (directory / summary).open(encoding='utf-8-sig', newline='') as file:
            reported = {(int(r['repeat']), int(r['sensor']), int(r['axis'])): r for r in csv.DictReader(file)}
        if len(groups) != 60 or groups.keys() != reported.keys():
            raise ValueError('Expected 3 repetitions x 10 sensors x 2 axes')
        cells = []
        for key, group in sorted(groups.items()):
            row = reported[key]
            sigma, mean = float(row['configured_sigma_deg']), float(row['configured_mean_deg'])
            std = math.sqrt(group['m2'] / (group['n'] - 1))
            mean_error, std_error = abs(group['mean'] - mean) / sigma, abs(std / sigma - 1)
            if group['n'] != 10000 or mean_error > .05 or std_error > .05:
                raise ValueError(f'Protocol gate failed: {key}')
            if abs(group['mean'] - float(row['mean_deg'])) > 1e-9 or abs(std - float(row['std_deg'])) > 1e-9:
                raise ValueError('Raw data differs from Unreal summary')
            cells.append({'repeat': key[0], 'sensor': key[1], 'axis': key[2], 'n': group['n'],
                          'mean_error_in_sigma': mean_error, 'relative_std_error': std_error})
        result['native' if native else 'cpu'] = {
            'cells': len(cells), 'scalar_samples': sum(c['n'] for c in cells),
            'max_mean_error_in_sigma': max(c['mean_error_in_sigma'] for c in cells),
            'max_relative_std_error': max(c['relative_std_error'] for c in cells), 'details': cells}
    with (directory / 'automation/index.json').open(encoding='utf-8-sig') as file:
        report = json.load(file)
    result['automation'] = {k: report[k] for k in ('succeeded', 'failed', 'notRun')}
    receipt_path = directory / 'ros2/receipt.json'
    if receipt_path.exists():
        with receipt_path.open(encoding='utf-8-sig') as file:
            receipt = json.load(file)
        result['external_receipt'] = {'passed': receipt['passed'], 'topics': len(receipt['records']),
                                      'min_messages_per_topic': min(r['messages'] for r in receipt['records'].values())}
        if not receipt['passed']:
            raise ValueError('External receipt verification failed')
    if report['failed'] or report['notRun']:
        raise ValueError('Automation tests failed or not run')
    result['verdict'] = 'angular-ray prototype functional/distribution gates passed; no production integration/performance verdict'
    return result


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('raw_directory', type=Path)
    args = parser.parse_args()
    report = analyze(args.raw_directory)
    with (args.raw_directory / 'analysis.json').open('x', encoding='utf-8') as file:
        json.dump(report, file, indent=2)
    print(json.dumps({k: {f: v for f, v in value.items() if f != 'details'} if isinstance(value, dict) else value
                      for k, value in report.items()}, ensure_ascii=False))
