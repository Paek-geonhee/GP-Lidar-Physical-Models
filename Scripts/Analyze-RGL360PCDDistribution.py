"""Compare each noisy 360-degree PCD against the actual same-ray zero-noise baseline."""
import argparse,csv,json,math,statistics
from collections import defaultdict
from pathlib import Path

GROUPS={'A':range(3),'B':range(3,6),'C':range(6,9),'Off':(9,)}
MODES=('native','individual','extension')

def read_rows(path):
    with path.open(encoding='utf-8-sig',newline='') as f:
        yield from csv.DictReader(f)

def main():
    p=argparse.ArgumentParser();p.add_argument('raw',type=Path);p.add_argument('--output-dir',type=Path,required=True);a=p.parse_args()
    raw,out=a.raw,a.output_dir
    assert not (out/'grid360-pcd-displacement.json').exists()
    baseline={}
    for r in read_rows(raw/'zero-points.csv'):
        s,ray=int(r['sensor']),int(r['local_ray'])
        baseline[s,ray]=tuple(float(r[k]) for k in ('x_m','y_m','z_m'))
    vectors=defaultdict(list);matched=defaultdict(int);observed=defaultdict(int)
    with (raw/'sensors.csv').open(encoding='utf-8-sig',newline='') as f:sensors={int(r['sensor']):r for r in csv.DictReader(f)}
    for r in read_rows(raw/'points.csv'):
        m=r['mode'];s=int(r['sensor']);ray=int(r['local_ray']);g=sensors[s]['group'];key=m,g
        observed[key]+=1
        pnt=tuple(float(r[k]) for k in ('x_m','y_m','z_m'))
        ref=baseline.get((s,ray))
        if ref is not None:
            d=math.dist(pnt,ref);vectors[key].append(d);matched[key]+=1
    frames=54;rows=[]
    for mode in MODES:
        for group,ids in GROUPS.items():
            key=mode,group
            n=len(vectors[key]);vals=sorted(vectors[key])
            quant=lambda q: vals[min(n-1,math.ceil(q*n)-1)] if n else 0.
            baseline_rays=len(ids)*frames*1224
            base_hits=sum(1 for (s,_) in baseline if s in ids)
            rows.append({'mode':mode,'group':group,'configured_sigma_deg':{'A':.1,'B':3.,'C':10.,'Off':0.}[group],
                'sensor_captures':len(ids)*frames,'input_rays':baseline_rays,'zero_noise_hits_per_capture_sum':base_hits*frames,
                'noisy_hits':observed[key],'same_ray_hit_matches':n,'same_ray_match_fraction':n/(baseline_rays or 1),
                'matched_xyz_displacement_median_m':statistics.median(vals) if n else 0.,
                'matched_xyz_displacement_p95_m':quant(.95),'matched_xyz_displacement_mean_m':statistics.mean(vals) if n else 0.,
                'matched_xyz_displacement_max_m':max(vals,default=0.),
                'nonzero_matched_xyz_displacements':sum(v>1e-6 for v in vals)})
    off=[r for r in rows if r['group']=='Off']
    assert all(r['matched_xyz_displacement_max_m']<=1e-6 and r['same_ray_hit_matches']==r['noisy_hits'] for r in off)
    assert all(r['matched_xyz_displacement_p95_m']>0 for r in rows if r['group'] in ('A','B','C'))
    summary={'run':raw.name,'passed':True,'baseline':'one actual zero-noise scan, exact sensor/local ray IDs; no XYZ color/pose changes',
             'capture_count':frames,'ray_spec':'360 degree horizontal sweep: 72 rays -180..175 step5; 17 vertical rays -16..16 step2; range 0.01..100 m',
             'meaning':'same-ray hit XYZ displacement includes any different surface hit caused by ray perturbation; it is not angular standard deviation',
             'results':rows}
    with (out/'grid360-pcd-displacement.json').open('x',encoding='utf-8') as f:json.dump(summary,f,ensure_ascii=False,indent=2)
    with (out/'grid360-pcd-displacement.csv').open('x',encoding='utf-8-sig',newline='') as f:
        w=csv.DictWriter(f,fieldnames=list(rows[0]));w.writeheader();w.writerows(rows)
    import matplotlib
    matplotlib.use('Agg')
    import matplotlib.pyplot as plt
    plt.rcParams['font.family']='Malgun Gothic';plt.rcParams['axes.unicode_minus']=False
    colors={'A':'#c9aa00','B':'#df2525','C':'#168fc3','Off':'#151515'}
    fig,axes=plt.subplots(1,3,figsize=(16,5),sharey=True,layout='constrained')
    for ax,mode in zip(axes,MODES):
        for g in GROUPS:
            vals=sorted(vectors[mode,g])
            if g=='Off':
                ax.plot([0,0],[0,1],color=colors[g],lw=2,label='Off · σ=0°')
                continue
            y=[(i+1)/len(vals) for i in range(len(vals))]
            ax.plot(vals,y,color=colors[g],lw=2,label=f'{g} · σ={".1" if g=="A" else "3" if g=="B" else "10"}°')
        ax.set_xscale('symlog',linthresh=.01,linscale=.8);ax.set_xlim(0,300);ax.set_ylim(0,1)
        ax.grid(alpha=.22);ax.set_title({'native':'개별 native','individual':'개별 extension','extension':'통합 extension'}[mode]);ax.set_xlabel('동일 ray · zero 기준 XYZ 거리차 (m)')
        ax.legend(loc='lower right',fontsize=8)
    axes[0].set_ylabel('누적 비율');fig.suptitle('StreetCanyon 360° PCD · 동일 ray의 실제 zero-noise hit 대비 위치 변화',fontsize=15)
    fig.savefig(out/'PCD_Displacement_From_Zero.png',dpi=160);plt.close(fig)
    print(json.dumps({'passed':True,'run':raw.name,'results':rows},ensure_ascii=False,indent=2))
if __name__=='__main__':main()
