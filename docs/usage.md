# 使い方

問題のディレクトリ（`~/atcoder`）で `st` を使う。`st` は `python3 ~/cp-stress-test/stress.py` の alias（[README](../README.md)）。

```bash
st init            # gen.cpp の雛形を置く（-c で checker.cpp、-i で interactor.cpp も）
st                 # main.cpp と guchoku.cpp を gen.cpp の入力で 1000 回比べる
st -n 5000 --seed 42
st -g random -g all_same  # 使うジェネレーターを絞る
st -t 60           # 60 秒回す
st -j 4            # 4 本並列に回す（-j だけならコア数）
st -c              # checker.cpp でスペシャルジャッジ（--ref で愚直解の出力を第 3 引数に渡す）
st -i              # interactor.cpp でインタラクティブ（docs/interactive.md）
st --tl 1 --san    # TL 1 秒、ASan / UBSan / _GLIBCXX_DEBUG
st --cmp float:1e-6
st repro SEED:CAP:NAME    # 失敗時に表示されたケースを再現
st try                    # 手で書いた in.txt で main と愚直解を走らせて判定する
st make max -n 5 -o cases/  # 入力ファイルだけ書き出す
st bench max --tl 2       # 最大ケースで main の実行時間と最大メモリを測る（TLE なら終了コード 1）
st classify               # 小さい入力を愚直解の出力（答え）で分けて一覧にする（docs/classify.md）
st last --to-in    # 直前の失敗を表示して in.txt にコピー
st restore         # 退避した手書きの in.txt を戻す
st clean           # 保存した失敗を消す
```

| コマンド | 内容 |
| --- | --- |
| `st` / `st run` | ランダムテストを回す |
| `st repro` | 失敗したケースを 1 つ再現する |
| `st try` | 手で書いた入力で main と愚直解を走らせて判定する |
| `st make` | 入力ファイルだけ書き出す |
| `st bench` | 生成した入力で main の実行時間と最大メモリを測る |
| `st classify` | 小さい入力を愚直解の出力（答え）で分けて一覧にする |
| `st last` | 直前の失敗を表示する |
| `st restore` | 退避した手書きの in.txt を戻す |
| `st clean` | `.stress/` の失敗ケースを消す |
| `st init` | 雛形を置く |

`st` の後がコマンド名でなければ `st run` として扱う。オプションの一覧は `st --help`（`st run` のもの）や `st make --help` などで出る。

## 基本の流れ

1. `st init` で gen.cpp を置き、入力の生成を書く（[gen.cpp の書き方](gen.md)）。
2. main.cpp と guchoku.cpp を書いて `st`。全部一致すれば `OK  1000 cases  max main 3ms / guchoku 40ms` のように、main と愚直解それぞれの一番遅かった時間が出る（[実行時間の表示](#実行時間の表示)）。終了時には答えとタグの分布も出る（[答えとタグの分布](#答えとタグの分布)）。
3. 失敗すると、判定、入力、両方の出力、stderr と、再現用のコマンドを出して止まる。compare モードの WA で食い違いが 20 行目より後にあるときは、食い違った行の前後 3 行も行番号と `>` 付きで追加表示する。gen がタグを付けていれば `tags:` の行も出る（[タグ](gen.md#タグ)）。失敗した入力は in.txt にも書き出す（[in.txt への書き出し](#intxt-への書き出し)）。

```text
WA  token 1: main='5' ref='6'
case=9473625110285193:3:random  ->  st repro 9473625110285193:3:random
main 2ms  guchoku 15ms
tags: str=palindrome
---- input ----
...
saved: .stress/fail/20261103-151233-WA-random-0021a6c1f0e4b5e9
copied failing input -> in.txt
```

4. in.txt に入っているので、そのまま手元で実行して追える。直したら `st repro 9473625110285193:3:random` で同じケースを確かめる。

## st run

| オプション | 内容 |
| --- | --- |
| `-n N` `--iters N` | 回数（既定 1000） |
| `-t SEC` `--time SEC` | 回数の代わりに秒数で回す |
| `--big-iters N` | `-n` も `-t` も書かないとき、STRESS_BIG のジェネレーター 1 つあたりの回数（既定 20、0 以上）。0 なら回さない。STRESS_BIG だけを回すときは合計もこの回数で止まる |
| `--seed N` | 基準 seed（省略時はランダム。最後に `base_seed=...` と出る） |
| `-g NAME` `--gen NAME` | 使うジェネレーター。複数書ける、カンマ区切りも可。省略時は STRESS_BIG 以外を全部 |
| `--max-cap N` | cap の上限（[seed と cap](#seed-と-cap)） |
| `-j [N]` `--jobs [N]` | N 本並列に回す。N を省くか 0 ならコア数（既定は環境変数 `STRESS_JOBS`、無ければ 1。[並列実行](#並列実行)） |
| `--no-shrink` | 失敗したあと縮小しない |
| `--shrink-tries N` | 縮小で cap 1 つあたりに試す回数（既定 200） |
| `--shrink-time SEC` | 縮小にかける時間の上限（既定 20 秒） |
| `--no-stats` | 終了時に答えとタグの分布を出さない（[答えとタグの分布](#答えとタグの分布)） |

次のオプションは `st run` と `st repro` の両方で使える。`--no-to-in`、`--gen-tl`、`--gen-file` 以外は `st try` でも使える。

| オプション | 内容 |
| --- | --- |
| `--main SRC` | 解答（既定 main.cpp） |
| `--guchoku SRC` | 愚直解（既定 guchoku.cpp） |
| `-c [SRC]` `--checker [SRC]` | checker で判定する。SRC を省略すると checker.cpp（[checker.cpp の書き方](checker.md)）。愚直解は `--ref` のときだけ使う |
| `--ref` | checker モードでも愚直解を走らせ、出力を checker の第 3 引数で渡す |
| `-i [SRC]` `--interactor [SRC]` | インタラクティブ。SRC を省略すると interactor.cpp（[インタラクティブ問題](interactive.md)）。`-c` `--ref` `--cmp` とは一緒に使えない |
| `--cmp MODE` | 比較方法（[比較方法](#比較方法)） |
| `--tl SEC` | main の制限時間（既定 2 秒） |
| `--ref-tl SEC` | 愚直解の制限時間（既定 10 秒） |
| `--checker-tl SEC` | checker と interactor の制限時間（既定 10 秒） |
| `--output-limit MB` | main と愚直解が書ける出力の上限（既定 64 MB。[実行環境](#実行環境)） |
| `--no-to-in` | 失敗した入力を in.txt にコピーしない（[in.txt への書き出し](#intxt-への書き出し)） |
| `--no-leftover` | 入力の読み残しを調べない（[入力の読み残し](#入力の読み残し)）。`st bench` でも使える |
| `--gen-tl SEC` | gen の制限時間（既定 10 秒） |
| `--gen-file SRC` | ジェネレーターのソース（既定 gen.cpp） |
| `--san` `--cxxflags FLAGS` | [ビルド](#ビルド)の設定 |

制限時間は実時間で測る。

### 実行時間の表示

走らせている間の行と最後の `OK` の行に、main と愚直解それぞれの一番遅かった時間を出す。失敗の表示（`st last` も）には、そのケースでの両方の時間を出す。

```text
OK  1000 cases  max main 3ms / guchoku 40ms  5.2s  base_seed=...
```

- 愚直解を走らせないとき（checker モードで `--ref` なし、`-i`）は、今までどおり `max 3ms` のように main だけ出る。
- 失敗の表示では、main が TLE、RE、OLE なら愚直解は走らせないので main だけ出る。
- `-j` では、ほかのプロセスと同時に動くぶん、両方とも 1 本のときより少し長めに出る。

### 実行環境

main、愚直解、gen、checker、interactor は次の条件で動かす。

| 項目 | 内容 |
| --- | --- |
| スタック | 1024 MB まで（AtCoder と同じくメモリ制限まで使える）。深さ 100 万の再帰でも落ちない。`ulimit -s` の方が大きければそちら |
| 出力 | main と愚直解は、stdout と stderr のそれぞれに `--output-limit` MB（既定 64）まで書ける。超えるとその場で止まり、OLE（愚直解なら REF_OLE）になる |
| メモリ | 制限しない |

- 出力の上限は無限ループで出力し続けるバグでディスクを埋めないためのもの。保存される出力も上限までになる。
- 実行時間は、プログラムが終わった時点で測る（Linux の pidfd で待つので、数 ms 以上ずれない）。

### 判定の種類

| 判定 | 意味 | 保存 |
| --- | --- | --- |
| WA | 愚直解と出力が違う、checker / interactor が WA | する |
| RE | main が 0 以外で終わった、シグナルで落ちた | する |
| OLE | main の出力（stdout か stderr）が `--output-limit` を超えた | する |
| TLE | main が `--tl` を超えた | する |
| REF_RE / REF_TLE / REF_OLE | 愚直解が落ちた / `--ref-tl` を超えた / 出力が `--output-limit` を超えた | する |
| GEN_FAIL | gen が落ちた / `--gen-tl` を超えた | しない |
| CHECKER_FAIL / INTERACTOR_FAIL | checker が 0 と 1 以外で終わった（3、その他の値、例外やシグナル）、interactor が終了コード 3 で終わった、落ちた、どちらかが TL を超えた | しない |

保存しない 3 つは道具の側のバグなので、縮小せずにその場で止まり、終了コード 2 を返す。

## seed と cap

- ケース k（0 始まり）の seed は `splitmix64(base + k)`。
- ジェネレーターが複数あれば、ケースごとに順番に使う（1 つ目、2 つ目、...、1 つ目、...）。
- cap（`g.size()` の上限）はジェネレーターごとに 1 から始めて、そのジェネレーターを 10 回使うたびに 1 増やす。`--max-cap` を付けるとそこで止まる。
- 小さい入力から試すので、最初に見つかる失敗はたいてい小さい。

`--seed` を同じにすれば同じケースの列になる（gen.cpp とジェネレーターの数が同じなら）。

### 縮小

失敗した cap が 2 以上なら、同じジェネレーターでもっと小さい cap を試して、失敗する入力を探し直す（縮小）。

- 試す cap は 1、2、3、4、5、6、8、10、12、16、20、25、32、... のうち元の cap より小さいものと、元の cap の 1/2 と 3/4。小さい方から試す。
- 2 回に分けて探す。まず 1 回目に各 cap を 10 回ずつ（`--shrink-tries` が 10 未満ならその回数）試し、最初に失敗した cap を仮の答えにする。次に 2 回目で、仮の答えより小さい cap だけ（1 回目で 1 つも落ちなければ全部の cap）を合計 `--shrink-tries` 回（既定 200）まで試す。大きい cap でだけ落ちるバグでも、小さい cap の試行で時間切れになりにくい。
- 全体で `--shrink-time` 秒（既定 20）を超えたら打ち切り、これまでに見つけた一番小さい失敗（無ければ元の失敗）を残す。
- 縮小で見つかった失敗は判定の種類が元と違うこともある（WA で見つけて、小さい cap では RE など）。
- 縮小を始めるときに `WA at case=...; shrinking` のように元の失敗のケース ID を出す。
- 縮小中に Ctrl+C を押すと、縮小をやめてこれまでに見つけた一番小さい失敗（無ければ元の失敗）を保存して表示する（`shrink interrupted` と出る）。終了コードは 1。縮小の外で Ctrl+C を押したときは何も保存せずに止まる（終了コード 130）。
- 縮小中に GEN_FAIL、CHECKER_FAIL、INTERACTOR_FAIL が出たら、そのケースは採用せずに飛ばして縮小を続ける。終わったあとに `warning: 縮小中に道具の側の失敗が 3 回出た` のように回数と、最初のものの理由とケース ID を出す。cap 1 つにつき 200 回試すので、本体のループでは出なかった gen や checker のまれなバグがここで見つかることがある。

`--no-shrink` で縮小しない。

## 並列実行

`st -j 4` で 4 本並列に回す。`-j` だけ（または `-j 0`）ならコア数。`-j` を書かなければ環境変数 `STRESS_JOBS` の本数（`0` ならコア数）、それも無ければ 1 本ずつ回す。

- 並列にしても、ケース k の seed と cap は[seed と cap](#seed-と-cap)のとおりで変わらない。
- 失敗が複数出たら、番号が一番小さいケースを報告する。それより前のケースが終わるのを待ってから決めるので、同じ `--seed` なら `-j` の値によらず直列のときと同じ失敗になる（`found after N cases` の N も同じ）。
- 縮小も並列に試し、同じく番号が一番小さい失敗を採る。`--shrink-time` で打ち切ったときだけは、直列のときと結果が変わることがある。
- 並列中は CPU を取り合うので、実行時間が長めに出る。TLE か REF_TLE が出たら、ほかのケースを止めてそのケースだけ単独で測り直す。
  - 単独でも TLE ならそのまま失敗にする。
  - 単独なら通ったときは `warning: -j 4 では TLE だったケースが単独では通った（1850ms）` と出し、そこからは `-j 1` で回す。TL に近い解は直列で測った方が確かなため。
  - 単独では時間内に終わったが WA や RE だったときは `warning: -j 4 では TLE だったケースが単独では時間内に終わって WA だった` と出し、その失敗として報告する。このときも、そこからは `-j 1` で回す。
- 最後に出る `max ...ms` も、並列中は直列より大きめに出ることがある。
- `-c`、`--ref`、`-i` と一緒に使える。`-i` は main と interactor のやり取りを st が中継するので、クエリが多い問題では速くなりにくい。
- メモリは制限しないので、大きいケースを愚直解と一緒に何本も回すとメモリが足りなくなることがある。
- Ctrl+C を押すと、走っている子プロセスを全部止めてから抜ける。縮小中の Ctrl+C の動きは直列のときと同じ。
- `st repro`、`st make`、`st bench` は並列にしない（`st bench` は時間を測るのが目的なので 1 本ずつ）。
- `st classify` も `-j` を使える。書き方と既定値（`STRESS_JOBS`）は同じ（[st classify の並列実行](classify.md#並列実行)）。

### -j の本数の選び方

速くなる本数はマシンによってかなり違う。コア数ぶん並列にしても速くなるとは限らず、多すぎるとかえって遅くなることがある。何本か試して、一番速かった本数を環境変数 `STRESS_JOBS` に入れておくのがいい。

```bash
st -n 2000 --seed 1 -j 1
st -n 2000 --seed 1 -j 2
st -n 2000 --seed 1 -j 4
```

```bash
export STRESS_JOBS=2  # ~/.bashrc に書く。その場で st -j 4 や st -j 1 と書けばそちらが優先
```

- `STRESS_JOBS` が効くのは `st run` だけ。`st repro` などには関係しない。
- 整数でない値や負の値を入れると、`st run` が終了コード 2 で止まる。
- alias に `-j 2` を入れる方法は使えない。`st repro ...` が `st -j 2 repro ...` になり、`st run` の引数として読まれてエラーになるため。

数 ms で終わるケースを回すときは、main や愚直解の計算よりも、1 ケースごとのプロセスの起動（gen、main、愚直解の 3 回）が時間の多くを占める。そのため、プロセスの起動が並列に進まない環境では、本数を増やしても速くならない。

測った例（1 ケース数 ms で終わる問題）:

| 環境 | ケース数 | `-j 1` | `-j 2` | `-j 4` | `-j 6` |
| --- | --- | --- | --- | --- | --- |
| WSL2（6 コア 12 スレッド、メモリ使用率 86%） | 1000 | 4.6 秒 | 3.5 秒 | 4.7 秒 | 5.5 秒 |
| Linux（4 コア、tests/sample） | 2000 | 7.4 秒 | | 3.2 秒 | |

- WSL2 では、`/bin/true` を 4 本並列に起動すると 1 本のときの 3.5 倍かかった（Linux ではほぼ同じ）。つまりプロセスの起動がほぼ 1 本ずつしか進まないので、`-j 2` より増やすと待ちが増えるだけになる。メモリの空きが少ないと、さらに悪くなりやすい。
- 1 ケースが重い（main や愚直解が数百 ms かかる）ときは、起動よりも計算が多くを占めるので、本数を増やした分だけ速くなりやすい。

1 ケースあたりの st 自身の処理を軽くするため、次のようにしている。

- 静的リンク（`-static`）でビルドする。起動のたびの動的リンクが無くなり、1 回 0.5 ms ほど速く起動する（[ビルド](#ビルド)）。
- 作業場所を `/dev/shm`（メモリ上）に置く。1 ケースごとのファイルの作成と削除がディスクより速い（[.stress/ の中身](#stress-の中身)）。
- gen に渡す環境変数をケースごとに作り直さない。作業場所は消して作り直さず、中身だけ消す。

この 3 つを入れる前は、上の WSL2 の例で `-j 1` が 12〜13 秒かかっていた（静的リンクと環境変数で約 6.8 秒、`/dev/shm` で 4.6 秒）。

## 比較方法

`--cmp` で main と愚直解の出力の比べ方を選ぶ。checker や interactor を使うときは使わない。

| MODE | 比べ方 |
| --- | --- |
| `token`（既定） | 空白（スペース、改行など）で区切ったトークンの列が同じか。空白の量や行末の違いは無視する |
| `exact` | バイト列が完全に同じか。違うときは最初に違うバイトの位置を出す |
| `float` `float:EPS` | トークンごとに比べ、どちらも実数として読めれば `abs(main - ref) <= EPS * max(1, abs(ref))` なら同じとみなす（絶対誤差か相対誤差が EPS 以下）。EPS は 0 以上の有限の実数（省略時 1e-6）。実数として読めないトークンは文字列として比べる |

WA の理由には、最初に違ったトークンの番号と両方の値、またはトークン数の違いが出る。先頭 20 行の表示に加えて、最初に食い違った位置が 20 行目より後のときは、main と愚直解それぞれで食い違った行の前後 3 行を行番号と `>` 付きで追加表示する（`st last` でも同じ表示が出る）。

## st repro

```bash
st repro SEED:CAP:NAME [run と同じオプション]
```

- 失敗時の `case=...` をそのまま渡す。CAP を `-` にすると上限なし、NAME を省略すると先頭のジェネレーターを使う。
- 再現すれば失敗として保存し、表示する（終了コード 1）。再現しなければ `OK ... (再現しなかった)` と入力の場所を出す（終了コード 0）。GEN_FAIL、CHECKER_FAIL、INTERACTOR_FAIL のときは保存も in.txt への書き出しもせず、終了コード 2 を返す。
- 失敗時に表示される `st repro ...` には、そのとき使ったオプションのうち既定値と違うものが付く（`-c` / `-i`、`--ref`、`--main`、`--guchoku`、`--gen-file`、`--cmp`、`--tl`、`--ref-tl`、`--checker-tl`、`--gen-tl`、`--output-limit`、`--san`、`--cxxflags`、`--no-leftover`）。なのでそのまま打てば同じ条件で再現する。
- `st repro -c SEED:CAP:NAME` のように `-c` / `-i` の直後にケースを書くと、argparse の上ではケースが SRC として読まれる。この形（数字で始まり `:` で区切ったもの）は st がケースとして扱い直し、SRC は既定の checker.cpp / interactor.cpp にする。

## st try

```bash
st try [FILE ...] [run と同じ判定のオプション]
```

手で書いた入力で main と愚直解（または checker、interactor）を走らせて判定する。FILE を省略すると in.txt を使う。gen.cpp は使わないので、無くても動く。

```text
$ st try
build ok (0.0s)
WA  token 1: main='22' ref='24'
main 1ms  guchoku 1ms
---- input ----
6
2 1 4 6 9 2
---- main ----
22
---- guchoku ----
24
files: .stress/run/
```

- OK のときも `OK  main 1ms  guchoku 1ms` の行のあとに入力と出力（`-i` ならやり取り）を出す。入力の読み残しも `st run` と同じく調べて警告を出す。`-i` では main の時間とクエリの回数を出す。
- 判定のオプション（`-c`、`--ref`、`-i`、`--cmp`、`--tl`、`--ref-tl`、`--checker-tl`、`--output-limit`、`--main`、`--guchoku`、`--no-leftover`）とビルドのオプション（`--san`、`--cxxflags`）は `st run` と同じ。`-i` のときは FILE を interactor の第 1 引数に渡す。
- 比較モードで guchoku.cpp が無ければ、`guchoku.cpp が無いので main だけ動かす（判定はしない）` と出して main だけを走らせ、`done  main 1ms` と出力を出す。`--guchoku` で別の名前を書いたときは、無ければエラーになる。
- 失敗しても `.stress/fail/` に保存しないし、in.txt も書き換えない。最後に走らせたファイルは `.stress/run/` に残る。
- FILE は `.stress/run/in.txt`（直前の `st try` や `st repro` の入力）や、`st try <(printf '3\n1 2 3\n')` のようなプロセス置換でもいい。
- FILE を複数渡すと（`st try cases/*.txt` など）1 ファイル 1 行で判定と時間を出し、失敗したものだけ、その行のすぐ後に入力と出力を出す。
- `st try -c in.txt` のように `-c` / `-i` の直後に C++ のソース（`.cpp` `.cc` `.cxx` `.c++` `.C`）でないファイルを書くと、st はそれを FILE として扱い直し、SRC は既定の checker.cpp / interactor.cpp にする。
- 終了コードは、全部 OK（または判定なし）なら 0、WA などがあれば 1、CHECKER_FAIL か INTERACTOR_FAIL があれば 2。

## st make

```bash
st make [NAME ...] [-n N] [--seed S] [--cap C] [-o DIR]
```

ジェネレーターの入力ファイルだけを書き出す。main や愚直解はビルドしない。

| オプション | 内容 |
| --- | --- |
| `NAME ...` | ジェネレーターの名前。省略時は STRESS_BIG のもの、なければ全部 |
| `-n N` `--count N` | ジェネレーターごとの個数（既定 5） |
| `--seed S` | 基準 seed（省略時はランダム） |
| `--cap C` | cap（省略時は上限なし） |
| `-o DIR` `--out DIR` | 出力先（既定 `cases/`） |

ファイル名は `<ジェネレーター>-01.txt`、`<ジェネレーター>-02.txt`、...。同じ名前のファイルは上書きする。ビルドのオプション（`--gen-file`、`--san`、`--cxxflags`、`--gen-tl`）も使える。

## st bench

```bash
st bench [NAME ...] [-n N] [--seed S] [--cap C] [--tl SEC] [--main SRC]
```

生成した入力で main だけを走らせ、ケースごとの実行時間と最大メモリ使用量（RSS、MB）を出す。

| オプション | 内容 |
| --- | --- |
| `NAME ...` `--seed S` `--cap C` | `st make` と同じ |
| `-n N` `--count N` | ジェネレーターごとの個数（既定 3） |
| `--tl SEC` | 制限時間（既定 2 秒） |
| `--output-limit MB` | 出力の上限（既定 64 MB） |
| `--main SRC` | 解答（既定 main.cpp） |

ビルドのオプションも使える。

- `--tl` の 8 割を超えたケースは黄色で出す。
- 最大メモリは `wait4` の `ru_maxrss` で測る。Linux では親プロセス（Python）の使用量より小さい値は親の値（十数〜数十 MB 程度）で下限が付く。
- TLE、RE、OLE が 1 つでもあれば終了コード 1、なければ一番遅かった時間と最大のメモリ使用量を出して 0。
- 使った入力は `.stress/bench/` に残る（次の `st bench` で消える）。

## st classify

```bash
st classify [NAME ...] [-n N] [--seed S] [--max-cap C] [--prog guchoku|main] [--label raw|nonzero|sign|PROG]
```

小さい入力をたくさん作り、愚直解（`--prog main` なら main）の出力で分けて `.stress/classify/<ラベル>.txt` に書き出す。ゲーム問題などで、小さい入力ごとの答えを並べて規則を探すためのもの。ターミナルにはラベルごとの件数と、小さい順に数件の例を出す。同じ入力は 1 回だけ数える。`-j` で並列に回せる（結果は `-j 1` と同じ）。cap は `st run` と同じく 1 から増え、`--max-cap`（既定 5）で止まる。

分け方、ファイルの形、自作のラベルのプログラムの書き方、失敗したときの動きは [st classify](classify.md) にまとめた。

## st last

直前に保存した失敗（`.stress/last`）を、走らせたときと同じ形で表示する。

| オプション | 内容 |
| --- | --- |
| `--to-in` | 失敗した入力を in.txt にコピーする |

- `--to-in`: `st run` や `st repro` を `--no-to-in` 付きで走らせたあとや、in.txt を書き換えたあとに使う。退避のしかたは自動の書き出しと同じ（[in.txt への書き出し](#intxt-への書き出し)）。

## st restore

`.stress/in.txt.bak` を in.txt に戻す。

| オプション | 内容 |
| --- | --- |
| `--force` | 今の in.txt を手で書き換えていても上書きする |

- 今の in.txt が st の書き出したものでなく（手で書き換えていて）、`.bak` とも違うときは、消さないように止まる。`--force` で上書きする。
- 戻したあとの in.txt は手書きとして扱うので、次に失敗したときはまた `.bak` に退避する。

## in.txt への書き出し

`st run` と `st repro` は失敗すると入力を問題のディレクトリの in.txt にコピーする。`--no-to-in` を付けるとコピーしない。

- st は書き出した in.txt の SHA-1 を `.stress/in.txt.sha1` に残す。
- コピーの前に in.txt があり、空でなく、中身がそれと違う（手で書いた、書き換えた）ときだけ `.stress/in.txt.bak` に退避する。
- st が書き出したものを上書きするときは退避しないので、失敗が続いても `.bak` には手書きの in.txt が残る。
- 退避は 1 つだけ。手書きの in.txt を書き換えて、また失敗すると `.bak` はその新しい方になる。

## 入力の読み残し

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

### しくみ

st は main と愚直解のビルドに `-include stress/leftover.hpp` を足す（PCH の `-include` より後ろ）。main.cpp を書き換える必要はなく、提出するコードにも入らない。

- `stress/leftover.hpp` はグローバル変数を 1 つ置き、プログラムが終わるとき（main の return か `exit`）に調べる。`quick_exit` や `_Exit`、落ちたときは調べない。
- 調べるのは stdin が通常のファイルのとき（`./a.out < in.txt`）だけ。パイプや端末では何もしない。
- ストリームからは何も読まない。ファイルの読み取り位置から cin と stdio のバッファに残っている分を引いて「どこまで読んだか」を求め、ファイルをそこから読み直して空白以外があるかを見る。`cin`（`sync_with_stdio(false)` でも）、`scanf`、`getchar` で読むコードで使える。
- `read(0, ...)` で自前のバッファに読む高速入力では、バッファに残った分が見えないので見逃すことがある。`mmap` で読むコードでは読み残しと誤って出る。
- 見つけると stderr に `[leftover] 入力を読み残しています: 3 行目から（残り 1 行）: 5 3 2` と出す。st が付ける `-DSTRESS_LEFTOVER_NAME=main` があれば、ケースのディレクトリに `leftover_main.txt` も書き、st はそれを数える。

### 手元で実行するときも調べる

自分のビルドスクリプトに `-include` を 1 行足せば、`./a.out < in.txt` で実行したときも stderr に警告が出る（出力や終了コードはそのまま）。PCH を使っているなら、PCH の `-include` より後ろに置く（前にあると PCH が使われなくなる）。

```bash
CXX_FLAGS+=(-include "$PCH_HDR")                                  # PCH（あれば）
CXX_FLAGS+=(-include "$HOME/cp-stress-test/stress/leftover.hpp")  # その後ろに足す
g++ "${CXX_FLAGS[@]}" "$SOURCE_FILE"
```

## 答えとタグの分布

`st run` が終わったとき（OK でも失敗でも）、愚直解の出力の先頭トークンの分布と `g.tag` の件数を出す。1000 ケース通ったが実は全部 `No` だった、想定していた形が出ていなかった、といった偏りに気づくためのもの。

```text
OK  1000 cases  max main 3ms / guchoku 40ms  2.1s  base_seed=...
答え: Yes 512 (51%), No 488 (49%)
タグ: tree=random 298, tree=binary 144, tree=path 143, tree=star 142, tree=deep 138, tree=caterpillar 135
```

- **答え（先頭トークン）**: 愚直解を走らせたケースが 2 件以上あるときに対象になる（`--ref` なしの checker モードやインタラクティブでは出さない）。各ケースで愚直解の出力の最初の空白区切りトークンだけを読むので、初手が `Yes` / `No` で後ろに構成を続ける問題でも偏りを見つけられる。空出力は `(empty)` と数え、40 文字を超えるトークンは末尾を `...` で省略する。
  - 種類数が 5 種類以下なら、全種類の件数と割合を多い順に出す。10 ケース以上で 1 種類しか出なかったときは `warning: 答え（先頭トークン）がすべて同じです: ...` と出す。
  - 種類数が 6 種類以上（数値を出す問題など）のときは、10 ケース以上で最多のトークンが 8 割以上を占めたときだけ `warning: 答え（先頭トークン）が偏っています: ...` と出し、そうでなければ出さない。
- **タグ**: `g.tag`（`g.tree` / `g.seq` などが自動で付ける形タグを含む）が使われたケース数を多い順に最大 10 種類まで出す（11 種類以上あるときは `他 N 種類`）。モードによらず出す。
- `--no-stats` を付けるとどちらも出さない。

## st clean

`.stress/` の fail、run、last、bench、make、classify と、`/dev/shm` に置いた作業場所を消す。

| オプション | 内容 |
| --- | --- |
| `--all` | ビルド済みのバイナリ（`.stress/bin/`）も消す |

## st init

stress-test の `templates/` から雛形をコピーする。

```bash
st init            # gen.cpp
st init -c         # gen.cpp と checker.cpp
st init -i         # gen.cpp と interactor.cpp
st init gen2.cpp   # gen.cpp の雛形を gen2.cpp という名前で置く
```

| オプション | 内容 |
| --- | --- |
| `NAME` | 置くファイルの名前（gen.cpp だけを置くとき） |
| `-c` `--checker` | checker.cpp の雛形も置く |
| `-i` `--interactor` | interactor.cpp の雛形も置く |
| `--force` | 同じ名前のファイルがあっても上書きする |

- 同じ名前のファイルがあれば飛ばす。
- `NAME`: `-c` や `-i` と一緒に書いた名前は無視する。

## ビルド

main、愚直解、gen、checker、interactor を並列にビルドする。フラグは `-std=gnu++20 -O2 -DLOCAL -static`（`--san` のときは `-static` なし）。

| オプション | 内容 |
| --- | --- |
| `--san` | `-fsanitize=address,undefined -fno-omit-frame-pointer -g -D_GLIBCXX_DEBUG` を足す |
| `--cxxflags "..."` | さらにフラグを足す。環境変数 `STRESS_CXXFLAGS` でもいい（`--cxxflags` が優先）。空白を含む引数もクォートして書ける。`-` で始まるときは `--cxxflags=-O0` や `--cxxflags="-O0 -g"` のように `=` でつなぐ |

- include パスには stress-test のディレクトリ（`stress/gen.hpp` などを読むため）、ACL、`$CP_LIBRARY_DIR`（既定 `~/cp-library`）を入れる。ACL は環境変数 `ACL_DIR`、なければ問題のディレクトリの `ac-library/` を使う（`atcoder/` を含むディレクトリを指す）。
- 問題のディレクトリに `pch_acl.hpp.gch` があり、ソースが `#include <atcoder/...>` を含むときは、`-include pch_acl.hpp` を付けてプリコンパイル済みヘッダを使う。main と愚直解だけで、`--san` のときは使わない。`pch_acl.hpp` 本体が無くフラグ不一致で `.gch` を使えなかったときは、PCH なしで自動でやり直す。
- `-static`（静的リンク）は、起動のたびの動的リンクを省いて 1 回 0.5 ms ほど速く起動するため。数 ms で終わるケースを何千回も回すときに効く。libstdc++ や libc の静的ライブラリが無くてリンクに失敗したときは、`-static` なしで自動でやり直す。
- main と愚直解には `-include stress/leftover.hpp -DSTRESS_LEFTOVER_NAME=main`（愚直解は `=ref`）を足す（[入力の読み残し](#入力の読み残し)）。`--no-leftover` のときは足さない。
- バイナリは `.stress/bin/<種類>-<ハッシュ>` に置く。ハッシュはソースのパスとフラグから作るので、`--san` の有無などで別のバイナリになる。
- ソースか、それが include しているファイルが変わったときだけ再ビルドする。

ビルドに失敗したらエラーを出して終了コード 2 で止まる。

## .stress/ の中身

| パス | 内容 |
| --- | --- |
| `fail/<日時>-<判定>-<ジェネレーター>-<seed>/` | 保存した失敗。seed は 16 進 |
| `last` | 直前の失敗へのシンボリックリンク |
| `run/` | 今走らせているケースの作業場所。`/dev/shm` が使えればそこへのシンボリックリンク（下を参照）。`-j` が 2 以上なら `run/1/`、`run/2/`、... に分ける |
| `bench/` | `st bench` で使った入力 |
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

## 終了コード

| コード | 意味 |
| --- | --- |
| 0 | 全部 OK（`st repro` では再現しなかった、`st try` では判定なしも含む） |
| 1 | 失敗を見つけた（`st bench` では TLE、RE、OLE があった。`st classify` では分類に使うプログラムが TLE、RE、OLE になった） |
| 2 | ビルドや引数のエラー、GEN_FAIL、CHECKER_FAIL、INTERACTOR_FAIL、LABEL_FAIL（`st classify`） |
| 130 | Ctrl+C で止めた（走っていた main なども止める。縮小中の Ctrl+C は 1） |
