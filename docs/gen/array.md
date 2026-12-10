# 配列

| 関数 | 返すもの |
| --- | --- |
| `g.vec(n, lo, hi)` `g.vec(n, Range{lo, hi})` | 長さ n、各要素を `g.i(lo, hi)` で独立に引く |
| `g.vec(n, f)` | 長さ n、各要素を `f()` で引く |
| `g.seq(n, lo, hi, {...})` | 長さ n、形を選んで作る配列（[seq の形](#seq-の形)） |
| `g.sorted(n, lo, hi, {...})` | 単調な列。既定は広義増加（`vec` をソートしたもの） |
| `g.distinct(n, lo, hi)` | `[lo, hi]` から相異なる n 個、順番はランダム |
| `g.perm(n)` | 順列。1 始まりなら 1..n、`one_indexed = false` なら 0..n-1 |
| `g.partition(sum, k, min_value = 0)` | 和が `sum` になる k 個の整数（各要素は `min_value` 以上） |

| `sorted` のオプション | 既定 | 意味 |
| --- | --- | --- |
| `.strict` | `false` | `true` なら狭義（`distinct` をソートしたもの） |
| `.desc` | `false` | `true` なら減少。`.strict` と組み合わせられる |

- `vec` `sorted`: `i` を使うので、`lo` や `hi` が重複して出やすい。
- `sorted`: `.strict` のときは `distinct` を使うので端の偏りはなく、範囲の中の値が n 個より少ないとエラー。
- `distinct`: `uniform` を使うので端の偏りはない。範囲の中の値が n 個より少ないとエラー。
- `partition`: `sum - min_value * k` を k 個に分ける区切り位置を一様に引いて作る。0 を含みたくないときは `min_value = 1`。`sum < min_value * k` だとエラー。

## seq の形

`vec` は各要素を独立に引くだけなので、全部同じ値やソート済みのような形はほぼ出ない。`seq` は形を選んでから作る。`.shape` を省略すると毎回混ぜ、選んだ形を `seq=形` のタグにする。

```cpp
auto a = g.seq(n, 1, 1000000000);                          // 形は混ぜる
auto a = g.seq(n, 1, 100, {.shape = SeqShape::few});
auto a = g.seq(n, Range{-5, 5}, {.shape = SeqShape::edge});
```

| 形 | 中身 |
| --- | --- |
| `random` | `vec(n, lo, hi)` と同じ（mixed では 2 倍の重み） |
| `same` | 全部同じ値 |
| `few` | `i(lo, hi)` で引いた 2〜3 種類の値だけ |
| `asc` | 広義増加（`sorted(n, lo, hi)`） |
| `desc` | 広義減少（`sorted(n, lo, hi, {.desc = true})`） |
| `edge` | `lo` と `hi` だけ |

`vec` の動きは変わらない。座標や重みのように一様でいい部品は `vec`、配列そのものが入力の主役なら `seq` を使うといい。狭義の単調列は `seq` には無いので `sorted` の `.strict` を使う。
