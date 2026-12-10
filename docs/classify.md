# 小さい入力の答えを一覧にする（st classify）

ゲーム問題などで「小さい入力ごとの答え」を並べて、規則を見つける（エスパーする）ための道具。今の gen.cpp で小さい入力をたくさん作り、愚直解の出力で入力を分けて、ラベルごとのファイルに書き出す。

```bash
st classify                        # guchoku.cpp の出力そのままで分ける
st classify --label nonzero        # 出力が 0 か、それ以外か
st classify --label sign           # 出力が負・0・正のどれか
st classify --label ./label        # 自作のプログラムでラベルを付ける（label.cpp ならビルドする）
st classify --prog main            # main.cpp の出力で分ける
st classify -n 5000 --max-cap 8    # 入力の数と大きさ
```

main.cpp は要らない（`--prog main` のときは逆に guchoku.cpp が要らない）。

## 例

石の山がいくつかある Nim で、先手が勝つなら `First`、負けるなら `Second` を出す愚直解の場合。

```text
$ st classify --seed 1
build ok (4.4s)
prog=guchoku label=raw gens=nim max_cap=5 n=1000 base_seed=1
417 distinct inputs (583 duplicates skipped)  2 labels  max guchoku 3ms  2.0s
First     311 (75%)  .stress/classify/First.txt
    1 | 1  case=13647215125184110592:1:nim
    1 | 2  case=10682531704454680323:2:nim
    1 | 3  case=10905525725756348110:1:nim
Second    106 (25%)  .stress/classify/Second.txt
    1 | 0  case=10451216379200822465:1:nim
    2 | 0 0  case=17850908991922152408:5:nim
    2 | 1 1  case=4824385676517010403:5:nim
```

ラベルごとに件数と割合、ファイルの場所、小さい順に数件の例を出す。例は入力の改行を ` | ` にして 1 行で見せる（100 文字を超えたら `...` で切る）。全部の入力はファイルで見る。

```text
$ cat .stress/classify/Second.txt
# Second 106

## 10451216379200822465:1:nim
1
0

## 17850908991922152408:5:nim
2
0 0

## 4824385676517010403:5:nim
2
1 1
...
```

## 入力の作り方

- gen.cpp をそのまま使う。ジェネレーターは `st run` と同じく、名前を書かなければ STRESS_BIG 以外の全部（`st classify nim big` のように名前を並べると、そのジェネレーターだけ。STRESS_BIG も書けば使える）。
- ケースの並びは `st run` と同じ。同じ `--seed` なら `st run` と同じ入力が同じ順に出る。cap は 1 から始まって 10 ケースごとに 1 増え、`--max-cap`（既定 5）で止まる（[サイズと cap](gen.md#サイズと-cap)）。`g.size(1, 30)` と書いてあれば、n は 5 までになる。
- `-n`（既定 1000）は作る入力の数で、ジェネレーター全部を合わせた数。小さい入力では同じものが何度も出るので、同じ入力（バイト列として同じもの）は 2 回目からは飛ばす（愚直解も走らせない）。飛ばした数は `duplicates skipped` に出る。
- 小さい入力を全部漏れなく並べる（全列挙する）機能は無い。足りなければ `-n` を増やす。

## 分け方（--label）

| 値 | ラベル |
| --- | --- |
| `raw`（既定） | 出力の文字列そのまま。行末の空白と、先頭と末尾の空行は無視する（それ以外の改行は残る） |
| `nonzero` | `zero` か `nonzero`。出力が数 1 つでなければエラー |
| `sign` | `negative`、`zero`、`positive` のどれか。出力が数 1 つでなければエラー |
| それ以外 | ラベルを出すプログラム（下を参照） |

`nonzero` と `sign` の数は、整数（桁数の制限なし）か小数（`1e-9` なども可）。

### 自作のラベルのプログラム

```bash
st classify --label ./label      # label.cpp があればビルドして使い、無ければ ./label を実行する
st classify --label label.cpp    # .cpp を直接渡してもいい
st classify --label ./label.sh   # 実行できるスクリプトでもいい
```

`raw` / `nonzero` / `sign` と同じ名前のプログラムを使うときは `./sign` のように書く。プログラムは次のように動かす。

- 標準入力: 愚直解（`--prog main` なら main）の出力
- 第 1 引数: 入力ファイルのパス（入力も見て分けたいとき用）
- 第 2 引数: 出力ファイルのパス（標準入力と同じ中身）
- 標準出力の最初の空でない行（前後の空白は落とす）がラベルになる

C++ なら例えば次のように書く。答えと n の偶奇の組で分ける例。

```cpp
#include <bits/stdc++.h>
int main(int argc, char** argv) {
    std::string ans;
    std::cin >> ans;               // 愚直解の出力
    std::ifstream in(argv[1]);     // 入力
    int n;
    in >> n;
    std::cout << ans << "-n" << (n % 2 ? "odd" : "even") << "\n";
}
```

- `.cpp` は gen.cpp と同じフラグでビルドする（`--cxxflags` や `--san` も効く。PCH は使わない）。
- 0 以外で終わった、制限時間（`--label-tl`、既定 10 秒）を超えた、何も出さなかったときは、そのケースの入力と出力を出して `LABEL_FAIL` で止まる（終了コード 2）。

## ファイル

- `.stress/classify/<ラベル>.txt` に書く。実行のたびにディレクトリごと作り直すので、前回のファイルは残らない。
- 先頭の行は `# <ラベル> <件数>`。そのあと、ケースごとに `## SEED:CAP:NAME` の行と入力そのままが続き、ケースの間は空行 1 つ。
- 並びは入力の長さ（バイト数）が短い順、同じ長さなら文字列として小さい順。
- `## ` の行は `st repro` にそのまま渡せる（`st repro` は main と愚直解を両方使うので、どちらも要る）。
- ファイル名に使えない文字（空白、改行、`/`、`\`、制御文字）は `_` にする。変えたとき、60 文字を超えるとき、`.` で始まるとき、大文字と小文字だけ違うラベルがあるときは、名前の後ろにラベルのハッシュ 8 桁を付ける（例: `1_a_b-06c58342.txt`）。見出しとターミナルでは、改行を `\n`、空の出力を `(empty)` と書く。

## ラベルの並び

ターミナルに出す順は次のとおり。

- `nonzero` は `zero`、`nonzero` の順。`sign` は `negative`、`zero`、`positive` の順。
- それ以外で、ラベルが全部 1 つの数なら数の小さい順（`-1`、`0`、`2`、`10`）。
- そうでなければ文字列の順。

## 失敗したとき

愚直解（`--prog main` なら main）が TLE、RE、OLE になったら、`st run` と同じくその 1 件で止まる（終了コード 1）。

```text
REF_RE  guchoku: signal SIGABRT
case=16927763432924390401:4:nim  ->  st repro 16927763432924390401:4:nim --guchoku guchoku_re.cpp
---- input ----
4
2 2 3 3
---- stderr_ref.txt ----
boom n=4
---- classified so far ----  16 distinct inputs
First      10 (62%)  .stress/classify/First.txt
...
```

- 判定（愚直解なら `REF_TLE` / `REF_RE` / `REF_OLE`、main なら `TLE` / `RE` / `OLE`）、ケースと `st repro` のコマンド、入力、stderr を出す。
- そこまでに分けた分も表示し、ファイルにも書く。1 件目で止まったときはファイルを作らない。
- 失敗を `.stress/fail/` には保存しないし、in.txt にも書かない。保存したいときは表示された `st repro` を打つ。
- gen が失敗したら `GEN_FAIL` で止まる（終了コード 2）。

## 入力の読み残し

`st run` と同じく、分類に使うプログラムが入力を読み残していたら、最後に件数と例を警告として出す（[入力の読み残し](usage.md#入力の読み残し)）。読み残しは入力の形の読み違いのことが多く、そのまま分けると間違った表ができる。`--no-leftover` で調べない。

## オプション

| オプション | 内容 |
| --- | --- |
| `NAME ...` | ジェネレーターの名前。省略時は STRESS_BIG 以外の全部 |
| `-n N` `--iters N` | 作る入力の数（ジェネレーター全部で、同じ入力も 1 回と数える。既定 1000） |
| `--seed S` | 基準 seed（省略時はランダム） |
| `--max-cap C` | cap の上限（既定 5） |
| `--prog guchoku\|main` | 出力で分けるプログラム（既定 guchoku） |
| `--label MODE` | 分け方: `raw`（既定）/ `nonzero` / `sign` / プログラム |
| `--examples K` | ラベルごとにターミナルに出す例の数（既定 3。0 なら出さない） |
| `--main SRC` `--guchoku SRC` | 解答と愚直解のソース（既定 main.cpp、guchoku.cpp） |
| `--tl SEC` | main の制限時間（既定 2 秒） |
| `--ref-tl SEC` | 愚直解の制限時間（既定 10 秒） |
| `--label-tl SEC` | ラベルのプログラムの制限時間（既定 10 秒） |
| `--output-limit MB` | 出力の上限（既定 64 MB） |
| `--no-leftover` | 入力の読み残しを調べない |

ビルドのオプション（`--gen-file`、`--san`、`--cxxflags`、`--gen-tl`）も使える。

## しないこと

- 「n が偶数のとき全部 First」のような規則を自動で見つけることはしない。当てにならない候補がたくさん出て、かえって見づらくなるため。ファイルを見て自分で考える。
- 並列実行（`-j`）はまだ無い。
