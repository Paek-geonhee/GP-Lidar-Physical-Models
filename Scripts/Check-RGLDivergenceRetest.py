"""Original ROS receipt for phase-specific retest topics. No replay or relay."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import struct
import time


def write_phase_ready(path, phase, timeout=5.0):
    """UE's Windows read handle can briefly deny writers; keep the checker alive."""
    deadline = time.monotonic()+timeout
    while True:
        try:
            path.write_text(phase, encoding='utf-8')
            return
        except PermissionError:
            if time.monotonic() >= deadline:
                raise
            time.sleep(.01)


def main():
    import rclpy
    from rclpy.qos import QoSProfile, ReliabilityPolicy, DurabilityPolicy
    from sensor_msgs.msg import PointCloud2
    parser = argparse.ArgumentParser()
    parser.add_argument('--raw', type=Path, required=True)
    args = parser.parse_args()
    manifest = json.loads((args.raw/'manifest.json').read_text(encoding='utf-8-sig'))
    verify_shared_stamps = bool(manifest.get('meshOptimization', 0) & 8)
    static_gate = manifest.get('staticGate', False)
    rclpy.init()
    node = rclpy.create_node('dvg_retest_original_checker')
    qos = QoSProfile(depth=10, reliability=ReliabilityPolicy.BEST_EFFORT, durability=DurabilityPolicy.VOLATILE)
    phases = {}
    subscriptions = []
    current = None

    def receive(msg, topic, phase):
        entry = phases[phase][topic]
        errors = entry['errors']
        if msg.header.frame_id != 'map' or not msg.width*msg.height:
            errors.add('frame or empty cloud')
        if msg.row_step != msg.width*msg.point_step or len(msg.data) != msg.row_step*msg.height:
            errors.add('layout')
        if static_gate and phase.endswith('route2'):
            layout = [msg.header.frame_id, msg.width, msg.height, msg.point_step, msg.row_step,
                      msg.is_bigendian, msg.is_dense, [(f.name, f.offset, f.datatype, f.count) for f in msg.fields]]
            digest = hashlib.sha256(json.dumps(layout).encode('utf-8'))
            digest.update(bytes(msg.data))
            fingerprint = digest.hexdigest()
            if entry.setdefault('payloadSha256', fingerprint) != fingerprint:
                errors.add('static gate payload changed')
        stamp = msg.header.stamp.sec*1_000_000_000+msg.header.stamp.nanosec
        if verify_shared_stamps:
            entry['stamps'].add(stamp)
        if entry['lastStamp'] is not None and stamp <= entry['lastStamp']:
            errors.add('nonincreasing stamp')
            if len(entry['stampViolations']) < 64:
                entry['stampViolations'].append({'previous':entry['lastStamp'],'current':stamp,
                    'messageIndex':entry['count'],'checkerMonotonic':time.monotonic()})
        entry['lastStamp'] = stamp
        # Validate full payload on the first five clouds, then metadata/count each cloud.
        if entry['count'] < 5:
            fields = {f.name:f for f in msg.fields}
            names = ('x','y','z','distance','intensity','ray_idx')
            if not all(n in fields for n in names):
                errors.add('missing fields')
            else:
                order = '>' if msg.is_bigendian else '<'
                for name in names:
                    field = fields[name]
                    if field.count != 1 or field.datatype != (6 if name=='ray_idx' else 7):
                        errors.add('field type')
                        continue
                    for i in range(msg.width*msg.height):
                        value = struct.unpack_from(order+('I' if name=='ray_idx' else 'f'), msg.data, i*msg.point_step+field.offset)[0]
                        if (name=='ray_idx' and value>=1224) or (name!='ray_idx' and not math.isfinite(value)):
                            errors.add('invalid value')
        entry['count'] += 1

    (args.raw/'subscriber-ready.json').write_text(json.dumps({'ready':True}),encoding='utf-8')
    started = time.monotonic()
    try:
        while time.monotonic()-started < 1800:
            try:
                phase = json.loads((args.raw/'phase.json').read_text(encoding='utf-8-sig'))
            except (FileNotFoundError, PermissionError, json.JSONDecodeError):
                # UE's phase rewrite briefly denies Windows readers. Retry on the next
                # poll; UE's unchanged readiness timeout still rejects a persistent failure.
                phase = None
            if phase and phase['phase'] != current:
                for subscription in subscriptions:
                    node.destroy_subscription(subscription)
                current = phase['phase']
                phases[current] = {topic:{'count':0,'lastStamp':None,'errors':set(),'stampViolations':[], 'stamps':set()} for topic in phase['topics']}
                subscriptions = [node.create_subscription(PointCloud2, topic,
                    lambda msg,t=topic,p=current:receive(msg,t,p),qos) for topic in phase['topics']]
                write_phase_ready(args.raw/'phase-ready.txt', current)
            rclpy.spin_once(node,timeout_sec=.02)
            if (args.raw/'finished.ready').exists():
                break
        result = {phase:{t:{k: sorted(v) if k == 'errors' else v for k,v in entry.items() if k != 'stamps'}
                         for t,entry in topics.items()} for phase,topics in phases.items()}
        shared_stamps = {phase:len(set.intersection(*(entry['stamps'] for entry in topics.values())))
                         for phase,topics in phases.items() if verify_shared_stamps and phase.endswith('route2') and topics}
        passed = bool(result) and all(entry['count']>=5 and not entry['errors'] for topics in result.values() for entry in topics.values())
        if verify_shared_stamps:
            passed = passed and bool(shared_stamps) and all(count >= 5 for count in shared_stamps.values())
        with (args.raw/'receipt.json').open('x',encoding='utf-8') as stream:
            json.dump({'passed':passed,'phases':result,'payloadChecksPerTopic':5,'sharedCpuCaptureStamps':shared_stamps},stream,indent=2)
        return 0 if passed else 1
    finally:
        node.destroy_node()
        rclpy.shutdown()


if __name__ == '__main__':
    raise SystemExit(main())
