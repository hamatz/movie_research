# アニメ制作コード

[第3話の30秒を作る手順](episodes/ch03/README.md)では、目と口の芝居、全身の原画を足元で合わせる方法、部分試写の手順を扱う。

[第9話の海辺の芝居](episodes/ch09/README.md)では、頬を伝って顎から落ちる涙、柵を握る指、台詞を外した短い試写の作り方を扱う。

## 第37話

第17版を再現する基準を保ちつつ、芝居とカメラを別々に試せる。たとえば、カット19で葵が相手を探る目線を、カット23の構図と台詞のままで試写できる。

## まず試す

リポジトリのルートから実行する。確認した環境は macOS、Python 3.11、Clang の C++20、Cairo 1.18、pkg-config、FFmpeg と ffprobe。通常の描画と照合に必要な Python モジュールは標準ライブラリのみ。初回とソースを変えたときは必要な描画プログラムを自動ビルドする。

```sh
project=experiments/002/local/production
python3 -m studio list
python3 -m studio library
python3 -m studio check --shot 15
python3 -m studio render "$project/renders/23-original.mp4" --shot 23
python3 -m studio render "$project/renders/23-search.mp4" --shot 23 --gaze search
python3 -m studio render "$project/renders/23-camera.mp4" --shot 23 --camera contact
```

`list` はカット順、`library` は動きの名前と採用先で引ける。カット番号は1始まり、フレームは0始まり。範囲の終端は含まない。試写の指定はその実行だけに効く。同名の出力は保護される。単独試写は該当範囲の音声をAACで切り出し、全編用のフェードと字幕は省く。

## 演技を増やす

1. 比べたいカットを一つ選ぶ。たとえばカット15のまばたきを少し遅らせる。
2. 次のコマンドで採用済みの動きから独立したコピーを作る。

   ```sh
   python3 -m studio fork --shot 15 --gaze hesitation
   ```
3. 表示された `aoi/actions/hesitation.tsv` を編集する。閉じ始めから開き終わりまでのキーを同じコマ数だけ後ろへ動かせば、閉じる速さを保ったまま間を変えられる。先頭を0に保ち、キーの順番は入れ替えない。
4. 一度に一つの要素を比べる。カメラにも同じ操作が使える。

   ```sh
   python3 -m studio render "$project/renders/15-hesitation.mp4" --shot 15 --gaze hesitation
   python3 -m studio fork --shot 15 --camera hold-long
   ```
5. 採用テイクは版ごとに素材側の `edits/版名.json` に残せる。たとえば `{"15": {"gaze": "almost"}}` で、カット15の演技だけを差し替える。カメラも `"camera": "hold-long"` のように指定できる。指定しなかった箇所は `shots.json` のままになる。共有中の動きを直接編集すると全採用先に効くため、個別の演出は複製してから変える。

### 第18版の試写と再現

```sh
python3 -m studio --edit v18 library
python3 -m studio --edit v18 render "$project/renders/15-v18.mp4" --shot 15
python3 -m studio --edit v18 check --reference "$project/renders/v18/reference.sha256"
python3 -m studio --edit v18 render "$project/renders/rebuild-v18.mp4"
```

`--edit` を外すと元の第17版に戻る。第18版の差はローカルの `edits/v18.json` と `aoi/actions/almost.tsv` にある。第18版からさらに試すときは `python3 -m studio --edit v18 fork --shot 15 --gaze next` のように複製する。配布用の試写では第17版の変更箇所以外の圧縮済み映像を保持した。上のコマンドで全編を新規に書き出すと圧縮による差が生じ得る。

### 第19版で上半身の動きと声を試す

```sh
python3 -m studio --edit v19 library
python3 -m studio --edit v19 render "$project/renders/29-v19.mp4" --shot 29
python3 -m studio --edit v19 fork --shot 29 --motion softer
python3 -m studio --edit v19 render "$project/renders/29-softer.mp4" --shot 29 --motion softer
python3 -m studio --edit v19 render "$project/renders/rebuild-v19.mp4" --reference "$project/renders/v19/reference.sha256"
```

素材側の `edits/v19.json` に `"29": {"motion": "surge"}` のように指定する。対応するのは蓮のカット22、29、32。ファイルは `ren/motions/名前.tsv`。各行の変化を[共通の上半身処理](native/actors/posture.hpp)で重ね、[蓮の輪郭とまぶた](cast/ren/posture.hpp)に合わせる。

| 列 | 単位と意味 |
| --- | --- |
| 1〜3 | カット内の開始コマ、頂点、戻り。戻りが `-1` なら保持 |
| 4〜7 | 頭の基準点の移動X・Y（画面のピクセル）、倍率の増減（.02 なら2%寄る）、回転（度） |
| 8〜9 | 体が頭を追うときの肩の相対位置X・Y（原画のピクセル） |
| 10 | 眉とまぶたの緊張。合計で−1〜1 |

カットの中では頭の原画を保つ。歯列はその原画を登録した時点のものを使い、顎と口は台詞の時刻で動かす。カット32では `ren/release.tsv` が[握った指を開く時刻](cast/ren/release.hpp)を決める。この表はカット32の上半身テイク間で共有する。上半身を大きく動かしたら、袖や裾が画面内で切れないか、指が襟に接したままかをチェックする。

編集指定のトップレベルに `"sound": "youth"` を置くと、試写と全編出力に `sound/youth.mp4` の音声と字幕を使う。指定を省くと従来の `sound-text.mp4` を使う。第19版を再生・再出力するときは録音時の環境は不要。

#### 録音から声を再調整する場合

[声の設定](voice.py)は素材側の `ren/voices/名前.json` を読む。`semitones` は元の加工設定に加える半音数。`takes` で録音名ごと、`cues` で「録音名@元の読み出し開始秒」ごとに上書きする。録音番号 `take` と読み出し開始秒 `start` は別テイクを試すときだけ指定する。元の再生速度、開始時刻、残響を維持する。別テイクでは発音時刻と長さを耳と映像で再確認する。

この工程だけは [第37話の録音時の編集](episodes/ch37/remix.py)を再実行するため、元の `experiments/002/local/` の録音・組み立て用スクリプト・波音と NumPy、SciPy が必要。追加の音声モデルは使わない。以下は新しい出力名で試す例。

```sh
python3 -m studio.episodes.ch37.remix "$project/ren/voices/youth.json" "$project/sound/test.mp4"
python3 -m studio.episodes.ch37.remix "$project/ren/voices/youth.json" "$project/sound/test.wav"
```

#### 本編から短編の構成を試す

[短編の編集](short.py)には NumPy と本編に同期した48kHz・16ビットのステレオWAVを使う。素材側の `shorts/name.json` は第19版を使う30秒の例。各 `cuts` 行は、本編の開始コマ、終了コマ（含めない）、音のつなぎの片側サンプル数。つなぎでは前後の環境音を同じ長さだけ重ねる。台詞を巻き込まないよう余白を確認する。`black` は最後に置く黒のコマ数で、その分だけ音も延ばす。短編に本編の字幕は付けない。

```sh
python3 -m studio.short "$project/renders/v19/umikyu-37-v19.mp4" "$project/sound/youth.wav" "$project/shorts/name.json" "$project/renders/rebuild-30.mp4"
```

### 無言の反応を加える

葵の視線ファイルの末尾に任意の `[face]` セクションを置ける。口角、唇の開き、顎の下がり、頬による下まぶたの持ち上がり、原画に重ねる強さを、それぞれ0〜1で指定する。眼球とは別のコマにキーを置けるので、唇が閉じたあとで顎が戻る演技も作れる。

```text
[face]
# frame smile part jaw cheek weight
0   0     0    0   0    0
8   .6    0   .1  .6    1
14  .1   .7   .8  .1    1
19  0     0   .4   0    1
24  0     0    0   0    0
```

現在このセクションを使うのはカット15の正面、ローカル0〜45コマ。首を傾ける前に強さを0に戻す。台詞のあるカット19・23では視線だけを読み、声に合わせた口の動きを優先する。別の無言カットに導入する場合は、[葵の演技](cast/aoi/unspoken.hpp)に原画の口の位置、向きと半幅を渡し、歯列の登録も確認する。

| 動き | 対応カット | 1行の読み方 |
| --- | --- | --- |
| 葵の視線 | 15、19、23 | ローカルのコマ、視線X・Y、閉眼率、眉、反射光。閉眼率と反射光は0〜1 |
| 蓮の視線 | 4、24、35 | 開始、頂点、戻り、上まぶた、下まぶた、眉、瞳X・Y。各行の変化を重ねる。戻りが `-1` なら保持 |
| カメラ | 3、4、8、10、12〜15、19、23、24、31、35、36 | ローカルのコマ、倍率、基準点X・Y。原画幅1672の座標を使う。キー1個で固定撮影 |

葵と蓮では描き方が違うので、目の演技は同じ役の対応カット間で使う。アクションはカットの先頭から再生し、長い動きはカットの終わりで切り、短い動きは末尾の状態を保つ。板絵の構図や目の見え方に合わせて調整する。顔を伏せるなど原画で演じている部分は、演技ファイルで全面的に置換しない。

## 修正する場所

| 気づいたこと | 育てる場所 | 確認する範囲 |
| --- | --- | --- |
| まばたきの間、寄り始め、誰を見ているか | 素材側の `aoi/actions`、`ren/actions`、`camera` | `library` に出る採用カット |
| 目の輪郭、蓮の顎の支点、役固有の線 | [cast](cast)、[葵の目](cast/aoi/eyes.hpp)、[蓮の会話](cast/ren/dialogue.hpp) | 同じ役と画角を使うカット |
| 歯の中心、指の関節、補間、レイヤーの復元 | [共通の演技処理](native/actors)、[カメラ](native/camera/lens.hpp)、[時間補間](native/core/track.hpp) | 素材なしのテストと全編 |
| 台詞の入り、波、光、人物の組み合わせ | [第37話の演出](episodes/ch37)、[描画担当の割り当て](episodes/ch37/edit.py) | 対象カットとその前後 |

人物を動かす変換は `studio::Layer` の内側に閉じる。背景と人物の両方を動かしたいときだけ、場面全体にカメラをかける。歯列の中心は口の開きに先立って顔の座標で記録する。冒頭の腕と後半の寄りは同じ右手の関節を使う。カット34では原画の端を再現するため、直前の1コマを描いてから出力を始める。

この構成は人が気づいた改善をコードと動きに残す。モデルの自動学習は行わない。現時点の編集は第37話の60カットに対応し、手、口、波や光の一部には本編の時刻や原画固有の座標が残る。新しい原画には目や顎の位置合わせが必要になる。

## 全編の検証と出力

```sh
python3 -m unittest discover -s tests -v
python3 -m studio check
python3 -m studio render "$project/renders/rebuild.mp4" --reference "$project/reference.sha256"
python3 -m studio.verify experiments/002/local/actors/glance/umikyu-37-v17.mp4 "$project/renders/rebuild.mp4"
```

- `check` は第17版の旧描画プログラムから移行前に採取した、圧縮前の1280×720、BGR0の画面を基準にする。ローカルの `reference.sha256` がある場合は最初に違ったコマを特定できる。Gitには[カットごとに集約したハッシュ](episodes/ch37/approved.py)だけを置いている。各コマのSHA-256をバイナリで順に連結して再度SHA-256を取る。Cairoやコンパイラの違いでも結果が変わり得る。
- `render` は全編なら24fps、4,734コマ、197.25秒。全コマを原画から描き、音声と字幕はコピーする。`--reference` を付けると、カット単位の別テイクを含めて差が出た時点で止まり、途中結果を完成品として残さない。演出を意図的に変えるときは外す。
- `studio.verify` はMP4の時刻、音声、字幕と表示時刻、初期オフ設定を照合し、再圧縮後の映像のSSIMを表示する。第17版とは圧縮工程が異なるため、MP4ファイルのバイト列には差が出る。
- 新しい演技を採用したら `python3 -m studio record "$project/next.sha256"` で次の比較基準を別名で残せる。`python3 -m studio check --reference "$project/next.sha256"` でその版と比較する。元の基準は保持する。

## Gitと素材の境界

Gitで追うのは `studio/` の制作コード、初期の数値設定、照合用のハッシュ、制作手順と `tests/` のテスト。原画、台詞を含む表、音声、字幕、試写、ビルド結果は、このプロジェクトではGit管理外の `experiments/002/local/production/` に置く。別のMacに移す場合は素材フォルダも別途保管して移す。`.build/` と `renders/` は再作成できる。任意の場所を使う場合は `python3 -m studio --project /path/to/production list` のように指定する。

既存の素材フォルダがあれば通常の制作はそこだけを参照する。旧版の作業フォルダやビルド済みバイナリは不要。旧環境の素材から初めて取り込む場合に限り、次を使う。

```sh
python3 -m studio --project experiments/002/local/new-project prepare --source experiments/002/local
```

取り込みは旧環境の原画・演技表をコピーし、当時の数値設定を初期ファイルに展開する。第17版MP4からは音声と字幕だけを取り出す。既存フォルダには上書きしない。未公開素材が含まれるので、Gitとは別に素材フォルダをバックアップしておく。
