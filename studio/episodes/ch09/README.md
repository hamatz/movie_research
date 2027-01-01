# 第9話　はじめての海

第1版は全13カット、1280×720、24 fps。本編は30秒で、日本語字幕は初期表示をオフにした。12秒の試写版は同じ原画と芝居を使い、台詞の口形を外した状態で描画する。音は一続きの波音だけ。どちらも映像素材と録音はローカルに置く。

## 試写

[共通の制作環境](../../README.md)に加えて NumPy と SciPy を使う。リポジトリのルートから実行する。既存のファイルは上書きしない。

```sh
project=experiments/002/local/production
python3 -m studio.episodes.ch09 "$project/renders/first-sea.mp4"
python3 -m studio.episodes.ch09 "$project/renders/first-sea-study.mp4" --silent
python3 -m studio.episodes.ch09 "$project/renders/first-drop.mp4" --first 309 --end 400
```

本編のフレーム番号は0から始まり、指定した終端は含まない。部分試写には字幕と本編両端のフェードを入れない。試写版の抜き出し範囲は [STUDY](./__init__.py) にまとめた。波音に合わせて芝居を確認するときにも各カット内の速さは変わらない。

## 見直す場所

| 本編のコマ | 演出 | 素材側で調整する項目 |
| --- | --- | --- |
| 0〜96 | 朝の光と水面の反射が瞳に入る | `acting/dawn.camera` と `acting/iris.eyes` |
| 97〜271 | 葵の呼びかけ、海の広がり、蓮の返事 | `cuts.tsv` と各カットの `.eyes`、`.tilt` |
| 272〜308 | 錆びた柵を握り直す | `grip.tsv` で3枚の手を支柱に合わせる |
| 309〜399 | 最初の涙が頬を伝い、顎を離れる | `acting/tears.tsv` の先頭の軌跡 |
| 400〜535 | 蓮が気づき、葵が強がる | `notice`、`deny`、`tease` の各表情 |
| 536〜719 | 息を整えてから笑う | `breath`、`because` の表情と首の傾き |

## 次のシーンで引き継げる部分

- [共通の顔](../../native/actors/portrait.hpp)と[首](../../native/actors/neck.hpp)で、肩を固定したまま視線、まぶた、口と顎、うなずきに別々のタイミングを設定する。目と歯の位置を原画ごとに合わせる手順は[第3話](../ch03/README.md)にある。口が動いていないときの息遣いにも顎の情報がある。
- [涙](../../native/actors/tears.hpp)は下まぶたから顎までの曲線を原画の座標で持つ。下側の曲線は顎について動く。離れた瞬間の位置を体幹の座標に移し、そこから重力と風で動かす。途中から試写した場合も同じ位置を再計算できる。別の顔では原画上の点を取り直す。
- [収録](../../record.py)、[台詞の編集と口形](../../dialogue.py)、[書き出しと検査](../../shortfilm.py)は第3話と共用する。演技確認用の波音は口形の解析には入らない。ローカルで録り直す場合だけ Irodori-TTS の環境が必要になる。録音済みのテイクは保持する。

## ローカルの配置

`experiments/002/local/production/shorts/ch09/` に原画、芝居の指定、台詞、録音を置く。蓮の声の調整は制作ルートの `ren/voices/youth.json`、波音は `sound/sea_rain.wav` を参照する。

- `cuts.tsv` は開始コマ、終端、演技名、顔または舞台の名前、口の中心X、Y、倍率、カメラ名の順。カメラと目と首はカット内の時刻を使う。背景はカメラの中で人物と別に描く。
- `art/` に透過原画と海を置く。`heads.tsv` は顔、`acting/neck/` は首、`scores/teeth.tsv` は歯の位置。`acting/*.eyes` と `acting/*.tilt` は芝居の指示。`grip.tsv` は原画ごとの手と柵の位置。
- `acting/tears.tsv` の1行が1粒。顔の名前、本編でたまり始めるコマ、こぼれるコマ、顎に届くコマ、離れるコマ、粒の半径、7点のXY座標。2本の3次ベジェ曲線が4点目を共有する。最初の点は下まぶた、最後は顎先に置く。笑って閉じるまぶたの位置は[表情の処理](./acting.hpp)で補正する。
- `record.json` は声の収録指示、`voice/` は素材の WAV。採用するテイク、切り出し、音量、速度、字幕、口形の時刻は `dialogue.json`。全編を作るときにカメラと環境音のタイミングも合わせて確認する。
