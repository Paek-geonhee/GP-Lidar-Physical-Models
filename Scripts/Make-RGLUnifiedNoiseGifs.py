"""Real PIE/RViz frames: rows are sensors; columns are reference/common/unified CPU."""
import argparse,csv,hashlib,json,zipfile
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont


def main():
    parser=argparse.ArgumentParser();parser.add_argument('raw',type=Path);args=parser.parse_args()
    raw=args.raw;out=raw/'gifs'
    if out.exists() and any(out.iterdir()):
        raise FileExistsError(f'Output is not empty: {out}')
    out.mkdir(exist_ok=True)
    modes=('reference','common','extension');sigmas=(0,.01,1,5)
    colors=('#e6f2ff','#40d7ff','#ffaf41','#ff41b9')
    title={'reference':'개별 native 기준선','common':'통합 native · 공통 설정','extension':'통합 extension · 센서별 설정'}
    subtitle={'reference':'4 graphs / 개별 σ','common':'1 graph / 모두 σ=0.10°','extension':'1 graph / 센서별 σ 보존'}
    font=ImageFont.truetype('C:/Windows/Fonts/malgunbd.ttf',20)
    small=ImageFont.truetype('C:/Windows/Fonts/malgun.ttf',15)
    counts={}
    with (raw/'unified-visual-points.csv').open(encoding='utf-8-sig') as file:
        for row in csv.DictReader(file):
            key=(int(row['frame']),row['mode'],int(row['sensor']));counts[key]=counts.get(key,0)+1
    recording=json.loads((raw/'rviz-capture.json').read_text())
    native_times=[r['capturedAt'] for r in recording['frames'] if r['mode']=='reference']
    delays=[max(100,min(2000,b-a)) for a,b in zip(native_times,native_times[1:])]+[500]
    manifest={'run':raw.name,'modes':list(modes),'sigmas':list(sigmas),'common_applied_sigma':.1,'files':{},'scope':'real display evidence; common native is a heterogeneous-profile limitation diagnostic'}

    def save(name,frames,delay):
        # Fixed palette avoids frame-to-frame color palette flicker; standard GIF quantization only.
        palette=frames[len(frames)//2].quantize(colors=128)
        encoded=[frame.quantize(palette=palette,dither=Image.Dither.NONE) for frame in frames]
        encoded[0].save(out/name,save_all=True,append_images=encoded[1:],duration=delay,loop=0,optimize=True,disposal=1)
        with Image.open(out/name) as gif:
            assert gif.n_frames>=3
            for i in (0,gif.n_frames//2,gif.n_frames-1):gif.seek(i);gif.convert('RGB').load()
            manifest['files'][name]={'frames':gif.n_frames,'size':list(gif.size),'bytes':(out/name).stat().st_size}

    pies={mode:[] for mode in modes}
    for frame in range(10,54):
        for mode in modes:
            canvas=Image.new('RGB',(400,1110),'#0d1422');draw=ImageDraw.Draw(canvas)
            draw.text((10,5),title[mode],font=font,fill='#ffffff');draw.text((10,31),subtitle[mode],font=small,fill='#c0cee0')
            for sensor,sigma in enumerate(sigmas):
                y=65+sensor*260
                used=.1 if mode=='common' else sigma
                draw.text((10,y),f'S{sensor} 요구 σ={sigma:g}° / 적용 {used:g}°',font=small,fill=colors[sensor])
                path=raw/f'unified-pie-{mode}-s{sensor}-{frame:03d}.png'
                image=Image.open(path).convert('RGB').resize((400,225),Image.Resampling.LANCZOS)
                canvas.paste(image,(0,y+26))
                draw.text((275,y+226),f'{counts[frame,mode,sensor]} hits',font=small,fill=colors[sensor])
            pies[mode].append(canvas)
    for mode in modes:save(f'PIE_{mode}.gif',pies[mode],125)
    comparison=[]
    for i in range(44):
        canvas=Image.new('RGB',(1200,1160),'#0d1422')
        for column,mode in enumerate(modes):canvas.paste(pies[mode][i],(column*400,0))
        ImageDraw.Draw(canvas).text((10,1118),'4센서 × 561 rays = 2,244 rays / 평균 0° / 발산·거리·hitpoint noise 없음 / 동일 물리 pose',font=small,fill='#c0cee0')
        ImageDraw.Draw(canvas).text((10,1139),'PIE 실제 오프스크린 카메라 · 위에서 S0/S1/S2/S3 · 다른 난수 표본 · 표시 구 지름 6cm',font=small,fill='#c0cee0')
        comparison.append(canvas)
    save('PIE_unified_comparison.gif',comparison,125);comparison[20].save(out/'PIE_preview.png')

    rviz={mode:[] for mode in modes}
    for mode in modes:
        sources=sorted((raw/'rviz-frames').glob(f'{mode}-*.jpg'))
        assert len(sources)>=20
        assert len({hashlib.sha256(p.read_bytes()).digest() for p in sources})>=3
        for path in sources:
            original=Image.open(path).convert('RGB');assert original.width>=640 and original.height>=360
            image=original.resize((700,420),Image.Resampling.LANCZOS)
            canvas=Image.new('RGB',(700,515),'#0d1422');canvas.paste(image,(0,65));draw=ImageDraw.Draw(canvas)
            draw.text((12,6),title[mode],font=font,fill='#ffffff');draw.text((12,32),subtitle[mode],font=small,fill='#c0cee0')
            draw.text((12,488),'실제 RViz2 · 4개 센서는 표시 TF로만 분리 · 계산 좌표 동일',font=small,fill='#c0cee0')
            rviz[mode].append(canvas)
        save(f'RViz2_{mode}.gif',rviz[mode],delays)
    combined=[]
    for i in range(len(rviz['reference'])):
        canvas=Image.new('RGB',(2100,565),'#0d1422')
        for col,mode in enumerate(modes):canvas.paste(rviz[mode][i],(col*700,0))
        draw=ImageDraw.Draw(canvas)
        draw.text((12,522),'S0 흰색 σ0° | S1 청록 σ0.01° | S2 주황 σ1° | S3 분홍 σ5° · 공통 native는 네 센서 모두 실제 σ0.10°',font=small,fill='#c0cee0')
        draw.text((12,545),'RViz 창 순차 캡처 · 동일 좌표의 센서를 표시용 TF로 가로 분리 · 통계·성능 판정은 원시 결과로 별도 수행',font=small,fill='#c0cee0')
        combined.append(canvas)
    save('RViz2_unified_comparison.gif',combined,delays);combined[len(combined)//2].save(out/'RViz2_preview.png')
    (out/'manifest.json').write_text(json.dumps(manifest,indent=2,ensure_ascii=False),encoding='utf-8')
    (out/'README.txt').write_text('Columns: individual-native reference / unified-native common sigma 0.10 diagnostic / unified-CPU per-sensor extension.\nSensors: S0=0, S1=.01, S2=1, S3=5 degrees, H and V, mean zero.\nOne 2244-ray GPU raytrace per unified condition. All body poses co-located identity.\nPIE rows: S0 to S3. RViz: colors identify sensors; TF only separates the display.\nPhysical source XYZ is unchanged. Not a production adapter/performance verdict.\n',encoding='utf-8')
    with zipfile.ZipFile(raw/'Unified_Extreme_Noise_GIFs.zip','x',compression=zipfile.ZIP_DEFLATED) as archive:
        for p in out.iterdir():archive.write(p,p.name)
        for name in ('profile-summary.csv','mapping-metrics.csv','analysis.json','relay-receipt.json'):archive.write(raw/name,name)
    print(json.dumps(manifest,indent=2,ensure_ascii=False))


if __name__=='__main__':main()
