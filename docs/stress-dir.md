# .stress/ の中身

| パス | 内容 |
| --- | --- |
| `fail/<日時>-<判定>-<ジェネレーター>-<seed>/` | 保存した失敗。seed は 16 進 |
| `last` | 直前の失敗へのシンボリックリンク |
| `run/` | 今走らせているケースの作業場所。`/dev/shm` が使えればそこへのシンボリックリンク（下を参照）。`-j` が 2 以上なら `run/1/`、`run/2/`、... に分ける |
| `bench/` | `st bench` で使った入力 |
| `make/` | `st make` の作業場所（終わると消す） |
| `classify/` | `st classify` が書いたラベルごとの入力の一覧（次の `st classify` で作り直す） |
| `bin/` | ビルド済みのバイナリと依存ファイル |
| `in.txt.bak` | 退避した手書きの in.txt（`st restore` で戻す） |
| `in.txt.sha1` | st が最後に書き出した in.txt の SHA-1 |

作業場所は、`/dev/shm`（メモリ上のファイルシステム）が使えれば `/dev/shm/cp-stress-test-<uid>/<問題のディレクトリのパスのハッシュ>/` に置き、`.stress/run` をそこへのシンボリックリンクにする。1 ケースごとにファイルを作って消すので、ディスクより速い（WSL では特に差が大きい）。`/dev/shm` が無いか書けないときは、今までどおり `.stress/run` に置く。

- 中身はメモリを使う。1 ケースぶん（`-j` なら本数ぶん）の入力と出力だけなので普段は小さいが、出力の大きいケースでは `--output-limit` までの大きさになりうる。
- 再起動で消える。失敗は `.stress/fail/` にコピーして保存するので、消えて困るものは無い。
- `st clean` で `/dev/shm` 側も消す。

失敗のディレクトリには、あるものだけ次のファイルが入る。

| ファイル | 内容 |
| --- | --- |
| `in.txt` | 入力 |
| `out_main.txt` `out_ref.txt` | main と愚直解の出力 |
| `stderr_main.txt` `stderr_ref.txt` `stderr_gen.txt` | それぞれの stderr |
| `stderr_checker.txt` `stdout_checker.txt` | checker の出力 |
| `transcript.txt` `stderr_interactor.txt` | インタラクティブのやり取りと interactor の stderr |
| `tags.txt` | gen が付けたタグ（`タグ<TAB>回数` を 1 行ずつ）。タグがあるときだけ |
| `meta.json` | 判定、理由、食い違った行番号（compare の WA のとき）、main と愚直解の実行時間（`time_main` `time_guchoku`、秒）、seed、cap、ジェネレーター、タグ、再現コマンド、モード、比較方法、TL、ソースのパスと SHA-1、日時 |

st が問題のディレクトリの in.txt を書くのは、失敗したとき（`--no-to-in` でなければ）と `st last --to-in`、`st restore` のときだけ。
