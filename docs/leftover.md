# 入力の読み残し

main と愚直解が入力を最後まで読まずに終わったら、警告を出す。複数テストケースの問題の gen.cpp や in.txt を使い回して、先頭の T を n と読み違えたまま OK になる、といった取り違えに気づくためのもの。判定は変えない（OK は OK のまま、止まりもしない）。

```text
OK  1000 cases  max main 3ms / guchoku 40ms  2.1s  base_seed=...
warning: main が 1000 ケース中 1000 ケースで入力を読み残しています
  例: case=1234567:1:gen  3 行目から（残り 1 行）: 5 3 2
warning: guchoku が 1000 ケース中 1000 ケースで入力を読み残しています
  例: case=1234567:1:gen  3 行目から（残り 1 行）: 5 3 2
```

- `st run` は件数と、一番手前のケースを例として 1 つ出す（`-j` でも同じ例になる）。失敗が見つかったときも、それまでの件数を出す。
- `st repro`、`st try`、`st bench` はケースごとに出す。
- 「答えが決まったら残りを読まずに return」する正しいコードでも出る。一部のケースだけなら、たいていそれ。全部のケースで出ていたら、読み方そのものを疑う。
- 調べるのは main と愚直解だけ。gen、checker、interactor は調べない。`-i` では main の stdin がパイプなので、何もしない。
- `--no-leftover` で切れる。

## しくみ

st は main と愚直解のビルドに `-include stress/leftover.hpp` を足す（PCH の `-include` より後ろ）。main.cpp を書き換える必要はなく、提出するコードにも入らない。

- `stress/leftover.hpp` はグローバル変数を 1 つ置き、プログラムが終わるとき（main の return か `exit`）に調べる。`quick_exit` や `_Exit`、落ちたときは調べない。
- 調べるのは stdin が通常のファイルのとき（`./a.out < in.txt`）だけ。パイプや端末では何もしない。
- ストリームからは何も読まない。ファイルの読み取り位置から cin と stdio のバッファに残っている分を引いて「どこまで読んだか」を求め、ファイルをそこから読み直して空白以外があるかを見る。`cin`（`sync_with_stdio(false)` でも）、`scanf`、`getchar` で読むコードで使える。
- `read(0, ...)` で自前のバッファに読む高速入力では、バッファに残った分が見えないので見逃すことがある。`mmap` で読むコードでは読み残しと誤って出る。
- 見つけると stderr に `[leftover] 入力を読み残しています: 3 行目から（残り 1 行）: 5 3 2` と出す。st が付ける `-DSTRESS_LEFTOVER_NAME=main` があれば、ケースのディレクトリに `leftover_main.txt` も書き、st はそれを数える。

## 手元で実行するときも調べる

自分のビルドスクリプトに `-include` を 1 行足せば、`./a.out < in.txt` で実行したときも stderr に警告が出る（出力や終了コードはそのまま）。PCH を使っているなら、PCH の `-include` より後ろに置く（前にあると PCH が使われなくなる）。

```bash
CXX_FLAGS+=(-include "$PCH_HDR")                                  # PCH（あれば）
CXX_FLAGS+=(-include "$HOME/cp-stress-test/stress/leftover.hpp")  # その後ろに足す
g++ "${CXX_FLAGS[@]}" "$SOURCE_FILE"
```
