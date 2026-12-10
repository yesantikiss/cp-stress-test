# 目的から探す

やりたいことから、使うコマンドや関数を引くページ。細かい説明はリンク先のページにある。

| やりたいこと | 使うもの |
| --- | --- |
| [とりあえず main と愚直解を比べたい](#とりあえず-main-と愚直解を比べたい) | `st init`、`st` |
| [小さい入力の答えを並べて規則を探したい（エスパーしたい）](#小さい入力の答えを並べて規則を探したいエスパーしたい) | `st classify` |
| [TLE しないか確かめたい](#tle-しないか確かめたい) | `STRESS_BIG`、`st bench` |
| [最悪ケースの入力を作りたい](#最悪ケースの入力を作りたい) | 形を選べる関数、`highly_composite` |
| [入力ファイルだけ欲しい](#入力ファイルだけ欲しい) | `st make` |
| [答えが複数ある問題を試したい](#答えが複数ある問題を試したい) | `st -c`、`--ref` |
| [実数の誤差を許して比べたい](#実数の誤差を許して比べたい) | `--cmp float:EPS` |
| [インタラクティブ問題を試したい](#インタラクティブ問題を試したい) | `st -i`、`Adaptive` |
| [RE の原因（範囲外アクセスなど）を見つけたい](#re-の原因範囲外アクセスなどを見つけたい) | `--san` |
| [失敗した入力でデバッグしたい](#失敗した入力でデバッグしたい) | in.txt、`st repro`、`st last` |
| [手で書いた入力で試したい](#手で書いた入力で試したい) | `st try` |
| [コーナーケースも混ぜたい](#コーナーケースも混ぜたい) | `STRESS_GEN` を複数、`.shape` |
| [テストが偏っていないか確かめたい](#テストが偏っていないか確かめたい) | 答えとタグの分布、`g.tag` |
| [入力の読み違いに気づきたい](#入力の読み違いに気づきたい) | 入力の読み残しの警告 |
| [もっと速く、もっと長く回したい](#もっと速くもっと長く回したい) | `-j`、`STRESS_JOBS`、`-t` |
| [同じケースの列をもう一度回したい](#同じケースの列をもう一度回したい) | `--seed`、`-g` |
| [「u < v」や 0 始まりの制約に合わせたい](#u--vや-0-始まりの制約に合わせたい) | `.ordered`、`g.one_indexed` |
| [前の答えで復号するクエリを作りたい](#前の答えで復号するクエリを作りたい) | gen.cpp の中で答えを計算する |

## とりあえず main と愚直解を比べたい

```bash
st init      # gen.cpp の雛形を置く
st           # main.cpp と guchoku.cpp を 1000 回比べる
```

gen.cpp には問題の入力の形を書く。サイズは `g.size(lo, hi)` で決めると小さい入力から順に試される（[gen.cpp](gen/README.md)、[サイズと cap](gen/basics.md#サイズと-cap)）。流れは [st run](commands/run.md#基本の流れ) にある。

## 小さい入力の答えを並べて規則を探したい（エスパーしたい）

ゲーム問題などで、小さい入力ごとの答えを並べて眺めたいときは `st classify` を使う。gen.cpp と guchoku.cpp だけで動く。

```bash
st classify                 # 愚直解の出力ごとに .stress/classify/<答え>.txt に分ける
st classify --label sign    # 負・0・正で分ける
st classify --prog main     # 愚直解の代わりに main の出力で分ける
```

ラベルを自分で決めるプログラムも書ける（[st classify](commands/classify.md)）。規則の候補を自動で出すことはしないので、ファイルを見て考える。

## TLE しないか確かめたい

最大ケースを `STRESS_BIG` で書き、`st bench` で main だけを走らせて時間と最大メモリを測る。

```cpp
STRESS_BIG(max) {
    int n = 200000;
    g.out(n);
    g.out(g.vec(n, 1, 1000000000));
}
```

```bash
st bench            # STRESS_BIG のジェネレーターを 3 ケースずつ
st bench max -n 10 --tl 2
```

TLE、RE、OLE があれば終了コード 1 になる。`--tl` の 8 割を超えたケースは黄色で出る（[st bench](commands/bench.md)）。STRESS_BIG は `st` では `-g max` のように名前を書いたときだけ回す。`-n` も `-t` も書かなければ、`--big-iters`（既定 20）回で止まる。

## 最悪ケースの入力を作りたい

一様ランダムでは最悪ケースになりにくいので、形を選べる関数を使う。

| 欲しいもの | 書き方 |
| --- | --- |
| 全部同じ値、ソート済み、2〜3 種類の値だけ | `g.seq(n, lo, hi, {.shape = SeqShape::same})` など（[seq の形](gen/array.md#seq-の形)） |
| 深い木、パス、スター | `g.tree(n, {.shape = TreeShape::path})` など（[木](gen/tree.md#木)） |
| 直径の長いグラフ、次数の偏ったグラフ | `g.graph(n, m, {.shape = GraphShape::path})`、`GraphShape::hub`（[グラフ](gen/graph.md#グラフ)） |
| 深い括弧列 | `g.brackets(n, {.shape = BracketShape::deep})`（[括弧列](gen/brackets.md)） |
| 約数がいちばん多い数 | `g.highly_composite(hi).back()`（[素数と高度合成数](gen/number.md#素数と高度合成数)） |
| 大きな素数 | `g.prime(lo, hi)` |

こうした関数で作る入力を STRESS_BIG に書き、`st bench` で測る。

## 入力ファイルだけ欲しい

```bash
st make             # STRESS_BIG のもの（無ければ全部）を 5 個ずつ cases/ に書く
st make random -n 20 --cap 5 -o small/
```

main や愚直解はビルドしない（[st make](commands/make.md)）。

## 答えが複数ある問題を試したい

checker.cpp を書いて `-c` を付ける。最適値を checker の中で求めるのが重ければ、`--ref` で愚直解の出力を checker に渡せる。

```bash
st init -c     # checker.cpp の雛形も置く
st -c
st -c --ref
```

書き方は [checker.cpp](checker.md)、動く例は [examples/checker/](../examples/checker/) にある。

## 実数の誤差を許して比べたい

答えが一意なら checker はいらない。

```bash
st --cmp float:1e-6    # 絶対誤差か相対誤差が 1e-6 以下なら同じとみなす
```

詳しくは[比較方法](verdict.md#比較方法)。入力に小数を出すときは `g.decimal(lo, hi, d)` を使う（[実数と確率](gen/basics.md#実数と確率)）。

## インタラクティブ問題を試したい

interactor.cpp を書いて `-i` を付ける。隠している答えを質問に応じて後から決める適応的な interactor も、`stress/adaptive.hpp` で書ける。

```bash
st init -i
st -i
```

書き方は[インタラクティブ問題](interactive.md)、動く例は [examples/adaptive/](../examples/adaptive/) にある。

## RE の原因（範囲外アクセスなど）を見つけたい

```bash
st --san
```

AddressSanitizer、UBSan、`_GLIBCXX_DEBUG` を付けてビルドする。配列や `vector` の範囲外アクセスは RE になり、stderr にどこで起きたかが出る（[ビルド](build.md)）。遅くなるので、TL も `--tl 10` のように延ばすといい。

UBSan が見つける符号付き整数のオーバーフローなどは、stderr に出るだけでプログラムは止まらないので、それだけでは失敗にならない。これも RE にしたいときは `--cxxflags=-fno-sanitize-recover=undefined` を足す。

## 失敗した入力でデバッグしたい

失敗すると入力が in.txt にコピーされるので、そのまま手元で `./main < in.txt` を実行して追える。

| やりたいこと | コマンド |
| --- | --- |
| 同じケースをもう一度走らせる | 失敗時に出る `st repro SEED:CAP:NAME` をそのまま打つ（[st repro](commands/repro.md)） |
| 直前の失敗をもう一度見る | `st last`（[st last](commands/last.md)） |
| 直前の失敗の入力を in.txt にコピーし直す | `st last --to-in` |
| 上書きされた手書きの in.txt を戻す | `st restore`（[st restore](commands/restore.md)） |
| 保存した失敗を全部見る | `.stress/fail/` の中（[.stress/ の中身](stress-dir.md)） |

失敗はまず小さい入力で探し、大きい cap で見つかったときも小さい cap で探し直してから表示する（[縮小](seed.md#縮小)）。

## 手で書いた入力で試したい

```bash
st try                # in.txt で main と愚直解を走らせて判定する
st try cases/*.txt    # 複数のファイル
st try <(printf '3\n1 2 3\n')
```

gen.cpp が無くても動き、guchoku.cpp が無ければ main だけ走らせる（[st try](commands/try.md)）。

## コーナーケースも混ぜたい

`STRESS_GEN` は 1 つの gen.cpp にいくつでも書け、`st` は順番に混ぜて回す。失敗したときはどのジェネレーターかも出る。

```cpp
STRESS_GEN(random) { ... }
STRESS_GEN(all_same) {
    int n = g.size(1, 8);
    g.out(n);
    g.out(g.seq(n, 1, 10, {.shape = SeqShape::same}));
}
```

`g.i(lo, hi)` は 1/8 の確率で端の値（`lo`、`lo + 1`、`hi - 1`、`hi`）を返すので、境界の値はふつうに出る（[整数の乱数](gen/basics.md#整数の乱数)）。`seq`、`tree`、`graph`、`str` などは `.shape` を書かなければ形を毎回混ぜる。

## テストが偏っていないか確かめたい

`st run` は終わったときに、愚直解の答えの先頭トークンの分布と、タグの件数を出す。1000 ケース通ったが全部 `No` だった、という偏りに気づける（[答えとタグの分布](commands/run.md#答えとタグの分布)）。

ジェネレーターの中で分岐したときは `g.tag("heavy")` のように目印を付けておくと、分布にも失敗の表示にも出る（[タグ](gen/output.md#タグ)）。

## 入力の読み違いに気づきたい

main や愚直解が入力を最後まで読まずに終わると、警告が出る。複数テストケースの入力を 1 ケースのつもりで読んでいる、といった取り違えに気づける。判定は変わらない（[入力の読み残し](leftover.md)）。

## もっと速く、もっと長く回したい

```bash
st -j 4        # 4 本並列に回す
st -t 300      # 5 分回す
st -n 100000   # 10 万回回す
```

速くなる本数はマシンによって違う。何本か試して、一番速かった本数を環境変数 `STRESS_JOBS` に入れておく（[-j の本数の選び方](parallel.md#-j-の本数の選び方)）。

## 同じケースの列をもう一度回したい

`st` の最後に出る `base_seed=...` を `--seed` に渡すと、同じケースの列になる（gen.cpp とジェネレーターの数が同じなら）。`-g` で使うジェネレーターを絞れる（[seed と cap](seed.md)）。

```bash
st --seed 42 -g random
```

## 「u < v」や 0 始まりの制約に合わせたい

| 制約 | 書き方 |
| --- | --- |
| 各辺が `u < v` | `g.tree(n, {.ordered = true})`、`g.graph(n, m, {.ordered = true})`、`g.dag(n, m, {.increasing = true})` |
| 根が頂点 1 | `g.tree(n, {.rooted = true})`、`g.parents(n)`（P_i < i） |
| 頂点番号が 0 始まり | ジェネレーターの先頭で `g.one_indexed = false;`（[頂点番号](gen/basics.md#頂点番号)） |
| 二部グラフで右側が N+1 から | `g.bipartite(n1, n2, m, {.label = BipartiteLabel::offset})` |

## 前の答えで復号するクエリを作りたい

「クエリは前のクエリの答え last を使って l = l' xor last のように復号する」形式の問題は、gen.cpp の中で愚直に答えを計算しながら、暗号化したクエリを出せばいい。ドライバの設定は普通の問題と同じで、main も愚直解も暗号化された入力を読む。

```cpp
// 区間和。l = l' xor last, r = r' xor last（last は前の答え、最初は 0）
STRESS_GEN(online) {
    int n = g.size(1, 8), q = g.size(1, 8);
    auto a = g.vec(n, 1, 10);
    g.out(n, q);
    g.out(a);
    long long last = 0;
    for (int k = 0; k < q; ++k) {
        long long l = g.i(1, n), r = g.i(1, n);
        if (l > r) std::swap(l, r);
        g.out(l ^ last, r ^ last);                          // 暗号化して出す
        last = 0;                                           // 愚直に答えを求める
        for (long long i = l; i <= r; ++i) last += a[i - 1];
    }
}
```

- gen の中の答えが正しくないと、正しい解でも復号した値が範囲外になる。gen の答えの計算は愚直解と同じくらい単純に書く。
- main が途中で答えを間違えると、そこから先は main の復号がずれる。出力は食い違うので、失敗としてちゃんと見つかる。最初に食い違った行がバグのあるクエリになる。
- 答えを mod で取る、答えが無いときは -1 を使う、など last の決め方は問題に合わせて書く。
