# 『ふたつ、短く』に使った生成指示

2026年12月28日。すべて今回の書き下ろし用。外部の画像、作品名、既存の音源は入力していない。各ブロックは実際に送った指示。生成し直すと構図や音の数、時刻は変わりうる。

## 絵コンテ

Codex 内蔵の画像生成機能（image_gen）を使用。透過なし、参照画像なし、1回で[6コマの原画](assets/storyboard.png)を生成。左上から右へ、次の段も左から読む。

```text
Use case: illustration-story
Asset type: ONE six-frame color storyboard sheet for an original Japanese short film about the sound of a departed father's train.
Layout is mandatory: precisely TWO columns and THREE equal-height rows. Six separate widescreen 16:9 panels, perfectly aligned in a grid on one nearly square sheet, overall aspect 32:27. Edge-to-edge hard cuts at x=50%, y=33.33% and 66.67%. Zero margins, zero gutters. NO lettering, numbers, caption, logos, inset panels, panel borders or speech balloons anywhere.
Style: high-end hand-drawn 2D Japanese theatrical anime stills, fine confident ink outlines and precise flat cel shading on the character, breathtaking painterly gouache backgrounds, clouds and atmospheric perspective. A quiet magical realist film. Muted marine teal shadows, honey gold sunset skimming the sea from the right, luminous apricot cloud banks, wind through grass. Cinematic restraint, detailed yet graphic, natural human proportions.
Continuity: exactly one person. Same 28-year-old Japanese woman, short straight dark navy bob ending at jaw, neat full bangs, single little gold hairpin at her visible temple, mustard yellow cardigan over ivory crew-neck shirt, ankle length dark blue skirt and brown shoes. She faces SCREEN RIGHT, towards the sea, throughout. A tiny vintage brass whistle on a thin dark cord. A deserted, overgrown old railway platform on a rural Japanese coast, a single rusted track by the sea. Same sunset throughout.
Top left, 1: extreme close up, the tiny aged cylindrical brass whistle lying diagonally in her open palm, dark lanyard trailing off the hand. Mustard knit cuff. Sea glitter softly blurred behind. No face.
Top right, 2: very wide establishing shot from under the peeling wooden platform canopy, small full figure of the woman standing on the left on the empty platform looking to the RIGHT past the rusty rails and tall grass out to the glittering sea. Sunset sky.
Middle left, 3: tight intimate side profile facing right, eyes gently closed, her fingers hold that little brass whistle to her lips as she blows. Breeze in her bob. The whistle and her expression are central.
Middle right, 4: camera looking out across a placid empty ocean, long path of shimmering golden light, cloud bank, distant blue headland. Pure landscape, nothing in front. No woman, no trains, no ships.
Bottom left, 5: close-up on the same woman's face in three-quarter profile towards the right. Whistle lowered OUT of frame. She has just heard something. Eyes now open, surprised tender smile, tiny glimmer of moisture along lower eyelid. Sunlight catches hair. No hand in frame.
Bottom right, 6: poetic final very long shot from further back behind the woman, tiny solitary mustard yellow figure seen from behind, standing still left of center facing the vast glowing horizon, overgrown tracks curving away along the coast. A full sweep of cloud and sea, lingering afterglow.
No train appears anywhere. No other people. Consistency and precisely six equal rectangles are critical.
```

## 効果音

Sound の generate_audio を使用。波音と合図を別々に生成し、合図は必要な一組ずつを編集で選んだ。音楽・音声の読み上げは使っていない。

### 海辺の環境音

```json
{
  "caption": {
    "description": "Natural location sound for a quiet film. Stereo field recording from a deserted coastal train platform at dusk, facing a sheltered little bay. Small gentle waves lap against the shore nearby in slow varied swells and recede softly across pebbles. A very soft steady breeze in the beach grasses. Pristine, calm, detailed and organic, continuous through the thirty seconds. Just water and air, no other sounds, no voice, no music, no birds, no whistles."
  },
  "seconds": 30
}
```

### 近くの笛と遠くの汽笛

```json
{
  "caption": {
    "description": "A professional clean sound effects reel of two different isolated railway signal sounds against silence, separated by a long silent gap. First two brief high, clear, identical short toots on a small handheld brass station guard's pea whistle, close. Much later an old steam locomotive steam whistle answers with two short resonant, beautifully mellow lower pitched steam blasts, distant, with a fading natural echo across open water. Sound effects only. Absolutely no music, no speech, no engine noise, no background ambience."
  },
  "seconds": 12,
  "sections": [
    {
      "start": 0,
      "end": 1,
      "description": "Silence"
    },
    {
      "start": 1,
      "end": 2.7,
      "description": "Two distinct short pips of a small handheld brass referee whistle blown twice in quick succession, close and clear, air at the edges."
    },
    {
      "start": 2.7,
      "end": 6,
      "description": "Silence."
    },
    {
      "start": 6,
      "end": 10,
      "description": "Distant steam train whistle, lower in pitch, blowing twice in short succession. Two clear and distinct blasts, lonely, resonant, long echo trails across the distance."
    },
    {
      "start": 10,
      "end": 12,
      "description": "The faintest echo fades gently away to silence."
    }
  ]
}
```

[試写とカット表に戻る](README.md)
