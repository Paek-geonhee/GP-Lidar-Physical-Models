"""Independent full-ray angle, logical hit pairing, and physical sensor-origin checks."""
import argparse,csv,json,math
from pathlib import Path


def rows(path):
    with path.open(encoding='utf-8-sig',newline='') as f:yield from csv.DictReader(f)


def analyze(raw):
    sensors={int(r['sensor']):r for r in rows(raw/'sensors.csv')};groups={}
    for r in rows(raw/'angles.csv'):
        for axis,field in enumerate(('h_deg','v_deg')):
            key=(r['mode'],int(r['repeat']),int(r['sensor']),axis);g=groups.setdefault(key,{'n':0,'mean':0.,'m2':0.,'max':0.,'keys':set()});identity=(int(r['frame']),int(r['local_ray']))
            assert identity not in g['keys'];g['keys'].add(identity);x=float(r[field]);g['n']+=1;delta=x-g['mean'];g['mean']+=delta/g['n'];g['m2']+=delta*(x-g['mean']);g['max']=max(g['max'],abs(x))
    summary={(r['mode'],int(r['repeat']),int(r['sensor']),int(r['axis'])):r for r in rows(raw/'summary.csv')}
    assert groups.keys()==summary.keys() and len(groups)==120
    details=[]
    for key,g in sorted(groups.items()):
        sigma=float(sensors[key[2]]['sigma_deg']);std=math.sqrt(g['m2']/(g['n']-1));reported=summary[key]
        assert g['n']==18*int(sensors[key[2]]['rays'])>=10000
        assert abs(g['mean']-float(reported['mean_deg']))<1e-8 and abs(std-float(reported['std_deg']))<1e-8
        assert g['max']<=1e-4 if sigma==0 else abs(g['mean'])<=.05*sigma and abs(std/sigma-1)<=.05
        details.append({'mode':key[0],'repeat':key[1],'sensor':key[2],'axis':key[3],'n':g['n'],'sigma':sigma,'mean':g['mean'],'std':std,'relative_std_error':abs(std/sigma-1) if sigma else 0,'mean_error_in_sigma':abs(g['mean'])/sigma if sigma else 0})
    # Independently pair compact points by (capture, sensor, original ray); never by XYZ/array order.
    pending={};counts={};maximum_xyz=maximum_distance=maximum_origin_range=0.;matched=0
    for r in rows(raw/'points.csv'):
        frame,sensor,ray=int(r['frame']),int(r['sensor']),int(r['local_ray']);key=(frame,sensor,ray);p=tuple(float(r[k]) for k in ('x_m','y_m','z_m'));d=float(r['distance_m']);mode=r['mode'];settings=sensors[sensor]
        norm=math.sqrt(sum((v-float(settings[k]))**2 for v,k in zip(p,('x_m','y_m','z_m'))));maximum_origin_range=max(maximum_origin_range,abs(norm-d));assert abs(norm-d)<=.001
        ck=(frame,sensor,mode);counts[ck]=counts.get(ck,0)+1
        if mode=='native':continue
        if mode=='individual':assert key not in pending;pending[key]=(p,d)
        else:
            a,ad=pending.pop(key);xyz=math.sqrt(sum((x-y)**2 for x,y in zip(a,p)));maximum_xyz=max(maximum_xyz,xyz);maximum_distance=max(maximum_distance,abs(ad-d));assert xyz<=.001 and abs(ad-d)<=.001;matched+=1
    assert not pending
    for frame in range(54):
        for sensor in sensors:assert counts.get((frame,sensor,'individual'),0)==counts.get((frame,sensor,'extension'),0)
    metrics={k:float(v) for k,v in next(rows(raw/'metrics.csv')).items()}
    assert metrics['max_xyz_m']<=.001 and metrics['max_distance_m']<=.001 and metrics['max_range_consistency_m']<=.001 and metrics['max_angle_error_deg']<=1e-4 and metrics['max_origin_error_m']<=.001 and metrics['max_replay_error']==0 and metrics['zero_sensor_checks']==10
    pairs=list(rows(raw/'pair-metrics.csv'));assert len([r for r in pairs if r['condition']=='zero'])==10 and len([r for r in pairs if r['condition']=='cpu'])==540
    receipt=json.loads((raw/'relay-receipt.json').read_text());automation=json.loads((raw/'automation/index.json').read_text(encoding='utf-8-sig'));assert receipt['passed'] and len(receipt['records'])==30 and automation['succeeded']==1 and automation['failed']==0
    return {'run':raw.name,'passed':True,'sensor_count':10,'cells':120,'scalar_angles':sum(g['n'] for g in groups.values()),'max_std_relative_error':max(d['relative_std_error'] for d in details),'max_mean_error_in_sigma':max(d['mean_error_in_sigma'] for d in details),'raw_matched_cpu_hits':matched,'raw_max_xyz_m':maximum_xyz,'raw_max_distance_m':maximum_distance,'raw_max_sensor_origin_range_error_m':maximum_origin_range,'metrics':metrics,'external_streams':30,'details':details,'scope':'actual Scene prototype; independent-native vs CPU statistics; individual/unified CPU exact logical pairing; no performance verdict'}


if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('raw',type=Path);raw=parser.parse_args().raw;result=analyze(raw)
    with (raw/'analysis.json').open('x',encoding='utf-8') as f:json.dump(result,f,indent=2)
    print(json.dumps({k:v for k,v in result.items() if k!='details'},indent=2))
