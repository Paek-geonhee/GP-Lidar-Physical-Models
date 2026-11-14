"""Read-only functional checks; no physical/performance completion verdict."""
import argparse
import csv
import json
from pathlib import Path


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--raw', required=True)
    args = ap.parse_args()
    raw = Path(args.raw)
    fixture = json.loads((raw / 'fixture.json').read_text(encoding='utf-8-sig'))
    manifest = json.loads((raw / 'manifest.json').read_text(encoding='utf-8-sig'))
    errors = []
    counts = {}
    original = {}
    native_common = {}
    max_distance = max_xyz = max_intensity = 0.0
    compared = 0
    # Frozen before running: source parity, noise off, FIRST, selected center-axis output.
    tolerance = {'distance_m': 0.001, 'xyz_component_m': 0.002, 'intensity': 0.01}
    parity = fixture['method'] == 0 and not manifest['nativeNoise']
    with (raw / 'points.csv').open(encoding='utf-8-sig', newline='') as stream:
        for row in csv.DictReader(stream):
            route = row['route']
            key = (int(row['frame']), int(row['sensor']), int(row['ray']), int(row['return_slot']))
            if key[0] >= fixture['frames']: continue  # additional live frames have no cross-route pairing
            counts[route] = counts.get(route, 0) + 1
            values = tuple(float(row[field]) for field in ('distance_m','x_m','y_m','z_m','intensity'))
            if route == 'individual':
                if key in original: errors.append('duplicate original return key')
                original[key] = values
            elif route == 'native':
                native_common[key] = values
            elif route == 'cpu' and parity:
                expected = original.pop(key, None)
                if expected is None:
                    errors.append('CPU hit absent from individual native baseline')
                    continue
                compared += 1
                max_distance = max(max_distance, abs(values[0] - expected[0]))
                max_xyz = max(max_xyz, *(abs(values[i] - expected[i]) for i in (1,2,3)))
                max_intensity = max(max_intensity, abs(values[4] - expected[4]))
    if parity:
        if original: errors.append(f'{len(original)} individual native returns missing in CPU')
        if max_distance > tolerance['distance_m']: errors.append('native/CPU range tolerance exceeded')
        if max_xyz > tolerance['xyz_component_m']: errors.append('native/CPU XYZ tolerance exceeded')
        if max_intensity > tolerance['intensity']: errors.append('native/CPU intensity tolerance exceeded')
        if compared == 0: errors.append('no source parity pairs')
    poses = {}
    with (raw / 'poses.csv').open(encoding='utf-8-sig', newline='') as stream:
        for row in csv.DictReader(stream):
            key = (int(row['frame']), int(row['sensor']))
            if key[0] >= fixture['frames']: continue
            point = tuple(float(row[f'owner_{axis}_cm']) for axis in 'xyz')
            sensor = tuple(float(row[f'sensor_{axis}_cm']) for axis in 'xyz')
            if point != sensor: errors.append('sensor does not follow owner')
            if row['route'] == 'individual': poses[key] = point
            elif poses.get(key) != point: errors.append('route trajectories differ')
    for sensor in range(fixture['sensors']):
        xs = [poses[(frame,sensor)][0] for frame in range(fixture['frames']) if (frame,sensor) in poses]
        if len(xs) != fixture['frames']: errors.append('incomplete pose history')
        if fixture['frames'] >= 41 and (abs(xs[40]-xs[0]) > 0.001 or max(xs[:41])-xs[0] < 999.999):
            errors.append('commanded road round-trip incomplete')
    result = {
        'passed': not errors, 'scope': 'functional commanded motion and native-reference FIRST parity only',
        'parityApplicable': parity, 'comparedPairs': compared, 'tolerance': tolerance,
        'maxDistanceMeters': max_distance, 'maxXYZComponentMeters': max_xyz,
        'maxIntensityDifference': max_intensity, 'pointCounts': counts,
        'errors': sorted(set(errors)),
        'limitations': ['not statistical or performance validation', 'not all return modes',
                        'native common settings remain a diagnostic baseline', 'not real-time vehicle dynamics'],
    }
    output = raw / 'functional-analysis.json'
    with output.open('x', encoding='utf-8') as stream: json.dump(result, stream, indent=2)
    print(json.dumps(result))
    return 0 if result['passed'] else 1


if __name__ == '__main__':
    raise SystemExit(main())
