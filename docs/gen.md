# gen.cpp

`stress/gen.hpp` を include してジェネレーターを書く。中身は `stress/gen/` 以下の `core.hpp`（乱数）、`array.hpp`、`interval.hpp`（区間）、`graph.hpp`（木とグラフ）、`string.hpp`（文字列と括弧列）、`big.hpp`（巨大整数）、`number.hpp`（素数と高度合成数）、`output.hpp` に分かれているが、gen.cpp からは `stress/gen.hpp` だけ include すればいい。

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

STRESS_BIG(max) {                  // 最大ケース。st では使わず、st bench / st make 用
    g.out(200000);
    g.out(g.vec(200000, 1, 1000000000));
}
```

`st` は STRESS_GEN を順番に混ぜて回し、失敗したらどのジェネレーターかも出す。ジェネレーターが 1 つでいいなら、`void gen(Gen& g) { ... }` と書いてもいい（名前は `gen` になる）。

| 項目 | 主な関数・内容 |
| --- | --- |
| [乱数の仕組み](#乱数の仕組み) | xoshiro256\*\*、`./gen` での実行、引数エラー時の終了コード |
| [整数の乱数](#整数の乱数) | `i(lo, hi)` `uniform(lo, hi)` `size(lo, hi)` |
| [サイズと cap](#サイズと-cap) | `size` が `cap` で切り詰められる仕組みと `cap` の増え方 |
| [実数と確率](#実数と確率) | `real(lo, hi)` `decimal(lo, hi, d, {...})` `coin(p)` |
| [選択と並べ替え](#選択と並べ替え) | `choice(v)` `shuffle(v)` |
| [値の指定（Range とラムダ）](#値の指定range-とラムダ) | `Range{lo, hi}` やラムダ、関数オブジェクトでの指定 |
| [配列](#配列) | `vec(n, lo, hi)` `seq(n, lo, hi, {...})` `sorted(n, lo, hi, {...})` `distinct(n, lo, hi)` `perm(n)` `partition(sum, k, min_value = 0)` |
| [区間](#区間) | `interval(lo, hi, {...})` `intervals(k, lo, hi, {...})` |
| [木](#木) | `tree(n, {...})` |
| [根付き木（親の列）](#根付き木親の列) | `parents(n, {...})` |
| [グラフ](#グラフ) | `graph(n, m, {...})` |
| [有向グラフ](#有向グラフ) | `digraph(n, m, {...})` |
| [DAG](#dag) | `dag(n, m, {...})` |
| [二部グラフ](#二部グラフ) | `bipartite(n1, n2, m, {...})` `bipartite(n, m, {...})` |
| [辺に文字を付ける](#辺に文字を付ける) | 重みの代わりに文字を出力する方法 |
| [頂点番号](#頂点番号) | `g.one_indexed = false` による 0 始まりへの切り替え |
| [文字列](#文字列) | `str(n, "ab", {...})` `mutate(s, k, alphabet)` `strs(k, total, "ab", {...})` `grid(h, w, ".#")` |
| [括弧列](#括弧列) | `brackets(n, {...})` |
| [巨大整数](#巨大整数) | `big(len, {...})` `big_range("1", "1e100", {...})`（文字列で返す） |
| [素数と高度合成数](#素数と高度合成数) | `prime(lo, hi)` `highly_composite(hi)` `highly_composite(lo, hi)` |
| [出力](#出力) | `out(...)` `out(edges)` `out(intervals)` `out_lines(v)` `raw(s)` |
| [タグ](#タグ) | `tag("name")`（失敗時に表示される） |
| [前の答えで復号するクエリ](#前の答えで復号するクエリ) | gen.cpp 内で答えを計算しながら暗号化して出す例 |

重み `.w` は `Range{lo, hi}` か、値を返すラムダ。頂点番号は既定で 1 始まり（メンバ変数 `g.one_indexed = false;` で 0 始まり。[頂点番号](#頂点番号)を参照）。

## 乱数の仕組み

- 乱数は xoshiro256\*\*。seed を splitmix64 で 4 回まわして内部状態を作る。
- `std::uniform_int_distribution` などの std の分布は使っていないので、seed が同じならコンパイラや環境が違っても同じ入力が出る。
- gen は `./gen <seed> [cap] [name]` で 1 ケース出す。`cap` に `-` を渡すと上限なし。`name` を省略すると先頭のジェネレーターを使う。`./gen --list` でジェネレーターの名前が出る（STRESS_BIG は名前の後に ` big`）。
- 引数がおかしいとき（`lo > hi` や負のサイズ・辺数など）は `[gen error] ...` を stderr に出して終了コード 3 で終わる。

## 整数の乱数

| 関数 | 範囲 | 分布 |
| --- | --- | --- |
| `g.uniform(lo, hi)` | 閉区間 `[lo, hi]` | 一様（偏りなし） |
| `g.i(lo, hi)` `g.i(Range{lo, hi})` | 閉区間 `[lo, hi]` | 1/8 の確率で端の値、残りは一様 |
| `g.size(lo, hi)` | `[lo, max(lo, min(hi, cap))]` | `i` と同じ（[サイズと cap](#サイズと-cap)） |

`i` は端の値を出やすくしてある。1/8 の確率で `lo`、`lo + 1`、`hi - 1`、`hi` のどれかを等確率で返し、残りの 7/8 で `uniform(lo, hi)` を返す。たとえば `i(1, 1000000000)` では `1` や `1000000000` がだいたい 1/32 の確率で出る。境界のバグを見つけたいときは `i`、値の分布を本当に一様にしたいときは `uniform` を使う。

`lo == hi` ならその値を返す。`lo > hi` はエラー。

## サイズと cap

`g.size(lo, hi)` は N や M のような「入力の大きさ」を決めるための関数。上限を `min(hi, cap)` に切り詰めてから `i` で引く。ただし `lo` より小さくはしないので、実際の範囲は `[lo, max(lo, min(hi, cap))]` になる。

`cap` はドライバが渡す値で、`st` では小さい入力から試すために次のように増える。

- ジェネレーターごとに、そのジェネレーターの何ケース目か（k = 0, 1, 2, ...）で `cap = 1 + k / 10`。最初の 10 ケースは cap 1、次の 10 ケースは cap 2、...
- `--max-cap X` を付けると cap は X で止まる。
- `st make` / `st bench` / `./gen` を直接実行したときは、`--cap` で指定しない限り上限なし。

なので `int n = g.size(1, 8);` と書くと、最初の 10 ケースは必ず `n = 1` になり、71 ケース目（cap 8）から 1 から 8 まで全部出るようになる。`g.size(3, 8)` なら cap が 1 や 2 でも `n = 3` になる。

cap は `size` にしか効かない。`g.i(1, 8)` で N を決めると、最初から大きい入力が出るので、失敗したときに小さいケースが見つかりにくい。サイズは `size` で決めるのがいい。

## 実数と確率

| 関数 | 返すもの |
| --- | --- |
| `g.real(lo, hi)` | 半開区間 `[lo, hi)` の一様な実数（53 bit 精度）。gen.cpp の中の計算用 |
| `g.decimal(lo, hi, d, {...})` | 閉区間 `[lo, hi]` の小数を文字列で返す。入力に小数を出すときはこちら |
| `g.coin(p)` | 確率 `p` で `true`。`p` を省略すると 0.5 |

```cpp
g.decimal(0, 100, 2);                    // 小数点以下 2 桁以下: "37" "4.5" "99.25" など
g.decimal(0, 100, 2, {.exact = true});   // ちょうど 2 桁: "37.00" "4.50" "99.25" など
g.decimal(-1.5, 1.5, 3);                 // 負の数もいい: "-0.125" "1.5" など
```

| `decimal` のオプション | 既定 | 意味 |
| --- | --- | --- |
| `.exact` | `false` | `true` なら小数点以下ちょうど d 桁 |

- `real`: `i` のような端の偏りはない。`lo > hi` や非有限値（NaN / inf）はエラー。そのまま `out` すると `0.7234912873457213` のような最短表記になる。
- `decimal`: 既定は「小数点以下 d 桁以下」で、末尾の 0 は付けない（整数なら小数点も付けない）。先に桁数を 0〜d から一様に選んでから値を選ぶので、`37` や `4.5` のような短い形もよく出る。選んだ桁数の値が範囲に無いときは桁数を増やす。
- `decimal`: 値は `10^-d` 刻みで、`i` と同じく端が出やすい。
- `decimal`: `lo` `hi` は double の最短表記（読み戻すと同じ double になる最短の 10 進表記）で読む。gen.cpp に書いた `0.1` は `d` が 18 でも `0.1` として扱い、`0.1000000000000000055…` としては扱わない。最短表記の小数点以下が `d` 桁に収まらないときは内側に丸める（`lo` は切り上げ、`hi` は切り捨て）。
- `decimal`: `lo` `hi` に計算結果を渡すと、誤差のぶん内側に丸められることがある。たとえば `0.1 + 0.2` は `0.30000000000000004` なので、`g.decimal(0.1 + 0.2, 1, 2)` は `0.31` からになる。
- `decimal`: `d` は 0〜18。`|lo|` と `|hi|` に `10^d` を掛けたものは 9e18 未満。`lo > hi`、非有限値、範囲に `10^-d` 刻みの値が無いとエラー。

## 選択と並べ替え

| 関数 | 動き |
| --- | --- |
| `g.choice(v)` | `vector` から一様に 1 個選んで返す。文字列を渡すと 1 文字返す。空だとエラー |
| `g.shuffle(v)` | `vector` か `string` をその場でシャッフルする（Fisher–Yates、全順列が等確率） |

## 値の指定（Range とラムダ）

重み `.w` や `vec` の値には範囲かラムダを渡せる。

```cpp
g.vec(n, Range{1, 10});                       // 各要素を g.i(1, 10) で引く
g.vec(n, [&] { return g.coin(0.9) ? 0 : g.i(1, 100); });  // 9 割が 0
g.tree(n, {.w = Range{1, 100}});
g.tree(n, {.w = [&] { return g.i(1, 5) * 2; }});          // 偶数の重み
```

`Range{lo, hi}` は「`g.i(lo, hi)` を返すラムダ」の省略形で、端の値が出やすいのも同じ。

### ラムダの例

```cpp
// 小さい値と大きい値を半々
g.vec(n, [&] { return g.coin() ? g.i(1, 10) : g.i(999999990, 1000000000); });

// 桁数をばらけさせる（1 桁から 18 桁がだいたい同じ割合で出る）
g.vec(n, [&] {
    long long p = 1;
    for (int k = g.i(0, 17); k--;) p *= 10;
    return g.i(p, p * 10 - 1);
});

// 状態を持つラムダ。隣との差が -1, 0, 1 のどれかになる列（[1, 100] に収める）
long long cur = g.i(1, 100);
g.vec(n, [&] { return cur = std::clamp(cur + g.i(-1, 1), 1LL, 100LL); });

// 同じラムダを配列と重みで使い回す
auto val = [&] { return g.coin(0.2) ? 0 : g.i(1, 100); };
auto a = g.vec(n, val);
auto es = g.tree(n, {.w = val});

// グリッド。2 割が壁
auto grid = g.grid(h, w, [&] { return g.coin(0.2) ? '#' : '.'; });

// 関数オブジェクトも渡せる
struct Pow2 {
    Gen& g;
    long long operator()() const { return 1LL << g.i(0, 60); }
};
g.vec(n, Pow2{g});
g.graph(n, m, {.w = Pow2{g}});
```

## 配列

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

### seq の形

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

## 区間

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

## 木

```cpp
auto es = g.tree(n);                                        // 形は混ぜる
auto es = g.tree(n, {.shape = TreeShape::path});
auto es = g.tree(n, {.shape = TreeShape::star, .w = Range{1, 100}});
auto es = g.tree(n, {.rooted = true});                      // 根を頂点 1 に固定する
auto es = g.tree(n, {.ordered = true});                     // 各辺 u v を常に u < v で出す
g.out(es);                                                  // 1 本 1 行で n-1 行
```

| 関数 | 返すもの |
| --- | --- |
| `g.tree(n, {...})` | n 頂点の木の辺のリスト（n-1 本） |

| オプション | 既定 | 意味 |
| --- | --- | --- |
| `.shape` | `TreeShape::mixed` | 木の形（下の表） |
| `.rooted` | `false` | 根を頂点 1（`g.one_indexed = false` なら 0）に固定する。根以外の頂点番号はシャッフルする |
| `.ordered` | `false` | 各辺 `u v` を常に `u < v` で出す。「u_i < v_i」の制約がある問題向け |
| `.w` | なし | 重み（Range かラムダ） |

| `.shape` | 形 | `.rooted = true` のときの根 |
| --- | --- | --- |
| `TreeShape::random` | Prüfer 列から作る一様ランダムな木 | ランダムな 1 頂点 |
| `TreeShape::path` | パス（直線） | 端の 1 頂点（n >= 2 で次数 1） |
| `TreeShape::star` | スター（1 頂点に全部つながる） | 中心（次数 n-1） |
| `TreeShape::caterpillar` | 長さ 1 から n/2 の背骨のパスに、残りの頂点を葉としてつける | 背骨の端の 1 頂点（背骨が 1 頂点なら中心） |
| `TreeShape::binary` | 完全二分木 | 二分木の根（次数 2 以下、深さ floor(log2 n)） |
| `TreeShape::deep` | 各頂点の親を直前の 1 から 3 頂点から選ぶ、深い木 | 先頭の頂点（次数 3 以下、最大の深さ ceil((n-1)/3) 以上） |
| `TreeShape::mixed`（省略時） | 上のどれかを選ぶ（random が 2/7、他は 1/7 ずつ） | 選ばれた形の根 |

どの形でも、頂点番号はランダムに振り直し、辺の順番と各辺の `u v` の向きもシャッフルする（`.ordered` なら向きは `u < v` にそろえる）。なので path でも `1-2-3-...` の順には出ない。根を頂点 1 に固定したい問題では `.rooted = true` を付ける（根以外の番号と辺の順番は変わらずシャッフルする）。

## 根付き木（親の列）

```cpp
auto p = g.parents(n);                                      // P_2 .. P_n（n-1 個）、P_i < i
g.out(p);                                                   // "1 1 2 3 ..." の 1 行
auto p = g.parents(n, {.shape = TreeShape::path});
auto p = g.parents(n, {.ordered = false});                  // n 個、根の親は 0
```

| 関数 | 返すもの |
| --- | --- |
| `g.parents(n, {...})` | 根付き木の親の列。既定は P_2 .. P_n の n-1 個で、P_i < i |

「頂点 i の親は P_i」の形で入力される根付き木を作る。`.shape` は `tree` と同じで、その形の木を作ってから根を決める。根は半々の確率で木を作ったときの最初の頂点（path や deep なら端）、それ以外はランダムな頂点にする。

| オプション | 既定 | 意味 |
| --- | --- | --- |
| `.shape` | `TreeShape::mixed` | 木の形（[木](#木) の表と同じ） |
| `.ordered` | `true` | `true` なら根を 1 にして、親が子より先に来るように番号を振る。返すのは P_2 .. P_n の n-1 個で、常に P_i < i |

`.ordered = true` の番号は根から始めて「親に番号が付いている頂点」の中からランダムに 1 つずつ選んで振る。なので path の形で根が端なら `1 2 3 ...` になるが、一般には BFS 順でも DFS 順でもない。

`.ordered = false` なら番号をシャッフルし、根もどの番号になるか分からない。返すのは P_1 .. P_n の n 個で、根のところは `base() - 1`（1 始まりなら 0、0 始まりなら -1）。問題で根の親が -1 などと決まっているなら、その値に書き換えて出す。

重み付き（「P_i W_i」など）の専用の形はない。ループで出す。

```cpp
auto p = g.parents(n);
for (int i = 0; i < n - 1; ++i) g.out(p[i], g.i(1, 100));   // "P_i W_i" を n-1 行
```

## グラフ

```cpp
auto es = g.graph(n, m);                                    // 単純な無向グラフ。形は混ぜる
auto es = g.graph(n, m, {.connected = true, .w = Range{1, 1000000000}});
auto es = g.graph(n, m, {.simple = false});                 // 自己ループと多重辺あり
auto es = g.graph(n, m, {.shape = GraphShape::hub});        // 形を指定
auto es = g.graph(n, m, {.ordered = true});                 // 各辺 u v を常に u < v で出す
```

| 関数 | 返すもの |
| --- | --- |
| `g.graph(n, m, {...})` | n 頂点 m 辺の無向グラフの辺のリスト |

有向グラフは [有向グラフ](#有向グラフ) の `digraph` を使う。

| オプション | 既定 | 意味 |
| --- | --- | --- |
| `.shape` | `GraphShape::mixed` | 辺の張り方（下の表） |
| `.connected` | `false` | 連結にする。先に全域木を入れてから残りの辺を足す。`m >= n - 1` が必要 |
| `.simple` | `true` | 自己ループと多重辺を作らない。`false` だとどちらも出る |
| `.ordered` | `false` | 各辺 `u v` を常に `u < v`（自己ループは `u = v`）で出す。「u_i < v_i」の制約がある問題向け |
| `.w` | なし | 重み（Range かラムダ） |

| `.shape` | 形 |
| --- | --- |
| `GraphShape::random` | 一様ランダムに辺を張る。`connected` なら最初に入れる全域木は [木](#木) の mixed と同じように形を混ぜる（path や deep なら直径の長いグラフになる） |
| `GraphShape::bipartite` | `bipartite(n, m, ...)` と同じ（左右の大きさはランダム） |
| `GraphShape::pieces` | 頂点を 2 つ以上の組に分け、組の中だけに辺を張る。連結成分が必ず 2 つ以上になり、m が小さければ森になる。`connected` とは一緒に使えず、n >= 2 が必要 |
| `GraphShape::hub` | 1 から 3 個の頂点を中心に選び、辺の 8 割は中心から張る（次数が偏る）。`connected` なら最初に入れる全域木はスター |
| `GraphShape::path` | 頂点を一列に並べ、番号の差が w 以下の頂点どうしだけに辺を張る（直径が長い）。w は 1 から 3 で、m 本入らないときだけ広げる。`connected` なら最初に入れる全域木はパス |
| `GraphShape::mixed`（省略時） | 上のどれかを選ぶ（下の説明） |

mixed は random を 2 つ、hub と path を 1 つずつ入れた候補に、条件に合えば次を足して、その中から 1 つ選ぶ。

- bipartite（単純グラフで m 本入らないときは足さない）
- `connected` でなく n >= 2 なら pieces（m 本入らないときは足さない）

なので連結でなければ random が 2/6、他が 1/6 ずつになる。木は混ぜない。木も試したいときは、`m = n - 1` で `g.tree(n)` を出すジェネレーターを STRESS_GEN で別に作る。そうすれば失敗したときに、どのジェネレーターだったかで木かどうかも分かる。

形を指定したときに条件に合わなければエラーになる（`connected` で pieces、m が多すぎるなど）。単純グラフで `m` が n(n-1)/2 を超えるとエラー。辺の順番と頂点番号は木と同じくシャッフルされ、各辺の `u v` の向きもランダム（`.ordered` なら `u < v`）。

## 有向グラフ

```cpp
auto es = g.digraph(n, m);                                  // 単純な有向グラフ。形は混ぜる
auto es = g.digraph(n, m, {.reach = Reach::root});          // 頂点 1 から全頂点に到達できる
auto es = g.digraph(n, m, {.reach = Reach::strong});        // 強連結
auto es = g.digraph(n, m, {.shape = DigraphShape::dag, .reach = Reach::root});
```

| 関数 | 返すもの |
| --- | --- |
| `g.digraph(n, m, {...})` | n 頂点 m 辺の有向グラフの辺のリスト。各辺 `u v` は u から v への辺 |

| オプション | 既定 | 意味 |
| --- | --- | --- |
| `.shape` | `DigraphShape::mixed` | 辺の張り方（下の表） |
| `.reach` | `Reach::none` | 到達性（下の表） |
| `.simple` | `true` | 自己ループと多重辺を作らない（u→v と v→u は別の辺なので両方出ることがある） |
| `.w` | なし | 重み（Range かラムダ） |

| `.reach` | 保証すること | 作り方 | 必要な m |
| --- | --- | --- | --- |
| `Reach::none` | なし | | |
| `Reach::weak` | 弱連結（向きを無視すれば連結） | 全域木を入れ、各辺の向きをランダムにする | `m >= n - 1` |
| `Reach::root` | 頂点 1 から全頂点に到達できる | 全域木を入れ、根を頂点 1 にして辺を全部根から外向きにする | `m >= n - 1` |
| `Reach::strong` | 強連結（どの頂点からどの頂点へも到達できる） | 形ごとに閉路を組み合わせて作る（下の説明） | n >= 2 なら `m >= n` |

どれも、最初に入れる辺を張ったあとの残りの辺は形に従って足す。`Reach::root` の根は `g.one_indexed = false` なら頂点 0 になる。根以外の番号はシャッフルされる。

`Reach::strong` で最初に入れる辺は形で変わる。

| 形 | `Reach::strong` で最初に入れる辺 | 最初に入れる辺の本数 |
| --- | --- | --- |
| random | 頂点 1 個から始めて「今ある頂点 → 新しい頂点の列 → 今ある頂点」の経路（耳）を何本か足す。耳の本数は 1 から min(n-1, m-(n-1)) の中からランダムに選ぶので、1 本なら大きな閉路 1 つ、多ければ小さな閉路がいくつもつながった形になる | (n-1) + 耳の本数 |
| hub | 中心の 1 つを通る閉路（中心 → 頂点の列 → 中心）を、min(n-1, m-(n-1)) 個入れる。`m >= 2(n-1)` なら中心と各頂点の往復になる | (n-1) + 閉路の個数 |
| path | 一列に並べた頂点を 1 → 3 → 5 → … → 6 → 4 → 2 → 1 と回る閉路（どの辺も番号の差が 2 以下）。w は 2 以上になる | n |

| `.shape` | 形 |
| --- | --- |
| `DigraphShape::random` | 一様ランダムに辺を張る。`weak` と `root` では最初に入れる全域木の形を [木](#木) の mixed と同じように混ぜる |
| `DigraphShape::dag` | `dag(n, m, ...)` と同じ。`Reach::strong` とは一緒に使えない |
| `DigraphShape::pieces` | 頂点を 2 つ以上の組に分け、組の中だけに辺を張る。`.reach` は `none` だけで、n >= 2 が必要 |
| `DigraphShape::hub` | 1 から 3 個の頂点を中心に選び、辺の 8 割は中心とのあいだに張る（向きはランダム）。`weak` と `root` では最初に入れる全域木がスター、`strong` では中心を通る閉路 |
| `DigraphShape::path` | 頂点を一列に並べ、番号の差が w 以下の頂点どうしだけに辺を張る（向きはランダム）。`weak` と `root` では最初に入れる全域木がパス（`root` なら根は半々で端）、`strong` では番号の差が 2 以下の閉路 |
| `DigraphShape::mixed`（省略時） | 上のどれかを選ぶ（下の説明） |

`Reach::strong` の hub は、`m` が 2(n-1) より少ないと中心を通る閉路が長くなるので、辺は中心に寄りきらない。

mixed は random を 2 つ、hub と path を 1 つずつ入れた候補に、条件に合えば次を足して、その中から 1 つ選ぶ。

- `Reach::strong` でなければ dag（単純グラフで m 本入らないときは足さない）
- `Reach::none` で n >= 2 なら pieces（m 本入らないときは足さない）

形を指定したときに条件に合わなければエラーになる。単純グラフで `m` が n(n-1) を超えるとエラー。

## DAG

```cpp
auto es = g.dag(n, m);                                      // 単純な DAG
auto es = g.dag(n, m, {.reach = Reach::weak});              // 弱連結
auto es = g.dag(n, m, {.reach = Reach::root});              // 頂点 1 から全頂点に到達できる
auto es = g.dag(n, m, {.increasing = true});                // 常に u < v
```

| 関数 | 返すもの |
| --- | --- |
| `g.dag(n, m, {...})` | n 頂点 m 辺の DAG の辺のリスト |

ランダムなトポ順を作り、トポ順で前の頂点から後ろの頂点への辺だけを張る。頂点番号と辺の順番はシャッフルするので、出力からトポ順は分からない。

| オプション | 既定 | 意味 |
| --- | --- | --- |
| `.reach` | `Reach::none` | `Reach::weak` なら弱連結。`Reach::root` なら頂点 1 をトポ順の先頭にして、各頂点に前の頂点からの辺を 1 本ずつ入れる（頂点 1 から全頂点に到達できる）。どちらも `m >= n - 1` が必要。DAG は強連結にならないので `Reach::strong` はエラー |
| `.simple` | `true` | 多重辺を作らない。自己ループはどちらでも出ない |
| `.increasing` | `false` | 頂点番号をトポ順のままにして、常に `u < v` にする。「A_i < B_i」の制約がある問題向け |
| `.w` | なし | 重み（Range かラムダ） |

単純な DAG の辺の最大数は n(n-1)/2。

## 二部グラフ

```cpp
auto es = g.bipartite(n1, n2, m);                           // 左 n1 頂点、右 n2 頂点
auto es = g.bipartite(n1, n2, m, {.label = BipartiteLabel::offset});  // 右を n1+1 から
auto es = g.bipartite(n1, n2, m, {.label = BipartiteLabel::merged});  // n1+n2 頂点の通し番号
auto es = g.bipartite(n, m, {.connected = true});           // 総頂点数だけ指定
```

| 関数 | 返すもの |
| --- | --- |
| `g.bipartite(n1, n2, m, {...})` | 左 n1 頂点、右 n2 頂点、m 辺の二部グラフの辺のリスト |
| `g.bipartite(n, m, {...})` | 総頂点数 n の二部グラフ。左右の大きさは m 本の辺が入る分け方からランダムに選ぶ |

- `bipartite(n1, n2, m)`: 番号の振り方は `.label` で選ぶ（下の表）。
- `bipartite(n, m)`: 番号は常に `BipartiteLabel::merged`（`.label` は無視される）。

| `.label` | 番号の振り方 |
| --- | --- |
| `BipartiteLabel::separate`（省略時） | 左右に別々の番号を振る。各辺 `u v` の `u` が左（1 から n1）、`v` が右（1 から n2）。マッチングの問題によくある入力形式 |
| `BipartiteLabel::offset` | 左は 1 から n1、右は n1+1 から n1+n2。各辺 `u v` の `u` が左、`v` が右なので、常に `u < v` になる。「頂点 1..N が左、N+1..N+M が右」の形式の問題向け |
| `BipartiteLabel::merged` | 1 から n1+n2 をシャッフルして振る。どの番号が左になるかも、各辺の `u` と `v` のどちらが左かもランダム。「二部グラフか判定せよ」のような、普通のグラフとして入力される問題向け |

| オプション | 既定 | 意味 |
| --- | --- | --- |
| `.connected` | `false` | 連結にする。先に二部グラフの全域木を入れてから残りの辺を足す。`m >= n1 + n2 - 1` と、両側が 1 頂点以上あることが必要 |
| `.simple` | `true` | 多重辺を作らない |
| `.label` | `BipartiteLabel::separate` | 頂点番号の振り方（上の表） |
| `.ordered` | `false` | 各辺 `u v` を常に `u < v` で出す（`u` が左とは限らない）。`BipartiteLabel::merged` のときだけ使え、それ以外で指定するとエラー |
| `.w` | なし | 重み（Range かラムダ） |

単純な二部グラフの辺の最大数は n1 * n2。無向のみ。

## 辺に文字を付ける

重み `.w` は整数なので、文字を返すラムダを渡すと文字コードの数値が出る。辺に文字を付けたいときは、重みなしで作って自分で出す。

```cpp
for (auto e : g.tree(n)) g.out(e.u, e.v, g.choice("abc"));  // "u v c" を n-1 行
```

## 頂点番号

頂点番号は既定で 1 始まり。0 始まりにしたいときは `g.one_indexed` に `false` を代入する。`g.one_indexed` は関数でも `{...}` のオプションでもなく、`g` のメンバ変数（`bool`）。

```cpp
STRESS_GEN(zero) {
    g.one_indexed = false;  // ここから下で作る木や順列は 0 始まり
    ll n = g.i(2, 10);
    g.out(n);
    g.out(g.tree(n));
}
```

`g.one_indexed(false)` や `g.tree(n, {.one_indexed = false})` と書くとコンパイルエラーになる。

| 関数 | `true`（既定） | `false` |
| --- | --- | --- |
| `tree` / `graph` / `digraph` / `dag` | 1..n | 0..n-1 |
| `bipartite(n, m)` と `.label = merged` | 1..n | 0..n-1 |
| `bipartite(n1, n2, m)`（separate） | 左 1..n1、右 1..n2 | 左 0..n1-1、右 0..n2-1 |
| `bipartite` の `.label = offset` | 左 1..n1、右 n1+1..n1+n2 | 左 0..n1-1、右 n1..n1+n2-1 |
| `parents` | 親は 1..n-1 | 親は 0..n-2 |
| `parents` の `.ordered = false` | 1..n、根の親は 0 | 0..n-1、根の親は -1 |
| `perm` | 1..n | 0..n-1 |
| `tree` の `.rooted = true` の根 | 頂点 1 | 頂点 0 |
| `digraph` / `dag` の `Reach::root` の根 | 頂点 1 | 頂点 0 |

- 番号以外は変わらない。同じ seed なら、`false` のときの出力は `true` のときの番号からちょうど 1 引いたものになる。
- `g.i` / `g.vec` / `g.seq` などの値の範囲には効かない。範囲は自分で書いたとおりになる。
- `one_indexed` は関数を呼んだときに読まれる。途中で代入すると、それより後の呼び出しだけが変わり、すでに作った辺や順列はそのまま。1 つのジェネレーターの中で 1 始まりと 0 始まりを混ぜることもできる。
- 1 ケースごとに `g` を作り直すので、あるジェネレーターで `false` にしても、ほかのジェネレーターや次のケースは既定の `true` から始まる。

## 文字列

```cpp
auto s = g.str(n, "ab");                                    // 形は混ぜる
auto s = g.str(n, "abc", {.shape = StrShape::palindrome});
auto s = g.str(n, [&] { return g.coin(0.1) ? 'b' : 'a'; });
```

| 関数 | 返すもの |
| --- | --- |
| `g.str(n, alphabet, {...})` | alphabet の文字だけを使った長さ n の文字列 |
| `g.str(n, f)` | 各文字を `f()` で引いた長さ n の文字列 |
| `g.mutate(s, k, alphabet)` | s のランダムな位置を k 回書き換えた文字列。alphabet を省略すると s に出てくる文字から選ぶ |
| `g.strs(k, total, alphabet, {...})` | k 個の文字列。長さの総和は `i(k, total)` |
| `g.grid(h, w, ".#")` `g.grid(h, w, f)` | h 行 w 列のグリッド（`vector<string>`）。各マスを一様に選ぶか `f()` で引く |

`str` と `strs` のオプションは `.shape` だけ。

| `.shape` | 形 |
| --- | --- |
| `StrShape::random` | 各文字を一様に選ぶ |
| `StrShape::periodic` | 周期 p の繰り返し（p は半々の確率で 1 から min(n, 4)、または 1 から n/2）に、0 から 2 文字の書き換えを加える |
| `StrShape::palindrome` | 回文。半々の確率で全体が 1 つの回文、または 2 から 4 個の回文をつなげたもの |
| `StrShape::fibonacci` | 2 種類の文字で作るフィボナッチ文字列の一部分 |
| `StrShape::runs` | 同じ文字の連続（ラン）を並べたもの。隣のランは違う文字 |
| `StrShape::mixed`（省略時） | 上のどれかを選ぶ（random が 2/6、他は 1/6 ずつ） |

- `str`: periodic は書き換えが入るので、ちょうど周期的とは限らない（周期的に近いケースを作るため）。alphabet が 1 文字（同じ文字だけの重複を含む）なら、どの形でも同じ文字の繰り返しになる。
- `mutate`: 同じ位置や同じ文字を選ぶこともあるので、実際に変わる文字数は k 以下。
- `strs`: 各長さが 1 以上になるように `partition` で分ける。`total < k` だとエラー。

## 括弧列

```cpp
auto s = g.brackets(n);                                         // 長さ 2n、形は混ぜる
auto s = g.brackets(n, {.shape = BracketShape::deep});
auto s = g.brackets(n, {.pairs = "()[]"});                      // 2 種類の括弧
```

| 関数 | 返すもの |
| --- | --- |
| `g.brackets(n, {...})` | 長さ 2n の正しい括弧列（`string`） |

| オプション | 既定 | 意味 |
| --- | --- | --- |
| `.shape` | `BracketShape::mixed` | 括弧列の形（下の表） |
| `.pairs` | `"()"` | 開き括弧と閉じ括弧を組にして並べた文字列。`"()[]{}"` なら、対応する組ごとに 3 種類から一様に選ぶ |

| `.shape` | 形 |
| --- | --- |
| `BracketShape::random` | 長さ 2n の正しい括弧列から一様に選ぶ |
| `BracketShape::deep` | 深い入れ子。最大の深さが `ceil(n/2)` 以上 |
| `BracketShape::flat` | 平坦。半々で `()()...()`（深さ 1）か、`(()())` のような深さ 2 の塊を並べたもの |
| `BracketShape::mixed`（省略時） | 上のどれかを選ぶ（random が 2/4、他は 1/4 ずつ）。選んだ形は `brackets=形` のタグにする |

- random: 左から `(` と `)` を適当に置いていくと浅い列に偏るので、サイクル補題で一様にしている。`(` n 個と `)` n+1 個をシャッフルし、累積和が最初に最小になった位置の直後から回転させて、最後の `)` を除く。
- deep: 深さ d（`ceil(n/2)` 以上 n 以下、`i` で引くので n ちょうどの一本道も出やすい）の入れ子に、残りの n-d 組を 1〜3 個の一様な括弧列にしてランダムな位置へ差し込む。
- `.pairs`: 偶数文字で、空でないこと。1 組なら `"ab"` のように任意の 2 文字を使える。形は `(` `)` で作ってから種類を割り当てるので、同じ seed なら `.pairs` を変えても並びの形は同じ。

## 巨大整数

```cpp
auto s = g.big(100);                                        // ちょうど 100 桁の 10 進数
auto s = g.big(5, {.lead_zero = true});                     // "00731" なども出る
auto s = g.big(8, {.digits = digits::HEX});                 // 16 進、大文字
auto s = g.big_range("1", "1e100");                         // 1 以上 10^100 以下
auto s = g.big_range("0", "2^60-1", {.digits = digits::bin});   // 60 桁以下の 2 進
auto s = g.big_range("1", "1e18", {.digits = digits::hex});      // 範囲は 10 進、出力は 16 進
```

| 関数 | 返すもの |
| --- | --- |
| `g.big(len, {...})` | ちょうど len 桁の数（`std::string`） |
| `g.big_range(lo, hi, {...})` | 閉区間 `[lo, hi]` の数（`std::string`）。`lo` `hi` の書き方は [範囲の書き方](#範囲の書き方) |

| オプション | 既定 | 意味 |
| --- | --- | --- |
| `.digits` | `digits::dec` | 出力の進数（[.digits](#digits)）。`big` と `big_range` の両方 |
| `.lead_zero` | `false` | `true` なら先頭の桁が 0 でもいい。`big` だけ |

どちらも `g.out(s)` でそのまま出せる。

- `big`: 各桁は一様で、`.lead_zero = false` なら先頭の桁は 0 にしない。ただし len = 1 なら `"0"` も出る。
- `big_range`: 値で一様に選ぶとほとんどが最大桁数になってしまうので、先に桁数を一様に選び、その桁数の中で上の桁から順に選ぶ（値としては厳密な一様ではない）。1/8 の確率で端の値を返す。端の値は `lo`、`lo + 1`、`hi - 1`、`hi` と、範囲に入る b^k と b^k - 1（10 進なら `1000…0` と `999…9`）から選ぶ。
- `big_range`: 結果に先頭の 0 は付かない。`lo > hi` だとエラー。
- 負の数は扱わない。必要なら `(g.coin() ? "-" : "") + s` のように自分で付ける（`"-0"` に注意）。

### 範囲の書き方

`.digits` は出力の進数だけを決める。`lo` と `hi` はどの進数でも下の形で書く。問題文の制約はふつう 10 進や累乗で書かれているので、それをそのまま写せばいい。

| 書き方 | 意味 | 例 |
| --- | --- | --- |
| `123` | 10 進の整数（先頭の 0 はあってもいい） | `"0"` `"1000000007"` |
| `AeK` | A × 10^K（A は 10 進の整数） | `"1e18"` `"2e5"` |
| `B^K` | B^K（B は 2 以上、B と K は 10 進の整数） | `"2^60"` `"16^200000"` |
| 上のどれか + `-1` | 1 を引いた数 | `"2^60-1"` `"1e18-1"` |

読めるのはこの形だけで、式のパーサではない（`2^60+5` や `(10^9+7)*2`、階乗などは書けない）。それ以外の値は 10 進の数字で直接書く。形が違うとエラーになる。

### 計算量

範囲の文字列は呼ぶたびに出力の進数に変換する。計算量は次の通り（D は範囲を 10 進で書いたときの桁数、L は出力の進数での桁数）。

| 場合 | 計算量 | 目安（-O2） |
| --- | --- | --- |
| 出力が 10 進（`123` / `AeK`） | O(D) | 一瞬 |
| `B^K` で B が出力の進数と同じ（hex 出力で `16^K` など） | O(K) | `16^200000-1` で 1 回 3 ms ほど |
| それ以外（10 進の数を b 進にする、B が違う `B^K`） | O(D × L / 18)、つまり桁数の 2 乗 | 1 万桁で 15 ms、10 万桁で 1.5 秒 |

なので数万桁を超える範囲を 10 進以外で出したいときは、出力と同じ底の `B^K` で書く。乱数で 1 個作る部分はどの場合も O(L)。

### .digits

`.digits` は使う数字を値の小さい順に並べた文字列で、長さが進数になる。用意してある定数は次の通り。

| 定数 | 中身 |
| --- | --- |
| `digits::bin` | `01` |
| `digits::oct` | `01234567` |
| `digits::dec`（既定） | `0123456789` |
| `digits::hex` | `0123456789abcdef` |
| `digits::HEX` | `0123456789ABCDEF` |
| `digits::base36` | `0123456789abcdefghijklmnopqrstuvwxyz` |

ほかの並びも文字列で直接渡せる（`{.digits = "0123456789ABCDEFGHIJ"}` で 20 進など）。2 文字以上必要。

## 素数と高度合成数

```cpp
ll p = g.prime(1, 1000000000);                  // 10^9 以下のランダムな素数
auto v = g.highly_composite(1000000000000000000LL);
ll x = g.choice(v);                             // 10^18 以下の高度合成数をランダムに 1 個
ll w = v.back();                                // 10^18 以下で約数が最も多い数（約数 103680 個）
```

| 関数 | 返すもの |
| --- | --- |
| `g.prime(lo, hi)` | 閉区間 `[lo, hi]` の素数を 1 個 |
| `g.highly_composite(hi)` | `hi` 以下の高度合成数を小さい順に全部（`std::vector<ll>`） |
| `g.highly_composite(lo, hi)` | 閉区間 `[lo, hi]` の高度合成数を小さい順に全部 |

高度合成数は、それより小さいどの正の整数よりも約数が多い数（1, 2, 4, 6, 12, 24, 36, 48, 60, 120, ...）。`hi` 以下で約数が最も多い数は、`hi` 以下で最大の高度合成数になる。約数を列挙する解の最悪ケースを作りたいときに使う。

- `prime`: 1/8 の確率で範囲内の最小か最大の素数を返す。それ以外は値 x を一様に選び、x 以上で最初の素数（範囲内に無ければ x 以下で最後の素数）を返す。なので素数の間で一様ではなく、直前の間隔が広い素数ほど出やすい。
- `prime`: 判定は 64 bit で正しいミラーラビン。範囲は `long long` 全体で使える（`lo` が 2 未満なら 2 からとして扱う）。`long long` の範囲では素数の間隔は 2000 未満なので、1 回の呼び出しは十分速い。範囲に素数が無いと（`lo > hi` も）エラー。
- `highly_composite`: 値は乱数で変わらない。ランダムに選ぶなら `g.choice`、最悪ケースなら `.back()` を使う。
- `highly_composite`: `long long` に収まる高度合成数を初回の呼び出しで全部求めて使い回す（10^18 以下で 156 個）。範囲に 1 個も無いと（`lo > hi` も）エラー。
- 普段のランテスでは cap が小さいので、1, 2, 4, 6, 12 くらいは `g.i` でもよく出る。主な使いどころは `STRESS_BIG` で作る最大ケース（`st bench`）。

## 出力

| 関数 | 出力 |
| --- | --- |
| `g.out(a, b, ...)` | 引数を空白区切りで 1 行。`vector` は要素を空白区切りで展開する |
| `g.out(es)` | 辺のリストを 1 本 1 行。重み付きなら `u v w`、なければ `u v` |
| `g.out(iv)` | 区間のリスト（`Intervals`）を 1 個 1 行で `l r` |
| `g.out_lines(v)` | 1 要素 1 行（グリッドや文字列のリスト向け） |
| `g.raw(s)` | 改行なしでそのまま足す |

```cpp
g.out(n, m);          // "3 5"
g.out(a);             // "1 4 2"
g.out(n, a);          // "3 1 4 2"（1 行にまとまる）
g.out(s);             // 文字列もそのまま
g.out_lines(grid);
```

- `char` はそのまま 1 文字、`bool` は `1` / `0`、実数は値を表せる一番短い形（`std::to_chars`）で出る。
- `Edges` と `Intervals` と `vector<string>` は他の値と並べて `out(...)` に入れられない（コンパイルエラーになる）。それぞれ `out(es)`、`out(iv)`、`out_lines(v)` で単独で出す。
- 区間 1 個（`Interval`）は他の値と並べられ、`l r` の 2 つとして出る（`g.out(2, g.interval(1, n))` で `2 l r`）。
- 出力はバッファにためて、ジェネレーターが終わったときにまとめて書き出す。

## タグ

ケースの種類を記録しておくと、失敗したときに `st` がそれを表示する。

```text
WA  token 1: main='5' ref='6'
case=9473625110285193:3:random  ->  st repro 9473625110285193:3:random
tags: graph=hub, str=palindrome x3, heavy
```

mixed の形で選ばれたものは自動で付く。形を指定したときは付かない。

| タグ | 付くとき |
| --- | --- |
| `tree=形` | `tree(n)` で mixed が選んだ形 |
| `parents=形` | `parents(n)` で mixed が選んだ形 |
| `graph=形` `digraph=形` | `graph` / `digraph` で mixed が選んだ形 |
| `graph.base=形` `digraph.base=形` | random の形で最初に全域木を入れたとき（`graph` の `connected`、`digraph` の `weak` / `root`）、その木の形 |
| `str=形` | `str` / `strs` で mixed が選んだ形 |
| `seq=形` | `seq` で mixed が選んだ形 |
| `interval=形` `intervals=形` | `interval` / `intervals` で mixed が選んだ形 |
| `brackets=形` | `brackets` で mixed が選んだ形 |

| 関数 | 動き |
| --- | --- |
| `g.tag(name)` | ケースにタグを付ける。ジェネレーターの中で分岐したときの目印などに使う |

```cpp
STRESS_GEN(random) {
    int n = g.size(1, 10), q = g.size(1, 10);
    bool heavy = g.coin(0.2);
    if (heavy) g.tag("heavy");                              // 同じクエリばかりのケース
    g.tag("q=" + std::to_string(q));                        // 値をタグにしてもいい
    ...
}
```

- 同じタグを何度付けても 1 つにまとめ、2 回以上なら `x3` のように回数を出す。`strs(k, ...)` で palindrome が 3 本選ばれれば `str=palindrome x3` になる。
- 並びは最初に付けた順。
- タグは入力には出ない。`./gen` を手で実行したときも何も出さない（`st` が環境変数 `STRESS_TAGS` に書き出し先を渡したときだけ、そのファイルに書く）。
- 保存した失敗の `meta.json` の `tags` にも入る。
- ジェネレーターの名前（STRESS_GEN の名前）は `case=...` の最後に出るので、タグにしなくていい。

## 前の答えで復号するクエリ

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
