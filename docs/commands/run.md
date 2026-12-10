# st run

```bash
st [run] [オプション]
```

gen.cpp で入力を作り、main.cpp と guchoku.cpp（または checker、interactor）で判定することを何度もくり返す。`st` の後がコマンド名でなければ `st run` になるので、ふつうは `st` だけ打てばいい。

## 基本の流れ

1. `st init` で gen.cpp を置き、入力の生成を書く（[gen.cpp の書き方](../gen/README.md)）。
2. main.cpp と guchoku.cpp を書いて `st`。全部一致すれば `OK  1000 cases  max main 3ms / guchoku 40ms` のように、main と愚直解それぞれの一番遅かった時間が出る（[実行時間の表示](../verdict.md#実行時間の表示)）。終了時には答えとタグの分布も出る（[答えとタグの分布](#答えとタグの分布)）。
3. 失敗すると、判定、入力、両方の出力、stderr と、再現用のコマンドを出して止まる。compare モードの WA で食い違いが 20 行目より後にあるときは、食い違った行の前後 3 行も行番号と `>` 付きで追加表示する。gen がタグを付けていれば `tags:` の行も出る（[タグ](../gen/output.md#タグ)）。失敗した入力は in.txt にも書き出す（[in.txt への書き出し](../in-txt.md)）。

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

## st run のオプション

| オプション | 内容 |
| --- | --- |
| `-n N` `--iters N` | 回数（既定 1000） |
| `-t SEC` `--time SEC` | 回数の代わりに秒数で回す |
| `--big-iters N` | `-n` も `-t` も書かないとき、`-g` で選んだ STRESS_BIG のジェネレーター 1 つあたりの回数（既定 20、0 以上）。0 なら回さない。STRESS_BIG だけを回すときは合計もこの回数で止まる |
| `--seed N` | 基準 seed（省略時はランダム。最後に `base_seed=...` と出る） |
| `-g NAME` `--gen NAME` | 使うジェネレーター。複数書ける、カンマ区切りも可。省略時は STRESS_BIG 以外を全部 |
| `--max-cap N` | cap の上限（[seed と cap](../seed.md#seed-と-cap)） |
| `-j [N]` `--jobs [N]` | N 本並列に回す。N を省くか 0 ならコア数（既定は環境変数 `STRESS_JOBS`、無ければ 1。[並列実行](../parallel.md)） |
| `--no-shrink` | 失敗したあと縮小しない（[縮小](../seed.md#縮小)） |
| `--shrink-tries N` | 縮小で cap 1 つあたりに試す回数（既定 200） |
| `--shrink-time SEC` | 縮小にかける時間の上限（既定 20 秒） |
| `--no-stats` | 終了時に答えとタグの分布を出さない（[答えとタグの分布](#答えとタグの分布)） |

## 判定とビルドのオプション

次のオプションは `st run` と `st repro` の両方で使える。`--no-to-in`、`--gen-tl`、`--gen-file` 以外は `st try` でも使える。ほかのコマンドで使えるものは[コマンド一覧](README.md#どのコマンドで使えるか)にまとめた。

| オプション | 内容 |
| --- | --- |
| `--main SRC` | 解答（既定 main.cpp） |
| `--guchoku SRC` | 愚直解（既定 guchoku.cpp） |
| `-c [SRC]` `--checker [SRC]` | checker で判定する。SRC を省略すると checker.cpp（[checker.cpp の書き方](../checker.md)）。愚直解は `--ref` のときだけ使う |
| `--ref` | checker モードでも愚直解を走らせ、出力を checker の第 3 引数で渡す |
| `-i [SRC]` `--interactor [SRC]` | インタラクティブ。SRC を省略すると interactor.cpp（[インタラクティブ問題](../interactive.md)）。`-c` `--ref` `--cmp` とは一緒に使えない |
| `--cmp MODE` | 比較方法（[比較方法](../verdict.md#比較方法)） |
| `--tl SEC` | main の制限時間（既定 2 秒） |
| `--ref-tl SEC` | 愚直解の制限時間（既定 10 秒） |
| `--checker-tl SEC` | checker と interactor の制限時間（既定 10 秒） |
| `--output-limit MB` | main と愚直解が書ける出力の上限（既定 64 MB。[実行環境](../verdict.md#実行環境)） |
| `--no-to-in` | 失敗した入力を in.txt にコピーしない（[in.txt への書き出し](../in-txt.md)） |
| `--no-leftover` | 入力の読み残しを調べない（[入力の読み残し](../leftover.md)）。`st bench` でも使える |
| `--gen-tl SEC` | gen の制限時間（既定 10 秒） |
| `--gen-file SRC` | ジェネレーターのソース（既定 gen.cpp） |
| `--san` `--cxxflags FLAGS` | [ビルド](../build.md)の設定 |

制限時間は実時間で測る。判定の種類と比較方法は[判定と実行環境](../verdict.md)にある。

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
