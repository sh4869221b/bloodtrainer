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
