"""Encode real PIE render targets and RViz window captures; preserve raw frames."""
import argparse
import csv
import hashlib
import json
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont, ImageStat


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('raw', type=Path)
    args = parser.parse_args()
    output = args.raw / 'gifs'
    output.mkdir(exist_ok=False)
    font = ImageFont.truetype('C:/Windows/Fonts/malgunbd.ttf', 23)
    small = ImageFont.truetype('C:/Windows/Fonts/malgun.ttf', 17)
    colors = {'native': '#ffaf41', 'extension': '#40d7ff'}
    counts = {}
    with (args.raw / 'visual-points.csv').open(encoding='utf-8-sig') as file:
        for row in csv.DictReader(file):
            key = (int(row['frame']), row['path'])
            counts[key] = counts.get(key, 0) + 1
    capture = json.loads((args.raw / 'rviz-capture.json').read_text(encoding='utf-8'))
    durations = {}
    for mode in colors:
        times = [r['capturedAt'] for r in capture['frames'] if r['mode'] == mode]
        durations[mode] = [max(80, min(2000, b-a)) for a, b in zip(times, times[1:])] + [400]

    def label(frame, kind, mode, index, size=(800, 450)):
        frame = frame.convert('RGB').resize(size, Image.Resampling.LANCZOS)
        canvas = Image.new('RGB', (size[0], size[1]+94), '#0d1422')
        canvas.paste(frame, (0, 49))
        draw = ImageDraw.Draw(canvas)
        name = 'Native / RGL API' if mode == 'native' else 'Extension / CPU 전처리'
        draw.text((18, 9), f'{kind}   |   {name}', font=font, fill=colors[mode])
        detail = f"실제 PIE 오프스크린 렌더 · {counts.get((index, mode), 0)} hits" if kind == 'PIE' else '실제 RViz2 창 · 프로젝트 ROS 2 스크립트로 연결'
        draw.text((18, size[1]+57), detail, font=small, fill='#c5cedd')
        return canvas

    all_frames = {}
    manifest = {'run': args.raw.name, 'scope': 'visual evidence; not statistical or performance verdict', 'files': {}}
    for kind in ('PIE', 'RViz2'):
        for mode in colors:
            pattern = f'pie-{mode}-*.png' if kind == 'PIE' else f'rviz-frames/{mode}-*.jpg'
            sources = sorted(args.raw.glob(pattern))
            if len(sources) < (60 if kind == 'PIE' else 24):
                raise ValueError(f'Missing frames: {kind}, {mode}, {len(sources)}')
            if kind == 'PIE':
                sources = sources[10:] # transient shader/instance render warm-up; raw frames retained
            frames = [label(Image.open(p), kind, mode, int(p.stem.rsplit('-',1)[1])) for p in sources]
            unique = len({hashlib.sha256(p.read_bytes()).digest() for p in sources})
            if unique < 3:
                raise ValueError('Recording is static')
            all_frames[kind, mode] = frames
            filename = f'{kind}_{mode}.gif'
            delay = 125 if kind == 'PIE' else durations[mode]
            frames[0].save(output/filename, save_all=True, append_images=frames[1:], duration=delay, loop=0, optimize=False)
            manifest['files'][filename] = {'source_frames': len(sources), 'unique_source_frames': unique, 'discarded_visual_warmup_frames': 10 if kind == 'PIE' else 0, 'bytes': (output/filename).stat().st_size}
        left, right = all_frames[kind, 'native'], all_frames[kind, 'extension']
        combined = []
        for a, b in zip(left, right):
            canvas = Image.new('RGB', (1600, a.height+44), '#0d1422')
            canvas.paste(a, (0, 0)); canvas.paste(b, (800, 0))
            ImageDraw.Draw(canvas).text((20, a.height+8), '동일 장면·광선·설정: mean 0°, σH/σV 0.10° | 서로 다른 난수 표본 | Angular-ray 프로토타입', fill='#c5cedd', font=small)
            combined.append(canvas)
        filename = f'{kind}_comparison.gif'
        combined[0].save(output/filename, save_all=True, append_images=combined[1:], duration=125 if kind == 'PIE' else durations['native'], loop=0, optimize=False)
        manifest['files'][filename] = {'frames': len(combined), 'bytes': (output/filename).stat().st_size}
        combined[len(combined)//2].save(output/f'{kind}_preview.png')
    for filename, details in manifest['files'].items():
        with Image.open(output/filename) as gif:
            details['decoded_frames'] = gif.n_frames
            details['size'] = list(gif.size)
            if gif.n_frames < 3: raise ValueError('Broken GIF')
    (output/'manifest.json').write_text(json.dumps(manifest, indent=2, ensure_ascii=False), encoding='utf-8')
    print(json.dumps(manifest, indent=2, ensure_ascii=False))


if __name__ == '__main__':
    main()
