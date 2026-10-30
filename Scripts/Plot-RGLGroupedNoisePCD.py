"""Scientific plot of actual PCD data, on a common metric scale."""
import argparse,csv,json
from pathlib import Path
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt

p=argparse.ArgumentParser();p.add_argument('raw',type=Path);p.add_argument('output',type=Path);a=p.parse_args()
analysis=json.loads((a.raw/'grouped-analysis.json').read_text())
with (a.raw/'sensors.csv').open(encoding='utf-8-sig') as f:sensors={int(r['sensor']):r for r in csv.DictReader(f)}
groups=('A','B','C','Off');colors=('#20a6ce','#d97a18','#d8298a','#64748b');points={g:[[],[]] for g in groups};zmin=0.;zmax=0.
with (a.raw/'points.csv').open(encoding='utf-8-sig') as f:
    for r in csv.DictReader(f):
        if r['mode']!='extension':continue
        s=sensors[int(r['sensor'])];z=float(r['z_m']);zmin=min(zmin,z);zmax=max(zmax,z)
        if int(r['local_ray'])%5:continue
        g=s['group'];points[g][0].append(float(r['x_m'])-float(s['x_m']));points[g][1].append(z)
plt.rcParams['font.family']='Malgun Gothic';plt.rcParams['axes.unicode_minus']=False
fig,axes=plt.subplots(1,4,figsize=(16,7),sharex=True,sharey=True,layout='constrained')
sigmas={r['group']:r['configured_sigma_deg'] for r in analysis['groups']}
for ax,g,c in zip(axes,groups,colors):
    ax.scatter(*points[g],s=.6,alpha=.3,c=c,rasterized=True)
    sd=next(r['mean_sensor_z_m_std_m'] for r in analysis['pcd_footprints'] if r['mode']=='extension' and r['group']==g)
    ax.set_title((f'{g} · σH/V={sigmas[g]:g}°' if g!='Off' else 'Off · 노이즈 비활성')+f'\nPCD 높이 std 평균 {sd:.3f} m',color=c,fontsize=15)
    ax.set_xlim(-7,7);ax.set_ylim(zmin-.5,zmax+1);ax.grid(alpha=.2);ax.set_xlabel('센서 라인 기준 X (m)')
axes[0].set_ylabel('실제 PCD 높이 Z (m)')
fig.suptitle('표준편차 그룹별 실제 PCD 분포 · 통합 extension · 모든 패널 동일 축척',fontsize=20)
fig.supxlabel('54회 캡처 중 ray index 5개당 1개 표시. 통계는 전체 포인트 사용. Off의 기본 광선 패턴도 공간 분포를 가짐.',fontsize=11)
assert not a.output.exists();fig.savefig(a.output,dpi=150);plt.close(fig)
print(a.output)
