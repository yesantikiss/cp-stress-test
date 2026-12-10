# 区間

```cpp
auto [l, r] = g.interval(1, n);                                      // 区間 1 個、形は混ぜる
g.out(g.interval(1, n, {.strict = true}));                           // "l r"（l < r）
auto iv = g.intervals(k, 1, n);                                      // k 個、形は混ぜる
auto iv = g.intervals(k, 1, n, {.shape = IntervalShape::nested});
g.out(iv);                                                           // 1 個 1 行
```

| 関数 | 返すもの |
| --- | --- |
| `g.interval(lo, hi, {...})` | `[lo, hi]` に含まれる閉区間 `Interval{l, r}` を 1 個 |
| `g.intervals(k, lo, hi, {...})` | `[lo, hi]` に含まれる閉区間を k 個（`Intervals`、`vector<Interval>` と同じように使える）。順番はランダム |

| オプション | 既定 | 意味 |
| --- | --- | --- |
| `.shape` | `IntervalShape::mixed` | 区間の形（下の表） |
| `.strict` | `false` | `true` なら `l < r`、`false` なら `l <= r` |

| `.shape` | 形 |
| --- | --- |
| `IntervalShape::random` | `l` と `r` を `i(lo, hi)` で独立に引いて並べたもの（`strict` なら同じ値を引き直す）。区間どうしの関係は決めない |
| `IntervalShape::nested` | 入れ子（laminar）。どの 2 つも、共通の点を持たないか一方が他方を含む。深い入れ子も平らなものも出る。範囲が狭いと同じ区間が重なる |
| `IntervalShape::disjoint` | どの 2 つも共通の点を持たない（`[1, 3]` と `[3, 5]` は 3 を共有するので不可、`[1, 3]` と `[4, 5]` は可） |
| `IntervalShape::unit` | 長さが最小。`strict` でなければ `l = r`、`strict` なら `r = l + 1` |
| `IntervalShape::wide` | 全体に近い長い区間。`l - lo` と `hi - r` がどちらも `(hi - lo) / 8` 以下 |
| `IntervalShape::mixed`（省略時） | 上のどれかを選ぶ（random が 2 倍の重み）。選んだ形は `interval=形` / `intervals=形` のタグにする |

- `interval`: 形は random / unit / wide だけ。nested と disjoint を指定するとエラー（区間 1 個では意味がないので）。クエリを 1 本ずつ作るときは、`interval` を毎回呼ぶとクエリごとに形が混ざる。
- `intervals`: 形は k 個すべてに共通。k 個の関係（入れ子・交わらない）を決めたいときに使う。
- `intervals` の disjoint: k 個が入りきらない（`k > hi - lo + 1`、`strict` なら `k > (hi - lo + 1) / 2`）と、指定したときはエラー、mixed では disjoint を選ばない。
- nested と disjoint は、`[lo, hi]` を区間の数だけの区切りに分けて、それぞれの中から区間を 1 個取る。nested はさらに取った区間の内側で同じことをくり返す。
- `lo > hi`、`strict` で `lo = hi`、`hi - lo` が `2^63 - 1` 以上のときはエラー。
- 並べたいときは `std::sort(iv.begin(), iv.end())`（`l`、`r` の順に比べる）。半開区間 `[l, r)` が欲しいときは `.strict = true` で `hi` を 1 大きくする。
