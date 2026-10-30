"""Build a clearly labeled triptych from the transient PIE offscreen captures."""
import argparse
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont


MODES = (
    ("individual_rgl", "개별 비동기 · RGL Distance API", "sensor sigma: 0 / 0.02 / 0.2 / 0.8 m"),
    ("unified_rgl", "통합 비동기 · 공통 RGL API", "common sigma: 0.1 m for all sensors"),
    ("unified_preprocess", "통합 비동기 · 센서별 전처리", "CPU sigma: 0 / 0.02 / 0.2 / 0.8 m"),
)


def font(size, bold=False):
    name = "malgunbd.ttf" if bold else "malgun.ttf"
    path = Path("C:/Windows/Fonts") / name
    return ImageFont.truetype(str(path), size) if path.exists() else ImageFont.load_default()


def build(raw: Path):
    width, header, footer = 2048, 56, 70
    panel_w = width // 3
    source_h = 720
    panel_h = round(panel_w * source_h / 1280)
    height = header + panel_h + footer
    panels = []
    for mode, title, settings in MODES:
        src = Image.open(raw / f"pie-{mode}.png").convert("RGB")
        panels.append((src.resize((panel_w, panel_h), Image.Resampling.LANCZOS), title, settings))

    frames = []
    for active in range(3):
        canvas = Image.new("RGB", (width, height), "#101827")
        draw = ImageDraw.Draw(canvas)
        for index, (image, title, settings) in enumerate(panels):
            x = index * panel_w
            draw.text((x + 18, 7), title, font=font(23, True), fill="#f1f5fb" if index == active else "#bcc6d4")
            draw.text((x + 18, 34), settings, font=font(15), fill="#aab4c3")
            canvas.paste(image, (x, header))
            border = "#ffd166" if index == active else "#303c4e"
            draw.rectangle((x, header, x + panel_w - 1, header + panel_h - 1), outline=border, width=3)
        draw.text((18, header + panel_h + 8),
                  "실제 RGL hit 결과의 PIE 오프스크린 렌더 · 4개 논리 센서 · 561 rays/sensor · 363 points/sensor",
                  font=font(16), fill="#d3dbe7")
        draw.text((18, header + panel_h + 34),
                  "보조 시각자료: RViz2는 원본 PIE PointCloud2를 live 구독했고 12/12 topic receipt 통과. 이 파일은 RViz 화면 캡처가 아님.",
                  font=font(14), fill="#aab4c3")
        frames.append(canvas)

    frames[0].save(raw / "distance-three-case-pie-comparison.png")
    frames[0].save(raw / "distance-three-case-pie-comparison.gif", save_all=True,
                   append_images=frames[1:], duration=900, loop=0, disposal=2)


def build_hitpoint(raw: Path, prototype: Path):
    modes = (("zero", "Zero Noise", "#dce6f3"),
             ("hitpoint", "Angular-hitpoint CPU preprocessing", "#ff7a1a"))
    width, header, footer = 1360, 62, 56
    panel_w = width // 2
    panel_h = round(panel_w * 720 / 1280)
    height = header + panel_h + footer
    panels = []
    for key, title, accent in modes:
        src = Image.open(prototype / f"pie-{key}.png").convert("RGB")
        panels.append((src.resize((panel_w, panel_h), Image.Resampling.LANCZOS), title, accent))
    frames = []
    for active in range(2):
        canvas = Image.new("RGB", (width, height), "#101827")
        draw = ImageDraw.Draw(canvas)
        for i, (image, title, accent) in enumerate(panels):
            x = i * panel_w
            draw.text((x + 18, 12), title, font=font(22, True), fill="#f1f5fb")
            canvas.paste(image, (x, header))
            draw.rectangle((x, header, x + panel_w - 1, header + panel_h - 1),
                           outline="#ffd166" if active == i else "#303c4e", width=3)
        draw.text((18, header + panel_h + 10),
                  "Angular-hitpoint CPU-vs-zero prototype only · native/API and architecture three-case comparisons are unavailable for this submodel.",
                  font=font(15), fill="#d3dbe7")
        frames.append(canvas)
    frames[0].save(raw / "angular-hitpoint-cpu-vs-zero.png")
    frames[0].save(raw / "angular-hitpoint-cpu-vs-zero.gif", save_all=True,
                   append_images=frames[1:], duration=1000, loop=0, disposal=2)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("raw", type=Path)
    parser.add_argument("--hitpoint-raw", type=Path, default=Path("Artifacts/NoiseVisuals/manual-run"))
    args = parser.parse_args()
    build(args.raw)
    build_hitpoint(args.raw, args.hitpoint_raw)


if __name__ == "__main__":
    main()
