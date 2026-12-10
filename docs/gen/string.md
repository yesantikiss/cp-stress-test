# 文字列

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
