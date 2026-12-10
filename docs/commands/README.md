# コマンド一覧

問題のディレクトリ（`~/atcoder` など）で `st` を使う。`st` は `python3 ~/cp-stress-test/stress.py` の alias（[README](../../README.md#準備)）。

| コマンド | 内容 |
| --- | --- |
| [`st` / `st run`](run.md) | ランダムテストを回す |
| [`st repro`](repro.md) | 失敗したケースを 1 つ再現する |
| [`st try`](try.md) | 手で書いた入力で main と愚直解を走らせて判定する |
| [`st make`](make.md) | 入力ファイルだけ書き出す |
| [`st bench`](bench.md) | 生成した入力で main の実行時間と最大メモリを測る |
| [`st classify`](classify.md) | 小さい入力を愚直解の出力（答え）で分けて一覧にする |
| [`st last`](last.md) | 直前の失敗を表示する |
| [`st restore`](restore.md) | 退避した手書きの in.txt を戻す |
| [`st clean`](clean.md) | `.stress/` の失敗ケースを消す |
| [`st init`](init.md) | 雛形を置く |

`st` の後がコマンド名でなければ `st run` として扱う。オプションの一覧は `st --help`（`st run` のもの）や `st make --help` などでも出る。

```bash
st init            # gen.cpp の雛形を置く（-c で checker.cpp、-i で interactor.cpp も）
st                 # main.cpp と guchoku.cpp を gen.cpp の入力で 1000 回比べる
st -n 5000 --seed 42
st -g random -g all_same  # 使うジェネレーターを絞る
st -t 60           # 60 秒回す
st -j 4            # 4 本並列に回す（-j だけならコア数）
st -c              # checker.cpp でスペシャルジャッジ（--ref で愚直解の出力を第 3 引数に渡す）
st -i              # interactor.cpp でインタラクティブ
st --tl 1 --san    # TL 1 秒、ASan / UBSan / _GLIBCXX_DEBUG
st --cmp float:1e-6
st repro SEED:CAP:NAME    # 失敗時に表示されたケースを再現
st try                    # 手で書いた in.txt で main と愚直解を走らせて判定する
st make max -n 5 -o cases/  # 入力ファイルだけ書き出す
st bench max --tl 2       # 最大ケースで main の実行時間と最大メモリを測る（TLE なら終了コード 1）
st classify               # 小さい入力を愚直解の出力（答え）で分けて一覧にする
st last --to-in    # 直前の失敗を表示して in.txt にコピー
st restore         # 退避した手書きの in.txt を戻す
st clean           # 保存した失敗を消す
```

## どのコマンドで使えるか

ビルドと判定のオプションは、いくつかのコマンドで共通に使える。各オプションの意味は [st run](run.md) の表にある。

| オプション | run | repro | try | make | bench | classify |
| --- | --- | --- | --- | --- | --- | --- |
| `--san` `--cxxflags`（[ビルド](../build.md)） | ○ | ○ | ○ | ○ | ○ | ○ |
| `--gen-file` `--gen-tl` | ○ | ○ | | ○ | ○ | ○ |
| `--main` | ○ | ○ | ○ | | ○ | ○ |
| `--guchoku` `--tl` `--ref-tl` | ○ | ○ | ○ | | `--tl` だけ | ○ |
| `-c` `--ref` `-i` `--checker-tl` `--cmp` | ○ | ○ | ○ | | | |
| `--output-limit` `--no-leftover` | ○ | ○ | ○ | | ○ | ○ |
| `--no-to-in` | ○ | ○ | | | | |
| `-j` | ○ | | | | | ○ |

`--cxxflags` を書かないときは環境変数 `STRESS_CXXFLAGS`、`-j` を書かないときは環境変数 `STRESS_JOBS` を使う。

## 終了コード


| コード | 意味 |
| --- | --- |
| 0 | 全部 OK（`st repro` では再現しなかった、`st try` では判定なしも含む） |
| 1 | 失敗を見つけた（`st bench` では TLE、RE、OLE があった。`st classify` では分類に使うプログラムが TLE、RE、OLE になった） |
| 2 | ビルドや引数のエラー、GEN_FAIL、CHECKER_FAIL、INTERACTOR_FAIL、LABEL_FAIL（`st classify`） |
| 130 | Ctrl+C で止めた（走っていた main なども止める。縮小中の Ctrl+C は 1） |
