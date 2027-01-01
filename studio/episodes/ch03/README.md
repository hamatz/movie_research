# 第3話　30秒の会話と全身芝居

## 試写

リポジトリ直下で実行する。共通の環境は [制作手順](../../README.md) を参照。第3話の音声編集には NumPy と SciPy も使う。音声モデルは再収録時だけ起動する。既存のファイルは上書きしない。

```sh
project=experiments/002/local/production
python3 -m studio.episodes.ch03 "$project/renders/underpass.mp4"
python3 -m studio.episodes.ch03 "$project/renders/turn.mp4" --first 238 --end 377
python3 -m studio.episodes.ch03.echo "$project/renders/underpass.mp4" "$project/renders/v19/umikyu-37-v19.mp4" "$project/renders/echo.mp4"
```

フレーム番号は0始まりで終端を含まない。全編は720コマ、24fps。字幕は全編だけに入り、初期表示はオフ。比較映像は両話から135コマずつを等速でつなぐ。台詞を外して雨音と波音だけにする。

## 素材と変更箇所

プロジェクトの `shorts/ch03/` 以下に次のファイルを置く。台詞、収録、原画、位置合わせ、カメラと演技の時刻表はすべて素材と一緒に保管する。

| 変えたいもの | ファイル | 読み方 |
| --- | --- | --- |
| カットの割り方 | `cuts.tsv` | 先頭、終端、演技名、顔の名前または stage、画面上の口の中心2値、倍率、背景中心2値、背景倍率、カメラ名 |
| 視線と表情 | `acting/*.eyes` | カット内のコマと瞳の移動、閉眼率、眉の予約欄、反射光。続く [face] は笑み、唇の隙間、顎、頬、重みの予約欄 |
| 体の反応 | `acting/*.body` | 頭の位置・倍率・傾きと肩の遅れを [UpperBody](../../native/actors/posture.hpp) で合成する |
| 撮影 | `acting/*.camera` | カット内のコマ、倍率、画面上の支点2値。頭と肩の変換はこの内側で閉じる |
| 全身 | `dance.tsv` | 本編の開始コマ、原画名、矩形4値、シート上の接地位置2値、舞台での接地位置2値、倍率。原画ごとに軸足を選ぶ |
| 顔 | `heads.tsv`、`scores/teeth.tsv` | [顔の登録](../../native/actors/portrait.hpp)には顔の矩形、話者、口、顎、目を記録する。半目と閉じ目がある場合は同じ配置の2シートを行末に指定する。歯の中心と向きは頭の座標で管理する |
| 音と口 | `dialogue.json`、`voice/` | 開始秒、役、録音名、テイク、元の開始・終了秒、ゲイン、速度、字幕、元の音声での母音などの時刻。口を閉じる m と休止の - を区別する |

[原画を足元で合わせる処理](../../native/core/cel.hpp)と[口形と顎のタイミング](../../phonation.py)は別の話でも使える。新しい絵では、頭の角度ごとに目と顎の位置、口の線の幅、上の歯の位置を実測する。立ち上がりでは手をついたコマ、膝を伸ばし始めるコマ、伸び切るコマの順に通して確認する。

## 再収録

同じ役の参照音声を `production/{aoi,ren}/voices/` に、共通の環境音を `production/sound/` に置く。収録指示は `shorts/ch03/record.json` から読む。下のコマンドは既存のローカル環境で、未収録の指示に限り2テイクずつ生成する。追加の収録には別名を使う。

```sh
.local/Irodori-TTS/.venv/bin/python -m studio.episodes.ch03.record
```

## 照合

```sh
python3 -m unittest discover -s tests -v
python3 -m studio check --shot 43
python3 -m studio check --shot 44
```

再登場する標識と返事は第37話の描画プログラムに元のフレーム番号を渡す。第37話の動画ファイルは比較版の作成に使う。主映像はプロジェクトの原画と録音から再描画する。
