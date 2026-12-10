# st bench

```bash
st bench [NAME ...] [-n N] [--seed S] [--cap C] [--tl SEC] [--main SRC] [その他のオプション]
```

生成した入力で main だけを走らせ、ケースごとの実行時間と最大メモリ使用量（RSS、MB）を出す。

| オプション | 内容 |
| --- | --- |
| `NAME ...` `--seed S` `--cap C` | `st make` と同じ |
| `-n N` `--count N` | ジェネレーターごとの個数（既定 3） |
| `--tl SEC` | 制限時間（既定 2 秒） |
| `--output-limit MB` | 出力の上限（既定 64 MB） |
| `--main SRC` | 解答（既定 main.cpp） |
| `--no-leftover` | 入力の読み残しを調べない（[入力の読み残し](../leftover.md)） |

ビルドのオプション（`--gen-file`、`--san`、`--cxxflags`、`--gen-tl`）も使える。

- `--tl` の 8 割を超えたケースは黄色で出す。
- 最大メモリは `wait4` の `ru_maxrss` で測る。Linux では親プロセス（Python）の使用量より小さい値は親の値（十数〜数十 MB 程度）で下限が付く。
- TLE、RE、OLE が 1 つでもあれば終了コード 1、なければ一番遅かった時間と最大のメモリ使用量を出して 0。
- 使った入力は `.stress/bench/` に残る（次の `st bench` で消える）。
