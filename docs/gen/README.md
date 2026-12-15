# gen.cpp

`stress/gen.hpp` を include してジェネレーターを書く。中身は `stress/gen/` 以下の `core.hpp`（乱数）、`array.hpp`、`interval.hpp`（区間）、`point.hpp`（点群）、`graph.hpp`（木とグラフ）、`string.hpp`（文字列と括弧列）、`big.hpp`（巨大整数）、`number.hpp`（素数と高度合成数）、`output.hpp` に分かれているが、gen.cpp からは `stress/gen.hpp` だけ include すればいい。

```cpp
#include "stress/gen.hpp"

STRESS_GEN(random) {
    int n = g.size(1, 8);          // サイズは g.size（ドライバの cap で切られる）
    g.out(n);
    g.out(g.vec(n, 1, 10));        // g.i(lo, hi) は閉区間、1/8 で端の値が出る
}

STRESS_GEN(all_same) {             // コーナーケース用のジェネレーターを名前付きで足せる
    int n = g.size(1, 8);
    g.out(n);
    g.out(g.vec(n, Range{5, 5}));
}

STRESS_BIG(max) {                  // 最大ケース。st では -g で選んだときだけ使う。主に st bench / st make 用
    g.out(200000);
    g.out(g.vec(200000, 1, 1000000000));
}
```

`st` は STRESS_GEN を順番に混ぜて回し、失敗したらどのジェネレーターかも出す。STRESS_BIG は `-g` で名前を書いたときだけ回す（[st run](../commands/run.md)）。ジェネレーターが 1 つでいいなら、`void gen(Gen& g) { ... }` と書いてもいい（名前は `gen` になる）。

重み `.w` は `Range{lo, hi}` か、値を返すラムダ。頂点番号は既定で 1 始まり（メンバ変数 `g.one_indexed = false;` で 0 始まり。[頂点番号](basics.md#頂点番号)を参照）。

## 目次

| ページ | 主な関数・内容 |
| --- | --- |
| [乱数と値の指定](basics.md) | `i(lo, hi)` `uniform(lo, hi)` `size(lo, hi)` `real(lo, hi)` `decimal(lo, hi, d, {...})` `coin(p)` `choice(v)` `shuffle(v)`、`Range{lo, hi}` とラムダ、cap の増え方、`g.one_indexed`、`./gen` の実行のしかた |
| [配列](array.md) | `vec(n, lo, hi)` `seq(n, lo, hi, {...})` `sorted(n, lo, hi, {...})` `distinct(n, lo, hi)` `perm(n)` `partition(sum, k, min_value = 0)` |
| [区間](interval.md) | `interval(lo, hi, {...})` `intervals(k, lo, hi, {...})` |
| [点群](point.md) | `points(n, lo, hi, {...})` `points(n, Range{xlo, xhi}, Range{ylo, yhi}, {...})` |
| [木と根付き木](tree.md) | `tree(n, {...})` `parents(n, {...})` |
| [グラフ（無向・有向・DAG・二部）](graph.md) | `graph(n, m, {...})` `digraph(n, m, {...})` `dag(n, m, {...})` `bipartite(n1, n2, m, {...})` `bipartite(n, m, {...})`、辺に文字を付ける方法 |
| [文字列](string.md) | `str(n, "ab", {...})` `mutate(s, k, alphabet)` `strs(k, total, "ab", {...})` `grid(h, w, ".#")` |
| [括弧列](brackets.md) | `brackets(n, {...})` |
| [巨大整数と素数](number.md) | `big(len, {...})` `big_range("1", "1e100", {...})`（文字列で返す）、`prime(lo, hi)` `highly_composite(hi)` `highly_composite(lo, hi)` |
| [出力とタグ](output.md) | `out(...)` `out(edges)` `out(intervals)` `out(points)` `out_lines(v)` `raw(s)`、`tag("name")`（失敗時に表示される） |

前のクエリの答えで復号する問題（オンラインクエリ）の書き方は[目的から探す](../recipes.md#前の答えで復号するクエリを作りたい)にある。
