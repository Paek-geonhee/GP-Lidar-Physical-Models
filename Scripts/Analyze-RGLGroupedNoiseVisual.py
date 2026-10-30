"""Additional grouped331 checks on the same raw headless PIE experiment."""
import argparse,csv,hashlib,importlib.util,json,statistics
from collections import defaultdict
from pathlib import Path

def main():
    parser=argparse.ArgumentParser();parser.add_argument('raw',type=Path);raw=parser.parse_args().raw
    spec=importlib.util.spec_from_file_location('posed_analysis',Path(__file__).with_name('Analyze-RGLPosedNoiseVisual.py'))
    module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
    result=module.analyze(raw)
    manifest=json.loads((raw/'manifest.json').read_text(encoding='utf-8-sig'))
    assert manifest['noiseProfile']=='grouped331'
    assert manifest['sigmasDegrees']==[.1,.1,.1,3,3,3,10,10,10,0]
    sensors=list(module.rows(raw/'sensors.csv'));assert len(sensors)==10
    for s in sensors:
        i=int(s['sensor']);assert s['group']==('A' if i<3 else 'B' if i<6 else 'C' if i<9 else 'Off')
        assert int(s['noise_enabled'])==(i!=9)
        assert abs(float(s['sigma_deg'])-manifest['sigmasDegrees'][i])<1e-6
    off=defaultdict(list);spatial={};bounds={}
    for r in module.rows(raw/'points.csv'):
        if int(r['sensor'])==9:off[(r['mode'],int(r['frame']))].append(tuple(r[k] for k in ('local_ray','x_m','y_m','z_m','distance_m')))
        mode=r['mode'];sensor=int(r['sensor']);g=sensors[sensor]['group'];b=bounds.setdefault((mode,g),{'min_x_m':float('inf'),'max_x_m':float('-inf'),'points':0})
        b['min_x_m']=min(b['min_x_m'],float(r['x_m']));b['max_x_m']=max(b['max_x_m'],float(r['x_m']));b['points']+=1
        for axis in ('x_m','y_m','z_m'):
            v=float(r[axis]);st=spatial.setdefault((mode,sensor,axis),[0,0.,0.]);st[0]+=1;delta=v-st[1];st[1]+=delta/st[0];st[2]+=delta*(v-st[1])
    stable={}
    for mode in ('native','individual','extension'):
        captures=[off[(mode,i)] for i in range(54)];assert all(captures)
        hashes=[hashlib.sha256(repr(sorted(c)).encode()).hexdigest() for c in captures]
        assert len(set(hashes))==1
        stable[mode]={'captures':54,'unique_point_sets':1,'points_per_capture':len(captures[0])}
    groups=[]
    for g,indices in [('A',range(3)),('B',range(3,6)),('C',range(6,9)),('Off',[9])]:
        row={'group':g,'sensors':','.join('S'+str(i) for i in indices),'configured_sigma_deg':manifest['sigmasDegrees'][list(indices)[0]],'noise_enabled':g!='Off'}
        for mode in ('native','extension'):
            for axis,label in enumerate(('H','V')):
                values=[d['std'] for d in result['details'] if d['sensor'] in indices and d['mode']==mode and d['axis']==axis]
                row[f'{mode}_{label}_std_mean_deg']=statistics.mean(values)
                row[f'{mode}_{label}_std_min_deg']=min(values);row[f'{mode}_{label}_std_max_deg']=max(values)
        cells=[d for d in result['details'] if d['sensor'] in indices]
        row['cells_passed']=len(cells);row['max_std_relative_error_percent']=100*max(d['relative_std_error'] for d in cells)
        row['max_mean_error_in_sigma']=max(d['mean_error_in_sigma'] for d in cells)
        groups.append(row)
    receipt=json.loads((raw/'relay-receipt.json').read_text());assert len(receipt['display_groups'])==12 and receipt['passed']
    footprints=[];gaps=[]
    for mode in ('native','individual','extension'):
        for group in ('A','B','C','Off'):
            ids=[int(s['sensor']) for s in sensors if s['group']==group];b=bounds[mode,group]
            footprints.append({'mode':mode,'group':group,**b,**{f'mean_sensor_{axis}_std_m':statistics.mean((spatial[mode,s,axis][2]/(spatial[mode,s,axis][0]-1))**.5 for s in ids) for axis in ('x_m','y_m','z_m')}})
        for left,right in [('A','B'),('B','C'),('C','Off')]:gaps.append({'mode':mode,'left':left,'right':right,'observed_x_gap_m':bounds[mode,right]['min_x_m']-bounds[mode,left]['max_x_m']})
    if manifest.get('sensorLayout')=='separated-lines':
        xs=(-82.5,-7.5,67.5,127.5)
        for s in sensors:
            i=int(s['sensor']);g=i//3 if i<9 else 3
            assert float(s['x_m'])==xs[g] and float(s['z_m'])==2.5
            assert float(s['y_m'])==(0 if i==9 else 6-(i%3)*6)
            assert [float(s[k]) for k in ('pitch_deg','yaw_deg','roll_deg')]==[0.,90.,0.]
    if manifest.get('sensorLayout')=='grid-360':
        xs=(-82.5,-7.5,67.5,-145.)
        assert manifest['rayPattern']=='original360: 72 yaw -180..175 step5 degrees x17 pitch -16..16 step2 degrees'
        assert manifest['rayRangeMeters']==[.01,100]
        assert int(sensors[0]['rays'])==1224
        for s in sensors:
            i=int(s['sensor']);g=i//3 if i<9 else 3
            assert float(s['x_m'])==xs[g]
            assert float(s['y_m'])==(-145. if i==9 else 75.-(i%3)*75.)
            assert float(s['z_m'])==2.5 and [float(s[k]) for k in ('pitch_deg','yaw_deg','roll_deg')]==[0.,0.,0.]
        manifest['rayPatternVerified']=True
        manifest['sensorLayoutVerified']=True
    result.update(noise_profile='grouped331',sensor_layout=manifest.get('sensorLayout'),groups=groups,off_point_sets=stable,pcd_footprints=footprints,observed_group_x_gaps=gaps,ray_pattern_verified=bool(manifest.get('rayPatternVerified')),sensor_layout_verified=bool(manifest.get('sensorLayoutVerified')))
    with (raw/'grouped-analysis.json').open('x',encoding='utf-8') as f:json.dump(result,f,ensure_ascii=False,indent=2)
    with (raw/'group-statistics.csv').open('x',encoding='utf-8-sig',newline='') as f:
        w=csv.DictWriter(f,fieldnames=list(groups[0]));w.writeheader();w.writerows(groups)
    with (raw/'pcd-footprints.csv').open('x',encoding='utf-8-sig',newline='') as f:
        w=csv.DictWriter(f,fieldnames=list(footprints[0]));w.writeheader();w.writerows(footprints)
    print(json.dumps({k:v for k,v in result.items() if k!='details'},ensure_ascii=False,indent=2))
if __name__=='__main__':main()
