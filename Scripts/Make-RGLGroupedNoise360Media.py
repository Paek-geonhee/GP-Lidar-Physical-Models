"""Create uncropped full-layout comparison GIF/MP4 from the 360-degree group run."""
import argparse,hashlib,json,subprocess,zipfile
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw,ImageFont

RVIZ_BG=np.array([18,24,36],dtype=np.float32)
DISPLAY_REMAP={
    (207,214,230):(18,24,36),
    (232,235,34):(255,236,0),
    (232,24,34):(255,62,68),
    (21,109,245):(0,174,255),
    (21,24,34):(220,226,238),
    (81,88,106):(137,151,174),
    (232,235,245):(245,247,255),
}

def match_rviz_background(image):
    """Recompose antialiased PIE colors over RViz's #121824 background.

    This changes display colors only; points, hit selection, and noise stay intact.
    """
    src=np.asarray(image.convert('RGB'),dtype=np.uint8).copy()
    packed=(src[...,0].astype(np.uint32)<<16)|(src[...,1].astype(np.uint32)<<8)|src[...,2]
    dst=src.reshape(-1,3)
    flat=packed.reshape(-1)
    for old,new in DISPLAY_REMAP.items():
        key=(old[0]<<16)|(old[1]<<8)|old[2]
        mask=flat==key
        dst[mask]=new
    return Image.fromarray(src,'RGB')

def boost_rviz_content(image, gain=4.0):
    """Raise antialiased PCD contrast after downscaling without moving points."""
    src=np.asarray(image.convert('RGB'),dtype=np.float32)
    out=RVIZ_BG+(src-RVIZ_BG)*gain
    return Image.fromarray(np.clip(out+.5,0,255).astype(np.uint8),'RGB')

def main():
    p=argparse.ArgumentParser();p.add_argument('raw',type=Path);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
    raw,out=a.raw,a.output
    out.mkdir(parents=True,exist_ok=False)
    info=json.loads((raw/'manifest.json').read_text(encoding='utf-8-sig'))
    analysis=json.loads((raw/'grouped-analysis.json').read_text(encoding='utf-8'))
    capture_path=raw/'rviz-capture.json'
    capture=json.loads(capture_path.read_text(encoding='utf-8')) if capture_path.exists() else {'frames':[],'status':'RViz window was blank during replay and excluded; PIE camera source used'}
    assert analysis['passed'] and info['sensorLayout']=='grid-360' and info['rayRangeMeters']==[.01,100]
    assert info['raysPerSensor']==1224 and analysis['sensor_layout']=='grid-360' and info['rayPattern'].startswith('original360:')
    modes=('native','individual','extension')
    titles={'native':'개별 native · 센서별 σ','individual':'개별 extension · 센서별 σ','extension':'통합 extension · 센서별 σ'}
    labels={'A':'왼쪽 노랑 A · S0–S2 · σ=0.1°','B':'가운데 빨강 B · S3–S5 · σ=3°','C':'오른쪽 파랑 C · S6–S8 · σ=10°','Off':'노이즈 비활성 Off · S9 · 중성 밝은 회색 표시'}
    colors={'A':'#ffec00','B':'#ff3e44','C':'#00aeff','Off':'#dce2ee'}
    font=ImageFont.truetype('C:/Windows/Fonts/malgunbd.ttf',26);small=ImageFont.truetype('C:/Windows/Fonts/malgun.ttf',20)
    ffmpeg=Path(__file__).resolve().parents[1]/'.media-tools/imageio_ffmpeg/binaries/ffmpeg-win-x86_64-v7.1.exe'
    assert ffmpeg.exists()
    audit={'run':raw.name,'display_fps':5,'source_pattern':'72 yaw samples -180..175 degree at 5 degree step; 17 pitch samples -16..16 degree at 2 degree step','range_m':[.01,100],'frame_selection':'PIE frames 10..53; RViz replay screenshots were blank and excluded','scope':'uncropped top-down 520m x 390m view; display only; original world XYZ and collision scene unchanged','background_rgb':[18,24,36],'display_color_remap':'A yellow, B red, C blue retained; zero reference and Noise-off points mapped to visible neutral gray; downscaled PCD contrast boosted 4x. Display only: point coordinates, hit selection, and noise data unchanged.','files':{}}
    n_rviz=min(sum(r['mode']==m for r in capture['frames']) for m in modes) if capture['frames'] else 0
    def stamp(canvas,index,n):
        d=ImageDraw.Draw(canvas);y=canvas.height-42
        d.text((18,y),'표시용 5fps · 원본 캡처 주기/성능 FPS와 무관',font=small,fill='white')
        d.text((canvas.width-230,y),f'FRAME {index+1:02d}/{n:02d}',font=font,fill='#00d4ff')
        d.rectangle((0,canvas.height-6,int(canvas.width*(index+1)/n)-1,canvas.height-1),fill='#00d4ff')
        return canvas
    def frame(kind,index,n):
        canvas=Image.new('RGB',(1920,790),'#121824');d=ImageDraw.Draw(canvas)
        for col,mode in enumerate(modes):
            x=col*640;d.text((x+16,8),titles[mode],font=font,fill='white')
            if kind=='PIE':
                src=raw/f'posed-cloud-{mode}-{index+10:03d}.png'
            else:
                record=[r for r in capture['frames'] if r['mode']==mode][index]
                src=Path(record['file'])
            with Image.open(src) as image:
                if kind=='PIE':image=match_rviz_background(image)
                view=image.convert('RGB').resize((640,480),Image.Resampling.LANCZOS)
                if kind=='PIE':view=boost_rviz_content(view)
                canvas.paste(view,(x,52))
        for i,g in enumerate(('A','B','C','Off')):
            d.text((16+i*470,548),labels[g],font=small,fill=colors[g])
        d.text((16,594),'StreetCanyon · 모든 10센서 점군 · 360°(72×17=1224 rays/sensor) · range 0.01–100 m',font=small,fill='#d6dfef')
        d.text((16,624),'위치 배치: A/B/C 세 열에 각각 3센서, Off 별도 · 위에서 본 전체 범위 520×390 m · 표시 XYZ 이동 없음',font=small,fill='#d6dfef')
        d.text((16,654),'각도 노이즈만 적용: 평균 0° · σH/V=0.1° / 3° / 10° · Off 센서는 0° · 색은 그룹 구분용',font=small,fill='#d6dfef')
        d.text((16,684),'표시 색과 점군 대비 4× 강화 · zero-noise/Off 중성 회색 · XYZ, ray, noise 원본값 불변',font=small,fill='#d6dfef')
        return stamp(canvas,index,n)
    def encode(name,kind,n):
        frames=[frame(kind,i,n) for i in range(n)]
        palette=frames[n//2].quantize(colors=256,dither=Image.Dither.NONE)
        indexed=[im.quantize(palette=palette,dither=Image.Dither.NONE) for im in frames]
        gif=out/(name+'.gif');indexed[0].save(gif,save_all=True,append_images=indexed[1:],duration=200,loop=0,disposal=2,optimize=False)
        with Image.open(gif) as image:
            assert image.n_frames==n and image.info.get('loop')==0
            for i,expected in enumerate(indexed):
                image.seek(i);assert image.info.get('duration')==200 and image.disposal_method==2
                assert image.convert('RGB').tobytes()==expected.convert('RGB').tobytes()
        mp4=out/(name+'.mp4')
        subprocess.run([str(ffmpeg),'-hide_banner','-loglevel','error','-i',str(gif),'-an','-c:v','libx264','-crf','18','-pix_fmt','yuv420p','-r','5','-movflags','+faststart',str(mp4)],check=True)
        decoded=subprocess.run([str(ffmpeg),'-hide_banner','-loglevel','error','-i',str(mp4),'-map','0:v:0','-f','framemd5','-'],capture_output=True,text=True,check=True)
        records=[line for line in decoded.stdout.splitlines() if line and not line.startswith('#')]
        assert len(records)==n and len({line.split(',')[-1].strip() for line in records})==n
        frames[n//2].save(out/(name+'_preview.png'))
        audit['files'][name]={'frames':n,'size':frames[0].size,'seconds':n/5,'gif_bytes':gif.stat().st_size,'mp4_bytes':mp4.stat().st_size,'all_frames_decoded_and_distinct':True}
        print('MEDIA_PASSED',name,n,flush=True)
    encode('PIE_360_all_sensors_comparison','PIE',44)
    if n_rviz:
        encode('RViz2_360_all_sensors_comparison','RViz2',n_rviz)
        audit['rviz2_source_status']='captured from actual RViz2 windows'
    else:
        audit['rviz2_source_status']=capture['status']
    with (out/'grouped-360-media-qa.json').open('x',encoding='utf-8') as f:json.dump(audit,f,ensure_ascii=False,indent=2)
    archive=out.with_suffix('.zip')
    with zipfile.ZipFile(archive,'x',compression=zipfile.ZIP_DEFLATED) as z:
        for file in sorted(out.iterdir()):z.write(file,file.name)
    with zipfile.ZipFile(archive) as z:assert z.testzip() is None
    print('GROUPED_360_MEDIA_QA_PASSED',len(audit['files']),archive,flush=True)
if __name__=='__main__':main()
