# BloodTrainer

Linux 向けのゲームトレーナーです。現在は Steam のインストール情報の検出と、ローカルゲームの登録・一覧表示が使えます。ゲームへの接続、メモリの変更、オーバーレイは未実装です。

## ビルド

x86_64 Linux と Blood 0.0.30 を使います。GUI のネイティブ試験には Cairo と libxkbcommon の開発用ライブラリも必要です。

```sh
blood pkg fetch
blood --frozen check
blood --frozen test --engine native
blood --frozen build bloodtrainer.main -o ./bloodtrainer
```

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
