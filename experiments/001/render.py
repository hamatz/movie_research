"""『ふたつ、短く』の比較試写を作る。Python 3 と FFmpeg（libass、libx264）が必要。"""

from pathlib import Path
import subprocess
import tempfile

HERE = Path(__file__).resolve().parent
FPS = 24
END = 30

# 絵コンテの左上から行ごとに読む。各コマの開始秒、映像に使う領域の左端と上端。
SHOTS = [
    (0, 5, 3),       # 手の中の笛
    (4.5, 689, 3),   # 廃駅
    (14.25, 5, 387), # 合図
    (18, 689, 387),  # 海
    (21.5, 5, 770),  # 反応
    (25.5, 689, 770) # 余韻
]
CAPTIONS = [
    (0.40, 4.25, "父の机の奥に、真鍮の笛があった。"),
    (4.75, 8.45, "機関士だった父は、うちの前を通るたび、"),
    (8.55, 11.95, "私に汽笛をくれた。ふたつ、短く。"),
    (12.05, 14.20, "廃線から、十年。"),
    (14.55, 16.55, "今日は、私から。"),
]
LAST_LINE = (22.0, 25.25, "海の向こうから、返事が来た。")

HEADER = """[Script Info]
ScriptType: v4.00+
PlayResX: 1280
PlayResY: 720
ScaledBorderAndShadow: yes

[V4+ Styles]
Format: Name,Fontname,Fontsize,PrimaryColour,SecondaryColour,OutlineColour,BackColour,Bold,Italic,Underline,StrikeOut,ScaleX,ScaleY,Spacing,Angle,BorderStyle,Outline,Shadow,Alignment,MarginL,MarginR,MarginV,Encoding
Style: Main,Hiragino Mincho ProN,42,&H00F5FAFF,&H00F5FAFF,&H38101520,&H70101520,0,0,0,0,100,100,1.5,0,1,2.2,1,2,48,48,44,1

[Events]
Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, Effect, Text
"""


def coordinate(index):
    """1枚の絵コンテの中で、指定フレームに達したら次のコマへ切り替える。"""
    expr = str(SHOTS[0][index])
    for shot in SHOTS[1:]:
        expr = f"if(gte(n,{round(shot[0] * FPS)}),{shot[index]},{expr})"
    return expr


def subtitles(lines):
    result = HEADER
    for start, stop, line in lines:
        result += (f"Dialogue: 0,0:00:{start:05.2f},0:00:{stop:05.2f},Main,,0,0,0,,"
                   r"{\fad(120,120)\blur0.65}" + line + "\n")
    return result


# 近くの笛と遠くの汽笛は、生成された音のうち各一組を使う。波の音量を少し下げて間を置く。
MIX = (
    "[1:a]highpass=f=80,volume=34dB,afade=t=in:d=0.7,"
    "volume='if(isnan(t),1,1-0.55*clip((t-17.5)/1.6,0,1)+0.55*clip((t-22)/3,0,1))':eval=frame,"
    "afade=t=out:st=28.1:d=1.9[sea];"
    "[2:a]asplit=2[near][far];"
    "[near]atrim=start=0.80:end=1.85,asetpts=PTS-STARTPTS,volume=-8dB,"
    "afade=t=out:st=0.86:d=0.18,adelay=16700:all=1[call];"
    "[far]atrim=start=7.78:end=11.0,asetpts=PTS-STARTPTS,volume=17dB,"
    "afade=t=in:d=0.12,afade=t=out:st=2.75:d=0.4,adelay=20380:all=1[reply];"
    "[sea][call][reply]amix=inputs=3:normalize=0:duration=first,volume=3dB[a]"
)


def render(stem, lines):
    with tempfile.TemporaryDirectory(dir=HERE) as temp:
        captions = Path(temp, "captions.ass")
        captions.write_text(subtitles(lines), encoding="utf-8")
        video = (
            f"[0:v]crop=672:378:x='{coordinate(1)}':y='{coordinate(2)}':exact=1,"
            f"scale=1280:720:flags=lanczos,setsar=1,ass={captions.relative_to(HERE)},"
            "fade=t=out:st=28.9:d=1.1,format=yuv420p[v];"
        )
        subprocess.run([
            "ffmpeg", "-hide_banner", "-loglevel", "warning", "-n",
            "-framerate", str(FPS), "-loop", "1", "-t", str(END),
            "-i", "assets/storyboard.png", "-i", "assets/surf.wav", "-i", "assets/signals.wav",
            "-filter_complex", video + MIX, "-map", "[v]", "-map", "[a]",
            "-c:v", "libx264", "-crf", "15", "-preset", "fast", "-g", str(FPS * 2),
            "-c:a", "aac", "-b:a", "192k", "-ar", "48000", "-movflags", "+faststart",
            "-metadata", "title=ふたつ、短く", f"{stem}.mp4"
        ], cwd=HERE, check=True)


if __name__ == "__main__":
    render("A", CAPTIONS)
    render("B", CAPTIONS + [LAST_LINE])
