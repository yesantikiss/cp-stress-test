# グラフ（無向・有向・DAG・二部）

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
| `GraphShape::random` | 一様ランダムに辺を張る。`connected` なら最初に入れる全域木は [木](tree.md#木) の mixed と同じように形を混ぜる（path や deep なら直径の長いグラフになる） |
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
| `DigraphShape::random` | 一様ランダムに辺を張る。`weak` と `root` では最初に入れる全域木の形を [木](tree.md#木) の mixed と同じように混ぜる |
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
