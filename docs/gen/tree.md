# 木と根付き木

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
