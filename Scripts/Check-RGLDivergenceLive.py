"""Direct original PointCloud2 receipt. Never relay, transform, or republish."""
import argparse
import hashlib
import json
import math
from pathlib import Path
import struct
import time

def main():
    import rclpy
    from rclpy.qos import QoSProfile, ReliabilityPolicy, DurabilityPolicy
    from sensor_msgs.msg import PointCloud2
    ap = argparse.ArgumentParser()
    ap.add_argument('--raw', required=True)
    ap.add_argument('--method', type=int, required=True)
    ap.add_argument('--sensors', type=int, choices=(4,10), required=True)
    ap.add_argument('--timeout', type=float, default=1200)
    args = ap.parse_args()
    raw = Path(args.raw)
    rclpy.init()
    node = rclpy.create_node('dvg_original_checker')
    qos = QoSProfile(depth=5, reliability=ReliabilityPolicy.BEST_EFFORT, durability=DurabilityPolicy.VOLATILE)
    topics = [f'/rgl/divergence/m{args.method}/n{args.sensors}/{route}/sensor_{s:02d}/points'
              for route in ('individual','native','cpu') for s in range(args.sensors)]
    state = {topic: {'count':0,'hashes':set(),'stamps':[],'errors':[]} for topic in topics}
    def receive(msg, topic):
        entry = state[topic]
        fields = {f.name:f for f in msg.fields}
        errors = entry['errors']
        if msg.header.frame_id != 'map': errors.append('frame != map')
        if not msg.width*msg.height: errors.append('empty live cloud')
        if msg.row_step != msg.width*msg.point_step or len(msg.data)!=msg.row_step*msg.height: errors.append('invalid layout')
        if not all(name in fields for name in ('x','y','z','intensity','distance','ray_idx')):
            # Actual native field spelling is source-defined; report, never rename.
            errors.append('missing required fields: '+','.join(fields))
        else:
            order = '>' if msg.is_bigendian else '<'
            idx = fields['ray_idx']
            if idx.datatype != 6 or idx.count != 1: errors.append('invalid ray_idx type')
            for i in range(msg.width*msg.height):
                if struct.unpack_from(order+'I',msg.data,i*msg.point_step+idx.offset)[0] >= 1224: errors.append('ray_idx outside original sensor range')
                for name in ('x','y','z','distance','intensity'):
                    f = fields[name]
                    if f.datatype != 7 or f.count != 1: errors.append('invalid '+name+' type');break
                    if not math.isfinite(struct.unpack_from(order+'f', msg.data,i*msg.point_step+f.offset)[0]):errors.append('nonfinite '+name);break
        entry['count'] += 1
        entry['hashes'].add(hashlib.sha256(msg.data).hexdigest())
        stamp = msg.header.stamp.sec*1_000_000_000+msg.header.stamp.nanosec
        if entry['stamps'] and stamp <= entry['stamps'][-1]: errors.append('non-increasing capture timestamp')
        entry['stamps'].append(stamp)
    subscriptions = [node.create_subscription(PointCloud2,t,lambda m,t=t:receive(m,t),qos) for t in topics]
    (raw/'subscriber-ready.json').write_text(json.dumps({'topics':topics,'time':time.time()}),encoding='utf-8')
    start = time.monotonic()
    try:
        while time.monotonic()-start < args.timeout:
            rclpy.spin_once(node,timeout_sec=.1)
            ready = {route: all(state[t]['count']>=5 and not state[t]['errors'] for t in topics if f'/{route}/' in t)
                     for route in ('individual','native','cpu')}
            (raw/'routes-ready.json').write_text(json.dumps(ready),encoding='utf-8')
            if all(ready.values()): break
        result = {t:{**s,'hashes':sorted(s['hashes'])} for t,s in state.items()}
        passed = all(s['count']>=5 and not s['errors'] for s in state.values())
        (raw/'receipt.json').write_text(json.dumps({'passed':passed,'topics':result},indent=2),encoding='utf-8')
        return 0 if passed else 1
    finally:
        node.destroy_node();rclpy.shutdown()
if __name__ == '__main__':
    raise SystemExit(main())
