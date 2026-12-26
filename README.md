# ReviVerb RM ― デジタルリバーブ

JUCE 8 で作った、80年代初期のデジタルリバーブを目指したエフェクトプラグインです。ReviVerb シリーズの1つです。

## このプラグインについて

- **名前**: ReviVerb RM（メーカー名: keiso、プラグインコード: RVRM）
- **形式**: VST3 と AU（Audio Unit）の両方をビルドします（＋ Standalone）
- **対応チャンネル**: モノラル入力／ステレオ入力対応、出力はステレオ
- **動作環境**: macOS 10.13（High Sierra）以降（Intel Mac）／ macOS 11（Big Sur）以降（Apple Silicon Mac）。ユニバーサルバイナリです。最低バージョンはビルド設定で 10.13 に固定しています（`CMAKE_OSX_DEPLOYMENT_TARGET=10.13`）

## 特徴

看板は「形のあるリバーブ」です。通常のホールやプレートのように自然減衰するプログラムに加え、尾のエンベロープ形状自体が変わるプログラムを持ちます。

- **NonLin**: 尾が一定のレベルを保ってからスパッと切れる、80年代のゲート・リバーブ。Decay はゲートの長さです
- **Reverse**: 尾がピークに向けて膨らんでから切れるプログラム。Decay は膨らむ長さです
- **Ambience**: 初期反射だけで空間の気配を付けるプログラム。目立つ尾は残りません

モジュレーション（コーラス）はノブにせず内部の微量のみにしています。これは ReviVerb 224（Chorus ノブが看板）との差別化です。

## 画面（v1.1.0〜）

実機風のレイアウトです（ウィンドウ 1000 × 420）。

- 上段：タイトルと preset メニュー、A/B ボタン、on/off（赤 LED）
- Program はディスプレイ上の6つの四角いボタン（LED 内蔵、選択中は LED が赤く点灯しボタンも少し明るくなります）
- ディスプレイ：8項目の値を本物の 7 セグメント LED で表示（消えているセグメントもうっすら見えます）。各値の真下に対応するノブが並び、ノブを回している間はその値が明るくなって下線が出ます
- ノブは全部同じ大きさの銀色ノブで、ラベルはノブの下だけに表示。mix と output は右端の列に分かれていて、それぞれに小さく控えめな 7 セグメント表示（mix は %、output は dB）も付いています

## 商標について

本プラグインは、80年代初期のデジタルリバーブに着想を得た**独自の作品**です。特定のメーカーと提携・公認の関係はなく、他社の製品でもありません。

## パラメーター

全パラメーターとも DAW からオートメーションできます。

| パラメーター | 範囲 | 初期値 | 説明 |
|---|---|---|---|
| Program | Ambience / Room / Hall / Plate / NonLin / Reverse | Room | タンクの調整、Decay の範囲、尾の形状が切り替わります |
| Decay | Program 依存（対数） | 0.8 秒 | メインコントロール。画面に秒数を数値表示。Ambience 0.1〜1.5秒 / Room 0.2〜4.0秒 / Hall 0.5〜12.0秒 / Plate 0.3〜8.0秒 / NonLin 0.05〜1.0秒（ゲート長）/ Reverse 0.1〜2.5秒（膨らむ長さ） |
| Pre-Delay | 0〜250 ms | 10 ms | リバーブが始まるまでの遅れ。Reverse では膨らみの開始待ち |
| High Decay | 2〜16 kHz | 8 kHz | 尾の高域の減衰の速さ（暗さ） |
| Low Decay | 0.5〜2.0 倍 | 1.0 倍 | 低域だけの残響時間の倍率 |
| Diffusion | 0〜100 % | 75 % | 低いと粒立ちが残ります |
| Low Cut | 20〜500 Hz | 60 Hz | 入力側のローカット |
| High Cut | 4〜20 kHz | 14 kHz | ウェット側のハイカット |
| Width | 0〜100 % | 100 % | 残響のステレオ幅 |
| Mix | 0〜100 % | 100 % | ドライ／ウェットのバランス（v1.0.0 では初期値 30 % でした。センド使用を前提に v1.1.0 から 100 %） |
| Output | -24〜+12 dB | 0 dB | 最終音量 |
| ON/OFF | ON / OFF | ON | 切り替えは約40msのクロスフェードで、バイパス中もリバーブ回路は回り続けます |
| Preset | 下表の5種 | Init | 選んだときにだけ Program を含む各パラメーターへ反映されます |

## プリセット（Preset）

| Preset | 変更される値 | 想定 |
|---|---|---|
| Init | Program=Room、全パラメーターを初期値にリセット |  |
| 80s Drum NonLin | Program=NonLin / Decay 0.35 秒 / Pre-Delay 0 ms | 80年代ドラムのゲート感 |
| Ambience Foley | Program=Ambience / Decay 0.4 秒 / Mix 40 % | 効果音・セリフの空間付け |
| Reverse Swell | Program=Reverse / Decay 1.2 秒 | 逆再生風の膨らみ |
| Big Hall 84 | Program=Hall / Decay 5.0 秒 / Low Decay 1.3 倍 | 大きなホール |
| Vocal Plate | Program=Plate / Decay 1.8 秒 / Pre-Delay 40 ms / Low Cut 150 Hz / High Cut 12 kHz | ボーカル用プレート |
| Snare Room | Program=Room / Decay 0.9 秒 / Pre-Delay 5 ms / Diffusion 60 % | スネア用ルーム |
| Tight Ambience | Program=Ambience / Decay 0.2 秒 / Width 70 % | 狭い空間の付け足し |
| Dark Hall | Program=Hall / Decay 3.5 秒 / Filter Hi 3 kHz / Low Decay 1.5 倍 / High Cut 8 kHz | 暗めのホール |
| Bright Plate | Program=Plate / Decay 2.5 秒 / Filter Hi 14 kHz / Low Cut 100 Hz | 明るいプレート |
| Long Reverse | Program=Reverse / Decay 2.2 秒 / Pre-Delay 20 ms | 長めのリバース |
| Big Gate | Program=NonLin / Decay 0.8 秒 / Diffusion 90 % | 大きめのゲートリバーブ |

- Preset を選んだ後は各ノブは自由に動かせます。表示中の Preset をもう一度選ぶと、その Preset の値に戻ります。
- プロジェクトを読み込んだときに、保存されていたノブ位置がプリセットで上書きされることはありません。

## ユーザープリセット（v1.1.0〜）

Preset メニューの下段に、自分の設定を名前を付けて保存できます。

- **保存**: Preset メニュー →「Save as User Preset...」→ 名前を入力。同じ名前が既にある場合は上書き確認が出ます
- **呼び出し**: 保存したプリセットは同じメニューに「User: 名前」と表示されます（工場プリセットの下、区切り線の下）
- **削除**: Preset メニュー →「Delete User Preset...」→ 名前を選んで確認
- 保存されるのは Preset の選択自体を除く全パラメーターです
- 保存先はユーザーのアプリケーションデータフォルダ内の `keiso/ReviVerb RM/User Presets`（1プリセット＝1つの JSON ファイル）で、DAW を再起動しても残ります

## A/B 比較（v1.1.0〜）

画面上段の「A/B: A」ボタンで、設定の聞き比べができます。

- A と B の2つのスナップショットがあり、編集中の設定は今選んでいる側に自動で保持されます
- ボタンを押すともう一方へ切り替わり、その側に保持されていた設定が復元されます
- まだ何も入っていない側は、切り替え時点の現在の設定のコピーから始まります
- A/B の内容と選択中の側は DAW のプロジェクト保存にも残ります（v1.0.0 で保存したプロジェクトを読み込んでも壊れません）
- A と B の間にある「>」ボタン（v1.2.0〜）を押すと、A の内容を B へコピーできます。A を編集中なら現在の設定を取り込んでからコピーし、切り替えや音の変更はしません

## ライセンス（Licence）

Copyright (C) 2026 keiso

本プロジェクトは **GNU Affero General Public License v3.0（AGPL-3.0）** の下で公開されています。全文はリポジトリ直下の `LICENSE` ファイルをご覧ください。

- 本プロジェクトは JUCE 8 を使用しており、その利用形態は JUCE の AGPLv3 オープンソースライセンスです。
- 本プラグインに対応するソースコード（Corresponding Source）は、このリポジトリそのものです。

## ビルドの仕組み

このプロジェクトを GitHub に置くと、`.github/workflows/build-mac.yml` により GitHub の Mac（macos-15-intel ランナー、ユニバーサルバイナリ）が自動でビルドします。JUCE 本体はビルド時に自動でダウンロードされます。ワークフローには、ビルド後に `vtool` で最低 macOS バージョン（minos）を Intel／Apple Silicon 別に確認し、読めなかった場合（空欄・解析不能）も含めて上限（Intel 10.13／Apple Silicon 11.0）を超えたら失敗させるステップが含まれています。

## 手順

### 1. Actions でビルドを実行する

- ファイルをアップロード（main ブランチへの push）すると自動でビルドが始まります
- 手動実行は、リポジトリの **Actions** タブ →「Build macOS plugin」→「Run workflow」
- 緑色のチェックマークが付けば成功です

### 2. 成果物をダウンロードする

1. Actions タブで完了した実行（run）を開きます
2. ページ下部の **Artifacts** から `ReviVerbRM-macOS` をダウンロードします（要GitHubログイン）
3. zip を展開すると、中に次の2つが入っています
   - `ReviVerb RM.vst3`
   - `ReviVerb RM.component`

### 3. Mac にインストールする

| ファイル | コピー先 |
|---|---|
| `ReviVerb RM.vst3` | `~/Library/Audio/Plug-Ins/VST3/` |
| `ReviVerb RM.component` | `~/Library/Audio/Plug-Ins/Components/` |

すでに古い版が入っている場合は、先に古い版を削除してからコピーしてください。

### 4. 隔離属性を外す（未署名ビルドのため必要）

ターミナルで次の2行を実行してください。

```sh
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/"ReviVerb RM.vst3"
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/"ReviVerb RM.component"
```


#### 毎回コマンドを入力しなくて済む方法（Automator のフォルダアクション）

一度設定しておくと、プラグインをコピー先フォルダへ入れた時点で隔離属性が自動で外れるので、上のコマンドを毎回入力しなくて済みます。

1. Automator を起動し、新規書類で「フォルダアクション」を選びます
2. 画面上部で、対象フォルダに `~/Library/Audio/Plug-Ins/VST3` を指定します
3. 左側のライブラリから「シェルスクリプトを実行」を右側へドラッグします
4. シェルは `/bin/bash`、**入力の引き渡し方法は「引数として」に変更**します（「stdinへ」のままだとファイル名が渡らず、動きません）
5. スクリプト欄に次を貼り付けます

```sh
for f in "$@"
do
    case "$f" in
        *.vst3|*.component)
            xattr -dr com.apple.quarantine "$f"
            ;;
    esac
done
```

6. 名前を付けて保存します（例：`VST3検疫解除`）
7. AU（`.component`）も使う場合は、対象フォルダを `~/Library/Audio/Plug-Ins/Components` にした同じフォルダアクションをもう1つ作ります

注意：このフォルダへ入れた `.vst3` / `.component` は、出所を問わず自動で隔離属性が外れます。自分でビルドしたものや、信頼できる入手先のものだけを入れてください。DAW で認識されないときは、上のコマンドを手動で実行してください。

### 5. DAW で確認する

1. Studio One などの DAW を起動します（起動時にスキャンされます）。すでに起動していた場合はプラグインの再スキャンを実行してください
2. エフェクト一覧に **ReviVerb RM**（keiso 製）が表示されれば成功です
3. ドラムで NonLin のゲート感、Reverse の膨らみ、Ambience の空間の付き方、ON/OFF でプチノイズが出ないかを確認してください

## プロジェクト構成

```
.
├── CMakeLists.txt            ビルド設定（JUCE 8.0.10 を自動取得、最低macOS 10.13）
├── LICENSE                   AGPL-3.0 全文
├── SPEC.md                   確定仕様書
├── Source/
│   ├── RmReverb.h              リバーブ本体（DSP：タンク＋初期反射＋エンベロープ整形）
│   ├── ParameterSnapshot.h     ユーザープリセット／A/B比較のスナップショット基盤（v1.1.0〜）
│   ├── PluginProcessor.h/.cpp  パラメーター／プリセット／入出力処理
│   └── PluginEditor.h/.cpp     画面（ロータリー10個＋Program/Presetコンボ＋ON/OFF＋A/Bボタン＋バージョン表示）
├── Test/
│   └── TestMain.cpp            DSPサニティテスト（任意ビルド、製品には含まれません）
└── .github/workflows/
    └── build-mac.yml         GitHub Actions の自動ビルド設定（minos確認ステップ付き）
```

## 修正履歴

### v1.2.1（2026-12-26）

- ディスプレイの数字に単位表示を追加しました（各列の右下に小さく s／ms／x／kHz／%／Hz、mix は %、output は dB）
- ノブのラベル「filter lo／filter hi」を「lo decay ratio／hi decay freq」に変更しました（カットフィルターではなく、低音域の残響時間の倍率と高音域の減衰周波数であることを明示）

### v1.2.0（2026-12-26）

- 工場プリセットを 5 種 → 12 種に増やしました（Vocal Plate／Snare Room／Tight Ambience／Dark Hall／Bright Plate／Long Reverse／Big Gate を追加。これまでプリセットが無かった Plate にも2種入りました）
- A/B 比較に「A → B コピー」ボタンを追加しました（A と B の間の「>」ボタン。480 と同仕様）
- 表示中のプリセットをもう一度選んでも適用されるようにしました（ノブを動かした後に同じプリセットを選び直すと、その値に戻ります）
- 成果物名を `RetroVerbRM-macOS` → `ReviVerbRM-macOS` に変更しました

### v1.1.0 の試用を受けた調整（2026-12-03、バージョンは v1.1.0 のまま・ソースのみ）

- ノブとパラメーターの接続を全10個測定で確認（異常なし。Program ごとに Decay の上限でクランプされる範囲ではノブを回しても変化しないのは仕様通り）
- mix と output に小さな 7 セグメント表示を追加（控えめな明るさで mix は %、output は dB を表示）
- メインディスプレイの数字を約 80% の大きさに縮小

### 製品名の変更（2026-12-03、バージョンは v1.1.0 のまま・ソースのみ）

- シリーズ名を「Retro Verb」から「ReviVerb」に変更（同名に近い既存製品があるため）。本製品も「Retro Verb RM」から **ReviVerb RM** に改名しました
- プラグインコード（RVRM）とバンドル ID は変更していないので、DAW での認識はこれまで通りです
- ユーザープリセットの保存先も `keiso/ReviVerb RM/User Presets` に変更しました（旧フォルダからの移行処理はありません）

### v1.1.0（2026-12-03、ソースのみ・Mac ビルドは後日）

- ユーザープリセット機能を追加（Preset メニューから保存／呼び出し／削除、「User: 名前」表示）
- A/B 比較機能を追加（ボタン1つで切替、内容はプロジェクト保存にも残る）
- Mix の初期値を 30 % → 100 % に変更（Init／初期値のみ。工場プリセットの Mix 値は変更なし）
- パラメーターを素早く動かしたときの音の汚れ対策：Pre-Delay をデュアルタップ・クロスフェード（90ms）化、その他のパラメーターのスムージングを 120ms に延長、Program 切替にウェットのフェード（50ms＋50ms）を追加
- 画面を実機風デザインに変更（1000 × 420、7 セグメント LED 表示、LED 内蔵の Program ボタン、均一な銀色ノブ）

### v1.0.0（2026-12-02）初版
