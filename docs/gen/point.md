# 点群

```cpp
auto ps = g.points(n, 0, 100);                                   // x, y とも [0, 100]。形は混ぜる
auto ps = g.points(n, Range{0, 10}, Range{-5, 5});               // x と y で範囲を分ける
auto ps = g.points(n, -1000000000, 1000000000, {.distinct = true});
auto ps = g.points(n, 0, 100, {.shape = PointShape::convex, .order = PointOrder::ccw});  // 凸多角形を反時計回りに
g.out(ps);                                                       // 1 点 1 行で "x y"
```

| 関数 | 返すもの |
| --- | --- |
| `g.points(n, lo, hi, {...})` | x, y とも `[lo, hi]` の整数座標の点を n 個（`Points`、`vector<Point>` と同じように使える。`Point` は `{x, y}`） |
| `g.points(n, Range{xlo, xhi}, Range{ylo, yhi}, {...})` | x は `[xlo, xhi]`、y は `[ylo, yhi]` の点を n 個 |

| オプション | 既定 | 意味 |
| --- | --- | --- |
| `.shape` | `PointShape::mixed` | 点の置き方（下の表） |
| `.distinct` | `false` | 同じ点を出さない。general と convex は指定しなくても常に相異なる |
| `.order` | `PointOrder::shuffle` | 並び順（下の表） |
| `.on_edge` | `false` | convex で、凸包の辺の上の点（頂点でない点）も混ぜる。n >= 4 なら 1 個以上入る |

| `.shape` | 形 |
| --- | --- |
| `PointShape::random` | 範囲内で一様（座標は `i(lo, hi)` なので端も出やすい）。範囲が狭ければ重複や 3 点共線が自然に出る |
| `PointShape::general` | 相異なり、どの 3 点も一直線上にない |
| `PointShape::convex` | 凸位置。どの点も凸包の頂点になる（`.on_edge` なら辺の上の点も混ぜる） |
| `PointShape::line` | 全点が 1 直線上。向きは x 軸に平行、y 軸に平行、斜め 45 度、それ以外の傾きのどれか |
| `PointShape::cluster` | 2 から 4 か所に固まる（固まりの大きさは範囲の 1/16 くらいまで）。近い点や同じ点が出やすい |
| `PointShape::grid` | 小さい格子の上に乗る（間隔は x と y で別）。一直線に並ぶ 3 点がたくさん出る |
| `PointShape::same` | 全点が同じ |
| `PointShape::mixed`（省略時） | 上のどれかを選ぶ（random が 2 倍の重み）。選んだ形は `points=形` のタグにする |

| `.order` | 並び順 |
| --- | --- |
| `PointOrder::shuffle`（省略時） | ランダム |
| `PointOrder::ccw` | 凸包を反時計回りに一周する順。始点はランダム。convex のときだけ使える |
| `PointOrder::cw` | 凸包を時計回りに一周する順。始点はランダム。convex のときだけ使える |
| `PointOrder::sorted` | x の小さい順、x が同じなら y の小さい順 |

- 凸多角形を頂点の順に入力する問題は `{.shape = PointShape::convex, .order = PointOrder::ccw}`。`.on_edge = true` を足すと、辺の上に頂点が乗った（180 度の角がある）多角形になる。
- mixed は、作れない形（範囲が狭くて点が入らないなど）を候補から外して選び直す。`.distinct` なら same は選ばない（n <= 1 を除く）。`.order` が `ccw` / `cw` のときと `.on_edge` のときは convex だけを選ぶ。
- 形を指定したときに作れなければエラーになる（相異なる点が範囲に足りない、`same` と `.distinct` を一緒に指定した、convex 以外で `ccw` / `cw` / `.on_edge` を指定した、など）。mixed でもどの形も作れなければエラー。
- 範囲の幅（`hi - lo`）は 4e18 まで。`-2e18` から `2e18` までは使える。

## 点の数の目安

convex と general は、範囲が狭いと入る点の数に限りがある。どちらも範囲 `[0, C]`（x, y 共通）で、確実に作れる点の数はおよそ次のとおり。超えるとエラーになる（作れることもあるが、seed によっては失敗する）。

| C | convex | convex（`.on_edge`） | general |
| --- | --- | --- | --- |
| 1 | 4 | 3 | 4 |
| 3 | 8 | 9 | 5 |
| 10 | 16 | 30 | 15 |
| 100 | 76 | 300 | 101 |
| 1000 | 350 | 3000 | 997 |

- `convex`: 凸位置に置ける格子点の数は、範囲の幅の 2/3 乗くらいにしか増えない（`[0, 1000]` でも数百個）。広い範囲（`[0, 1e9]` など）なら 10 万点でも作れる。
- `general`: 2000 点までは 1 点ずつ置いて共線になる点を引き直す。それより多いときと、引き直しで置けなかったときは、素数 p（n 以上で一番小さいもの）について放物線 `y = a x^2 + b x + c (mod p)` 上の点を使う（直線と交わるのは 2 点までなので共線にならない）。これは `p - 1` が幅と高さの両方に収まるときだけ使える。点が多いと引き直しは O(n^2 log n) かかり、2000 点で 0.3 秒くらい。
- `line` の `.distinct`: 一番長い直線（軸に平行なもの）に入る点の数（`max(幅, 高さ) + 1`）まで。
- `random` / `cluster` / `grid` の `.distinct`: 範囲の格子点の数まで（範囲いっぱいまで使える）。
