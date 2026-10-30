"""Validate the three live Angular-ray cases from preserved PIE/ROS raw data."""
import argparse, csv, json, math
from pathlib import Path

def read(path):
    with path.open(encoding='utf-8-sig', newline='') as f:
        return list(csv.DictReader(f))

def main():
    ap=argparse.ArgumentParser(); ap.add_argument('raw',type=Path); raw=ap.parse_args().raw
    sensors={int(r['sensor']):r for r in read(raw/'sensors.csv')}
    modes=('individual-rgl','unified-rgl','unified-preprocess')
    stats={(r['case'],int(r['repeat']),int(r['sensor']),int(r['axis'])):r for r in read(raw/'summary.csv')}
    assert len(stats)==180, f'expected 180 case/repeat/sensor/axis cells, got {len(stats)}'
    worst_std=worst_mean=0.0
    for (mode,repeat,sensor,axis),r in stats.items():
        configured=float(sensors[sensor]['sigma_deg']); expected=.1 if mode=='unified-rgl' else configured
        mean,std=float(r['mean_deg']),float(r['std_deg'])
        if expected==0: assert abs(mean)<=1e-4 and std<=1e-4, (mode,sensor,mean,std)
        else:
            re=abs(std/expected-1); me=abs(mean)/expected
            worst_std=max(worst_std,re); worst_mean=max(worst_mean,me)
            assert re<=.05 and me<=.05, (mode,sensor,axis,expected,mean,std)
    metrics={k:float(v) for k,v in read(raw/'metrics.csv')[0].items()}
    assert metrics['max_xyz_m']<=.001 and metrics['max_distance_m']<=.001
    assert metrics['max_range_consistency_m']<=.001 and metrics['max_preprocess_angle_error_deg']<=1e-4
    assert metrics['max_origin_error_m']<=.001 and metrics['max_replay_error']==0
    pairs=read(raw/'pair-metrics.csv'); cpu=[r for r in pairs if r['condition']=='cpu']; zero=[r for r in pairs if r['condition']=='zero']
    assert len(cpu)==540 and len(zero)==10
    assert max(float(r['max_xyz_m']) for r in cpu)<=.001 and max(float(r['max_distance_m']) for r in cpu)<=.001
    live=json.loads((raw/'live-pcd-check.json').read_text(encoding='utf-8-sig'))
    auto=json.loads((raw/'automation/index.json').read_text(encoding='utf-8-sig'))
    assert live['passed'] and live['checked_topics']==12 and auto['succeeded']==1 and auto['failed']==0
    result={'run':raw.name,'passed':True,'cases':list(modes),'sensors':10,'rays_per_sensor':1224,'ray_pattern':'360deg (72x17), range 0.01-100m','angle_cells':len(stats),'scalar_angle_samples':sum(int(sensors[s]['rays'])*18 for _,_,s,_ in stats),'worst_std_relative_error':worst_std,'worst_mean_in_sigma':worst_mean,'cpu_pair_metrics':metrics,'cpu_matched_hits':int(metrics['matched_points']),'cpu_pair_rows':len(cpu),'live_ros_topics':live['checked_topics'],'automation':{'succeeded':auto['succeeded'],'failed':auto['failed']},'verdict':'sensor-specific profile checks pass for individual RGL and unified preprocessing; unified RGL is the existing common sigma=0.1deg path and is reported separately; its range/origin diagnostics are reported and not combined with CPU-path gates; visual only, no performance verdict'}
    with (raw/'three-case-analysis.json').open('x',encoding='utf-8') as f: json.dump(result,f,indent=2,ensure_ascii=False)
    print(json.dumps(result,indent=2,ensure_ascii=False))
if __name__=='__main__': main()
