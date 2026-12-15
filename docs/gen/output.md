# 出力とタグ

## 出力

| 関数 | 出力 |
| --- | --- |
| `g.out(a, b, ...)` | 引数を空白区切りで 1 行。`vector` は要素を空白区切りで展開する |
| `g.out(es)` | 辺のリストを 1 本 1 行。重み付きなら `u v w`、なければ `u v` |
| `g.out(iv)` | 区間のリスト（`Intervals`）を 1 個 1 行で `l r` |
| `g.out(ps)` | 点のリスト（`Points`）を 1 個 1 行で `x y` |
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
- `Edges` と `Intervals` と `Points` と `vector<string>` は他の値と並べて `out(...)` に入れられない（コンパイルエラーになる）。それぞれ `out(es)`、`out(iv)`、`out(ps)`、`out_lines(v)` で単独で出す。
- 区間 1 個（`Interval`）は他の値と並べられ、`l r` の 2 つとして出る（`g.out(2, g.interval(1, n))` で `2 l r`）。点 1 個（`Point`）も同じく `x y` の 2 つとして出る。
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
| `points=形` | `points` で mixed が選んだ形 |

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
