"""Audit FIRST/native-distance displacement against actual query origins; no physics verdict."""
import argparse
import csv
import hashlib
import json
import math
from pathlib import Path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--raw', required=True)
    parser.add_argument('--output', default='post-origin-audit.json')
    args = parser.parse_args()
    raw = Path(args.raw)
    fixture = json.loads((raw / 'fixture.json').read_text(encoding='utf-8-sig'))
    manifest = json.loads((raw / 'manifest.json').read_text(encoding='utf-8-sig'))
    if fixture['method'] not in (1, 2, 3) or not manifest['nativeNoise']:
        raise ValueError('Requires actual-sample output and native-distance fixture with HP off')
    # Exact StableSensorId assignment in RGLDivergenceIntegrationTests.cpp, not runtime ID/order guessing.
    identities = {f'{0x10203040+i:08X}5060708090ABCDEFFEDCBA09': i
                  for i in range(fixture['sensors'])}
    selected = {}
    with (raw / 'points.csv').open(encoding='utf-8-sig', newline='') as stream:
        for row in csv.DictReader(stream):
            if row['route'] != 'cpu':
                continue
            if int(row['frame']) > 0:
                break
            key = tuple(int(row[x]) for x in ('sensor', 'capture', 'ray', 'sample'))
            if key in selected or int(row['return_slot']) != 0:
                raise ValueError('Requires unique FIRST output keys')
            selected[key] = row
    pairs = 0
    maximum = 0.0
    exceeded = 0
    worst = []
    with (raw / 'samples.csv').open(encoding='utf-8-sig', newline='') as stream:
        for row in csv.DictReader(stream):
            if int(row['frame']) > 0:
                break
            sensor = identities[row['stable_id'].upper()]
            key = (sensor, *(int(row[x]) for x in ('capture', 'ray', 'sample')))
            output = selected.pop(key, None)
            if output is None:
                continue
            if row['hit'] != '1':
                raise ValueError('Selected sample is a miss')
            point = [float(row[f'actual_{axis}_m']) for axis in 'xyz']
            origin = [float(row[f'origin_{axis}_m']) for axis in 'xyz']
            direction = [point[i] - origin[i] for i in range(3)]
            length = math.sqrt(sum(v*v for v in direction))
            if not length:
                raise ValueError('Fixture requires positive query distance')
            delta = float(output['distance_m']) - float(row['distance_m'])
            expected = [point[i] + delta*direction[i]/length for i in range(3)]
            residual = math.sqrt(sum((float(output[f'{axis}_m'])-expected[i])**2
                                     for i, axis in enumerate('xyz')))
            maximum = max(maximum, residual)
            exceeded += residual > 0.00005
            pairs += 1
            worst = sorted(worst + [(residual, key)], reverse=True)[:5]
    result = {
        'passed': pairs > 0 and not selected and exceeded == 0,
        'scope': 'first CPU frame; native distance with HP off; actual selected sample origin',
        'pairs': pairs, 'missingSelectedKeys': len(selected),
        'maxResidualMeters': maximum, 'over50Micrometers': exceeded, 'worst': worst,
        'toleranceMeters': 0.00005,
        'toleranceScope': 'FP32 coordinate/distance displacement invariant; not native parity or accuracy threshold',
        'scriptSha256': hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
    }
    with (raw / args.output).open('x', encoding='utf-8') as stream:
        json.dump(result, stream, indent=2)
    print(json.dumps(result))
    return 0 if result['passed'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
