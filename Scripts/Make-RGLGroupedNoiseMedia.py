"""Encode original PIE group camera passes and real RViz window captures."""
import argparse,hashlib,json,subprocess,zipfile
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont

def main():
    p=argparse.ArgumentParser();p.add_argument('raw',type=Path);p.add_argument('--output',type=Path,required=True);args=p.parse_args();raw=args.raw;out=args.output
    out.mkdir(parents=True,exist_ok=False)
    info=json.loads((raw/'manifest.json').read_text(encoding='utf-8-sig'));a=json.loads((raw/'grouped-analysis.json').read_text());assert a['passed'] and info['noiseProfile']=='grouped331' and info['sensorLayout']=='separated-lines'
    capture=json.loads((raw/'rviz-capture.json').read_text());modes=('native','individual','extension')
    titles={'native':'개별 native','individual':'개별 extension','extension':'통합 extension'}
    labels={'A':'A · S0–S2 · σH/V=0.1°','B':'B · S3–S5 · σH/V=3°','C':'C · S6–S8 · σH/V=10°','Off':'Off · S9 · Noise 비활성'}
    colors={'A':'#40d7ff','B':'#ffaf41','C':'#ff41b9','Off':'#e6f2ff'}
    font=ImageFont.truetype('C:/Windows/Fonts/malgunbd.ttf',24);small=ImageFont.truetype('C:/Windows/Fonts/malgun.ttf',18)
    ffmpeg=Path(__file__).resolve().parents[1]/'.media-tools/imageio_ffmpeg/binaries/ffmpeg-win-x86_64-v7.1.exe'
    assert ffmpeg.exists()
    audit={'run':raw.name,'display_fps':5,'original_capture_timing_preserved':False,'scope':'display playback only; source XYZ/pose unchanged; sigma is standard deviation, not maximum angle; actual Scene prototype, not runtime performance','files':{}}
    def stamp(canvas,index,n):
        draw=ImageDraw.Draw(canvas);y=canvas.height-44
        draw.text((12,y),'표시용 5fps · 센서 성능/원본 캡처 간격과 다름',font=small,fill='white')
        draw.text((canvas.width-220,y),f'FRAME {index+1:02d}/{n:02d}',font=font,fill='#40d7ff')
        draw.rectangle((0,canvas.height-6,int(canvas.width*(index+1)/n)-1,canvas.height-1),fill='#40d7ff')
        return canvas
    def encode(name,frames):
        palette=frames[len(frames)//2].quantize(colors=256,dither=Image.Dither.NONE)
        encoded=[im.quantize(palette=palette,dither=Image.Dither.NONE) for im in frames]
        gif=out/(name+'.gif');encoded[0].save(gif,save_all=True,append_images=encoded[1:],duration=200,loop=0,disposal=2,optimize=False)
        with Image.open(gif) as g:
            assert g.n_frames==len(frames) and g.info['loop']==0
            for i,expected in enumerate(encoded):
                g.seek(i);assert g.info['duration']==200 and g.disposal_method==2
                assert g.convert('RGB').tobytes()==expected.convert('RGB').tobytes()
        video=out/(name+'.mp4')
        subprocess.run([str(ffmpeg),'-hide_banner','-loglevel','error','-i',str(gif),'-an','-c:v','libx264','-crf','18','-pix_fmt','yuv420p','-r','5','-movflags','+faststart',str(video)],check=True)
        decode=subprocess.run([str(ffmpeg),'-hide_banner','-loglevel','error','-i',str(video),'-map','0:v:0','-f','framemd5','-'],capture_output=True,text=True,check=True)
        records=[l for l in decode.stdout.splitlines() if l and not l.startswith('#')];assert len(records)==len(frames) and len(set(l.split(',')[-1].strip() for l in records))==len(frames)
        frames[len(frames)//2].save(out/(name+'_preview.png'))
        audit['files'][name]={'frames':len(frames),'size':frames[0].size,'seconds':len(frames)/5,'gif_bytes':gif.stat().st_size,'mp4_bytes':video.stat().st_size,'all_frames_decoded_and_distinct':True}
        print('MEDIA_PASSED',name,len(frames),flush=True)
    def comparison(kind,group=None):
        n=44 if kind=='PIE' else min(sum(r['mode']==m for r in capture['frames']) for m in modes)
        result=[]
        for i in range(n):
            canvas=Image.new('RGB',(1920,630),'#101827');draw=ImageDraw.Draw(canvas)
            for col,m in enumerate(modes):
                x=col*640;draw.text((x+10,5),titles[m],font=font,fill='white')
                if kind=='PIE':
                    source=raw/(f'posed-group-{group}-{m}-{i+10:03d}.png' if group else f'posed-cloud-{m}-{i+10:03d}.png')
                else:source=Path([r for r in capture['frames'] if r['mode']==m][i]['file'])
                with Image.open(source) as im:canvas.paste(im.convert('RGB').resize((640,427),Image.Resampling.LANCZOS),(x,45))
            draw.text((12,483),labels[group] if group else 'A(S0–S2) σ0.1° 청록 / B(S3–S5) σ3° 주황 / C(S6–S8) σ10° 분홍 / S9 Off 흰색',font=font,fill=colors[group] if group else 'white')
            draw.text((12,526),'StreetCanyon · 실제 4개 센서 라인 · 기본 H/V±0.1° ×1224ray/sensor · Angular-ray만 · 평균0° · 거리/hitpoint/발산0',font=small,fill='#cad5e9')
            draw.text((12,553),'동일 CPU 입력의 개별/통합 ray별 정합성은 원시 데이터로 검증 · native/CPU는 서로 다른 난수 표본',font=small,fill='#cad5e9')
            result.append(stamp(canvas,i,n))
        return result
    encode('PIE_comparison',comparison('PIE'))
    encode('RViz2_comparison',comparison('RViz2'))
    for group in labels:encode('PIE_group_'+group+'_comparison',comparison('PIE',group))
    grid=[]
    for i in range(44):
        canvas=Image.new('RGB',(1440,1520),'#101827');draw=ImageDraw.Draw(canvas)
        for col,m in enumerate(modes):draw.text((col*480+10,12),titles[m],font=font,fill='white')
        draw.text((12,42),'각 행 실제 PIE 확대 · 가로40m 동일 축척 · 점 표시구 지름5cm · XYZ 이동 없음',font=small,fill='#cad5e9')
        for row,group in enumerate(labels):
            y=70+row*350;draw.text((12,y),labels[group],font=font,fill=colors[group])
            for col,m in enumerate(modes):
                with Image.open(raw/f'posed-group-{group}-{m}-{i+10:03d}.png') as im:canvas.paste(im.convert('RGB').resize((480,320),Image.Resampling.LANCZOS),(col*480,y+28))
        grid.append(stamp(canvas,i,44))
    encode('PIE_groups_comparison',grid)
    with (raw/'grouped-media-qa.json').open('x',encoding='utf-8') as f:json.dump(audit,f,ensure_ascii=False,indent=2)
    archive=out.with_suffix('.zip')
    with zipfile.ZipFile(archive,'x',compression=zipfile.ZIP_DEFLATED) as z:
        for file in sorted(out.iterdir()):z.write(file,file.name)
    with zipfile.ZipFile(archive) as z:assert z.testzip() is None
    print('GROUPED_MEDIA_QA_PASSED',len(audit['files']),archive,flush=True)
if __name__=='__main__':main()
