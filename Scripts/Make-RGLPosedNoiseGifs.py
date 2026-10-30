"""Encode genuine PIE renders and actual RViz screenshots, without altering point coordinates."""
import argparse,hashlib,json,zipfile
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont


def main():
    parser=argparse.ArgumentParser();parser.add_argument('raw',type=Path);raw=parser.parse_args().raw;out=raw/'gifs';out.mkdir(exist_ok=False)
    info=json.loads((raw/'manifest.json').read_text(encoding='utf-8-sig'));analysis=json.loads((raw/'analysis.json').read_text());capture=json.loads((raw/'rviz-capture.json').read_text());modes=('native','individual','extension')
    titles={'native':'개별 native · 센서별 σ','individual':'개별 extension · 센서별 σ','extension':'통합 extension · 센서별 σ'}
    font=ImageFont.truetype('C:/Windows/Fonts/malgunbd.ttf',22);small=ImageFont.truetype('C:/Windows/Fonts/malgun.ttf',15)
    manifest={'run':raw.name,'scenario':info['scenario'],'source':'real offscreen PIE and activated RViz window images','files':{}}
    def panel(path,title):
        source=Image.open(path).convert('RGB');assert source.width>=640 and source.height>=360
        canvas=Image.new('RGB',(640,540),'#101827');canvas.paste(source.resize((640,427),Image.Resampling.LANCZOS),(0,65));draw=ImageDraw.Draw(canvas)
        draw.text((10,5),title,font=font,fill='white');draw.text((10,37),'서로 다른 위치·pitch/yaw/roll · 10센서 · 실제 월드 좌표',font=small,fill='#cad5e9')
        draw.text((10,498),'S0~S9 σ = 0 / .01 / .03 / .1 / .25 / .5 / 1 / 2 / 3 / 5°',font=small,fill='#cad5e9');draw.text((10,520),'평균0° · 각도 전처리만 · 거리/hitpoint/발산0 · FIRST',font=small,fill='#cad5e9');return canvas
    def save(name,frames,durations):
        palette=frames[len(frames)//2].quantize(colors=128);encoded=[im.quantize(palette=palette,dither=Image.Dither.NONE) for im in frames]
        encoded[0].save(out/name,save_all=True,append_images=encoded[1:],loop=0,duration=durations,disposal=1,optimize=True)
        hashes=[]
        with Image.open(out/name) as gif:
            n=gif.n_frames
            for i in range(n):gif.seek(i);hashes.append(hashlib.sha256(gif.convert('RGB').tobytes()).hexdigest())
            assert n>=6 and len(set(hashes))>=3
            manifest['files'][name]={'frames':n,'unique_frames':len(set(hashes)),'size':list(gif.size),'bytes':(out/name).stat().st_size}
    for kind in ('PIE','RViz2'):
        series={m:[] for m in modes}
        if kind=='PIE':
            for mode in modes:
                for frame in range(10,54):
                    cloud=raw/f'posed-cloud-{mode}-{frame:03d}.png'
                    path=cloud if cloud.exists() else raw/f'posed-pie-{mode}-{frame:03d}.png'
                    canvas=panel(path,titles[mode])
                    if cloud.exists():
                        # Context inset is another real camera pass at the same viewpoint.
                        inset=Image.open(raw/f'posed-pie-{mode}-{frame:03d}.png').convert('RGB').resize((200,133),Image.Resampling.LANCZOS)
                        canvas.paste(inset,(430,70));ImageDraw.Draw(canvas).text((432,205),'실제 씬 / 본문: 점군 전용',font=small,fill='#cad5e9')
                    series[mode].append(canvas)
            durations=150
        else:
            for mode in modes:
                paths=[Path(r['file']) for r in capture['frames'] if r['mode']==mode];assert len(paths)>=6
                for p in paths:series[mode].append(panel(p,titles[mode]))
            times=[r['capturedAt'] for r in capture['frames'] if r['mode']=='native'];durations=[max(100,min(2000,b-a)) for a,b in zip(times,times[1:])]+[500]
        for mode in modes:save(f'{kind}_{mode}.gif',series[mode],durations)
        combined=[]
        for i in range(len(series['native'])):
            canvas=Image.new('RGB',(1920,605),'#101827')
            for col,mode in enumerate(modes):canvas.paste(series[mode][i],(640*col,0))
            draw=ImageDraw.Draw(canvas);draw.text((12,548),f"{info['scenario']} | {info['raysPerSensor']} rays/sensor × 10 | 개별CPU ↔ 통합CPU: XYZ최대 {analysis['metrics']['max_xyz_m']:.3g}m / 거리최대 {analysis['metrics']['max_distance_m']:.3g}m / hit집합·귀속·개수 일치",font=small,fill='#cad5e9')
            draw.text((12,573),'native/CPU는 서로 다른 난수 표본: 분포로 비교 · CPU 두 경로는 같은 seed/입력/key · 표시 TF 이동 없음 · 성능 판정 자료 아님',font=small,fill='#cad5e9');combined.append(canvas)
        save(f'{kind}_comparison.gif',combined,durations);combined[len(combined)//2].save(out/f'{kind}_preview.png')
    (out/'manifest.json').write_text(json.dumps(manifest,indent=2,ensure_ascii=False),encoding='utf-8')
    (out/'README.txt').write_text('Columns: individual native / individual CPU extension / unified CPU extension.\nAll sensors have different physical translation and pitch/yaw/roll; no display TF offset.\nPIE glyph size: plane 7cm; final StreetCanyon 50cm. Glyphs are not registered in RGL Scene.\nWhen posed-cloud files exist, main PIE panel is a genuine cloud-only pass, inset shows same-camera scene context.\nRViz color uses display intensity=sensor ID; source physical intensity/XYZ is unchanged.\nRViz aggregation uses latest sensor messages, sequential windows, no synchronization/performance claim.\n',encoding='utf-8')
    with zipfile.ZipFile(raw/'Posed_Noise_GIFs_and_Results.zip','x',compression=zipfile.ZIP_DEFLATED) as archive:
        for p in out.iterdir():archive.write(p,'gifs/'+p.name)
        for name in ('analysis.json','metrics.csv','summary.csv','sensors.csv','pair-metrics.csv','relay-receipt.json','manifest.json'):archive.write(raw/name,name)
    print(json.dumps(manifest,indent=2,ensure_ascii=False))


if __name__=='__main__':main()
