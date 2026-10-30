"""Encode full-layout PIE and live RViz2 comparison media from the three-case run."""
import argparse, hashlib, json, subprocess
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFont

MODES=('individual-rgl','unified-rgl','unified-preprocess')
TITLES=('개별 RGL · 센서별 σ','통합 RGL · 공통 σ=0.1°','통합 전처리 · 센서별 σ')
BG='#121824'

def main():
    ap=argparse.ArgumentParser(); ap.add_argument('raw',type=Path); a=ap.parse_args(); raw=a.raw
    analysis=json.loads((raw/'three-case-analysis.json').read_text(encoding='utf-8'))
    manifest=json.loads((raw/'manifest.json').read_text(encoding='utf-8-sig'))
    capture=json.loads((raw/'rviz-capture.json').read_text(encoding='utf-8'))
    assert analysis['passed'] and len(capture['frames'])>=18*3
    out=raw/'three-case-media-v2'; out.mkdir(exist_ok=False)
    ffmpeg=Path(__file__).resolve().parents[1]/'.media-tools/imageio_ffmpeg/binaries/ffmpeg-win-x86_64-v7.1.exe'
    assert ffmpeg.is_file(), f'missing ffmpeg: {ffmpeg}'
    title_font=ImageFont.truetype('C:/Windows/Fonts/malgunbd.ttf',24)
    font=ImageFont.truetype('C:/Windows/Fonts/malgun.ttf',17)
    tiny=ImageFont.truetype('C:/Windows/Fonts/malgun.ttf',15)
    audit={'run':raw.name,'source':'headless PIE and actual RViz2 windows during live PIE ROS2 publication','cases':list(MODES),'rviz_no_replay':True,'pie_display_adjustment':'display-only palette mapping to RViz #121824/group colors and 4x contrast; original XYZ, ray hits, and noise samples unchanged','files':{}}
    palette={(207,214,230):(18,24,36),(232,235,34):(255,236,0),(232,24,34):(255,62,68),(21,109,245):(0,174,255),(21,24,34):(220,226,238),(81,88,106):(137,151,174),(232,235,245):(245,247,255)}
    def match_pie_to_rviz(image):
        src=np.asarray(image.convert('RGB'),dtype=np.uint8).copy(); flat=src.reshape(-1,3)
        for old,new in palette.items(): flat[np.all(flat==old,axis=1)]=new
        adjusted=np.clip(np.array([18,24,36],dtype=np.float32)+(src.astype(np.float32)-np.array([18,24,36],dtype=np.float32))*4.0+.5,0,255).astype(np.uint8)
        return Image.fromarray(adjusted,'RGB')
    def render(kind,index,n):
        canvas=Image.new('RGB',(1920,650),BG); draw=ImageDraw.Draw(canvas)
        for col,(mode,title) in enumerate(zip(MODES,TITLES)):
            x=640*col; draw.text((x+12,6),title,font=title_font,fill='white')
            if kind=='PIE':
                path=raw/f'posed-cloud-{mode}-{index+10:03d}.png'
            else:
                rows=[r for r in capture['frames'] if r['mode']==mode]
                path=Path(rows[index]['file'])
            assert path.is_file(), path
            with Image.open(path) as src:
                view=src.convert('RGB')
                if kind=='PIE': view=match_pie_to_rviz(view)
                thumb=view.resize((640,480),Image.Resampling.LANCZOS)
            canvas.paste(thumb,(x,40))
        draw.text((14,530),'StreetCanyon · 10센서 · 기존 360° 광선(72×17=1,224 rays/sensor) · range 0.01–100 m',font=font,fill='#d7e0ed')
        draw.text((14,555),'A: S0–S2 σ=0.1° · B: S3–S5 σ=3° · C: S6–S8 σ=10° · S9: noise OFF',font=font,fill='#d7e0ed')
        draw.text((14,580),'평균 0° · 각도 ray 노이즈만 · 발산/거리/hitpoint 노이즈 미적용 · 표시 5px · RViz 배경 #121824',font=tiny,fill='#d7e0ed')
        draw.text((14,610),'통합 RGL은 기존 공통 σ=0.1° API 경로이며 센서별 σ 보존 조건이 아님 · 성능 판정용 자료 아님',font=tiny,fill='#d7e0ed')
        draw.text((1760,610),f'{kind} {index+1:02d}/{n:02d}',font=font,fill='#00d4ff')
        return canvas
    def encode(kind,n):
        frames=[render(kind,i,n) for i in range(n)]
        gif=out/f'{kind}_three_case_comparison.gif'; frames[0].save(gif,save_all=True,append_images=frames[1:],duration=200,loop=0,disposal=2,optimize=False)
        with Image.open(gif) as check:
            assert check.n_frames==n and check.info.get('loop')==0
            digests=[]
            for i in range(n): check.seek(i); digests.append(hashlib.sha256(check.convert('RGB').tobytes()).hexdigest())
            assert len(set(digests))>=3
        mp4=out/f'{kind}_three_case_comparison.mp4'; seq=out/(kind.lower()+'-frames'); seq.mkdir()
        for i,frame in enumerate(frames): frame.save(seq/f'{i:04d}.png')
        subprocess.run([str(ffmpeg),'-hide_banner','-loglevel','error','-y','-framerate','5','-i',str(seq/'%04d.png'),'-an','-c:v','libx264','-crf','18','-pix_fmt','yuv420p','-movflags','+faststart',str(mp4)],check=True)
        decoded=subprocess.run([str(ffmpeg),'-hide_banner','-loglevel','error','-i',str(mp4),'-map','0:v:0','-f','framemd5','-'],capture_output=True,text=True,check=True)
        records=[line for line in decoded.stdout.splitlines() if line and not line.startswith('#')]
        assert len(records)==n and len({line.split(',')[-1].strip() for line in records})>=3
        audit['files'][kind]={'frames':n,'fps':5,'seconds':n/5,'size':[1920,650],'gif_bytes':gif.stat().st_size,'mp4_bytes':mp4.stat().st_size,'decoded_mp4_frames':len(records),'distinct_frames':len(set(digests))}
        print(f'MEDIA_PASSED {kind} {n} frames',flush=True)
    encode('PIE',44)
    encode('RViz2',min(sum(r['mode']==m for r in capture['frames']) for m in MODES))
    with (out/'media-qa.json').open('x',encoding='utf-8') as f: json.dump(audit,f,indent=2,ensure_ascii=False)
    print(json.dumps(audit,indent=2,ensure_ascii=False))
if __name__=='__main__': main()
