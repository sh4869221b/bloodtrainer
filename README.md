# BloodTrainer

Linux 向けのゲームトレーナーです。現在は Steam のゲーム検出、ローカルゲームの登録、Proton で起動した本体の識別、起動環境の診断、ゲーム別定義の静的検証と対応ビルドの照合が使えます。メモリの読み書きとオーバーレイは未実装です。

## ビルド

x86_64 Linux と Blood 0.0.30 を使います。ビルドには Cairo と libxkbcommon の開発用ライブラリが必要です。

```sh
blood pkg fetch
blood --frozen check
blood --frozen test --engine native
blood --frozen build bloodtrainer.main -o ./bloodtrainer
```

## 管理画面

```sh
./bloodtrainer --file trainer.toml
```

Wayland 上で起動すると、定義のゲーム本体を定期的に検出します。ゲームが先に起動していても構いません。本体の候補が複数あれば上下キーで選び、Enter で確定します。ビルドが一致すると操作項目と起動経路を表示します。現在値は取得前のため「未取得」と表示します。

F12 で全停止、切断後は R で再検出、Esc で終了します。ゲームが終了すると自動的に切断し、同じゲームが再起動しても自動で接続しません。

同じデスクトップで再度 `./bloodtrainer` を実行すると、既存の管理画面を再表示します。別の定義を開く場合は先に管理画面を終了してください。別の Wayland セッションからの二重起動は拒否します。以下の CLI は管理画面を開かずに使えます。

## ゲーム一覧

```sh
./bloodtrainer games
./bloodtrainer games --json
./bloodtrainer games --register sample-game "/path/to/Game.exe"
./bloodtrainer games --unregister sample-game
```

実行のたびに `~/.local/share/Steam` または `~/.steam/root` を起点に Steam ライブラリを再検出します。同じ App ID が別の場所にもある場合は両方を表示します。ビルド番号はディスク上の管理ファイルから取得した値です。読み取れない場所と理由は標準エラー、JSON 出力では `data.warnings` に表示します。

手動登録には定義の `local_id` とゲーム本体の絶対パスを指定します。ID の先頭は英小文字か数字で、2文字目以降は `-` と `_` も使えます。同じ ID を再登録するとパスが更新されます。ファイルが見つからなくなっても登録は残り、登録を解除してもファイルは削除されません。

保存先は `$XDG_DATA_HOME/bloodtrainer/library.sqlite3` です。`XDG_DATA_HOME` が未設定または相対パスの場合は `~/.local/share` を使います。

## 起動中のゲームを確認する

```sh
./bloodtrainer games --running --local harbor-relay --json
./bloodtrainer games --running --local harbor-relay --wait 30
./bloodtrainer games --running --steam 12345 Game.exe
```

手動登録したゲームはローカル ID、Steam のゲームは App ID と本体ファイル名を指定します。`12345` と `Game.exe` は例です。`--wait 30` は起動を最大30秒待ちます。候補が複数あるときは同じコマンドに `--select PID START_TICKS` を付け、一覧に表示された PID と起動時刻を指定します。選択時に再検出し、どちらかが変わっていれば終了コード 3 を返します。`--wait` と `--select` は別々に使います。

通常の一覧ではプロセスを調べません。`--running` では Linux の `/proc` から同じ利用者の Wine ローダー、起動引数の先頭、本体のファイル対応を照合します。対象に一致したプロセスについて、親の起動経路、Steam 関連の環境情報と実行環境の版を確認します。引数や環境変数の一覧は出力しません。

| 表示 | 意味 |
| --- | --- |
| `steam` | Steam の起動元と App ID を確認 |
| `manual_runtime` / `manual_proton` | Steam Linux Runtime 経由の手動起動 / Proton 単体の手動起動 |
| `game_first` / `trainer_first` | ゲーム / 今回の BloodTrainer プロセスが先に起動 |
| `unknown` または JSON の `null` | 確認できない項目。起動時刻が同じ単位に収まる場合も順序は未確認 |

Steam の `configured_tool` は設定上の候補です。`proton_version` は実際のローダーに対応する版、`runtime_version` は実行環境の版です。Runtime 4 の App ID `4183110` は `runtime_app_id` に表示します。候補の検出や選択だけでは、実行ビルドの互換性やメモリ操作の可否は確定しません。

## ゲーム別定義を検証する

```sh
./bloodtrainer validate --file trainer.toml
./bloodtrainer validate --project /path/to/project --json
```

`--file` では指定したファイル、`--project` では指定したディレクトリ直下の `trainer.toml` を読みます。ゲームの登録や起動は不要です。スキーマ第1版の必須項目、全ビルドの参照先、操作部品と値の型、範囲、刻み、固定・復元の設定を検証します。`u64` の値、上下限、刻みには引用符で囲んだ符号なし十進文字列を使ってください。

成功すると終了コード 0 を返します。JSON の `data.static_valid` は `true`、`data.runtime` は `unverified` です。実際のゲーム上の位置や読み書きの可否は未確認です。定義が不正なら終了コード 2 で、ファイル名、項目、原因と、特定できた行・列を標準エラーに表示します。`--json` では同じ情報を `data` に入れて標準出力に返します。

## 定義の対応ビルドと照合する

```sh
./bloodtrainer games --running --local harbor-relay --file trainer.toml --json
./bloodtrainer games --running --steam 12345 Game.exe --file trainer.toml --wait 30
```

`--file` にはゲーム別の TOML 定義を指定します。`--wait` や `--select` を使う場合は `--file trainer.toml` の後に付けてください。対象を1件に絞り、ゲームの ID、読み込まれた本体のファイル名、x86-64 形式、対応ビルドを確認します。手動登録では Windows の製品バージョン、Steam では該当インストール先のビルド番号を使います。

JSON の `ok` は診断処理の成否です。照合結果は `data.compatibility` の `status`、根拠は `reason`、確認日時は `checked_at`、確認できた版は `observed_build` に入ります。

| 判定 | 意味 |
| --- | --- |
| `match` | 起動中の本体と定義の対応ビルドが一致 |
| `unconfirmed` | 候補が一意でない、版が不明、起動後にファイルが更新された可能性があるなど、確認材料が不足 |
| `mismatch` | ゲーム、ファイル名、対象 CPU、対応ビルドのいずれかが不一致 |
| `known_issue` | 該当ビルドに既知の不具合の報告がある |

Core は作者確認と利用者報告を区別します。現在の CLI は外部の報告を取得しないため、`reports` は空です。ビルド照合だけでは、定義の操作項目や参照先の正しさ、メモリ変更の可否は確定しません。

## Windows 試験ゲーム Harbor Relay

Proton 上で売買、走行、時間の変化を確かめるための独立したゲームです。ビルドには GNU Make、C11 コンパイラ、Clang、LLD、`llvm-windres`、Wine の Windows ヘッダーと x86_64 用インポートライブラリを使います。Wine の配置が異なる場合は `make` の `WINE_INCLUDE` と `WINE_LIB` を指定してください。

```sh
make -C tests/game all test
game="$PWD/tests/game/build/1/HarborRelay.exe"
./bloodtrainer games --register harbor-relay "$game"

steam="$HOME/.local/share/Steam"
STEAM_COMPAT_CLIENT_INSTALL_PATH="$steam" STEAM_COMPAT_DATA_PATH="$(mktemp -d)" \
  "$steam/steamapps/common/Proton - Experimental/proton" runinprefix "$game"
```

この起動例では専用の一時プレフィックスを使います。`build/1` は North Pier（製品バージョン `1.0.0.0`）、`build/2` は South Pier（`1.1.0.0`）です。ファイル名は同じで、所持金やゲーム内時計の配置が異なります。

| 操作 | ゲーム内の変化 |
| --- | --- |
| Space 長押し | 走行してスタミナを消費。離すと回復 |
| B / S | 荷物を1個100で購入 / 売却 |
| T | 時間倍率を 1 → 1.5 → 2 → 1 の順に切り替え |
| L | 次の配達員をロード。識別番号が変わり、荷物は別の場所、スタミナは同じ場所に格納 |
| A | ゲーム内時間で5秒走行・3秒休憩を繰り返す自動走行を切り替え |
| V / Esc | マウスを画面内に拘束して視点を移動 / 拘束解除。解除済みなら Esc で終了 |
| F11 | ウィンドウ表示と全画面表示を切り替え |

画面のボタンもクリックできます。右下のカウンターはゲームが受け取ったキー押下とクリックの回数です。下段の10個の灯台信号は個別に値を持ち、時間倍率に関係なく実時間で毎秒10回変化します。海面のデータには連続した256 MiBの32ビット整数領域を使います。
