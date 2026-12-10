# st try

```bash
st try [FILE ...] [run と同じ判定のオプション]
```

手で書いた入力で main と愚直解（または checker、interactor）を走らせて判定する。FILE を省略すると in.txt を使う。gen.cpp は使わないので、無くても動く。

```text
$ st try
build ok (0.0s)
WA  token 1: main='22' ref='24'
main 1ms  guchoku 1ms
---- input ----
6
2 1 4 6 9 2
---- main ----
22
---- guchoku ----
24
files: .stress/run/
```

- OK のときも `OK  main 1ms  guchoku 1ms` の行のあとに入力と出力（`-i` ならやり取り）を出す。入力の読み残しも `st run` と同じく調べて警告を出す。`-i` では main の時間とクエリの回数を出す。
- 判定のオプション（`-c`、`--ref`、`-i`、`--cmp`、`--tl`、`--ref-tl`、`--checker-tl`、`--output-limit`、`--main`、`--guchoku`、`--no-leftover`）とビルドのオプション（`--san`、`--cxxflags`）は `st run` と同じ。`-i` のときは FILE を interactor の第 1 引数に渡す。
- 比較モードで guchoku.cpp が無ければ、`guchoku.cpp が無いので main だけ動かす（判定はしない）` と出して main だけを走らせ、`done  main 1ms` と出力を出す。`--guchoku` で別の名前を書いたときは、無ければエラーになる。
- 失敗しても `.stress/fail/` に保存しないし、in.txt も書き換えない。最後に走らせたファイルは `.stress/run/` に残る。
- FILE は `.stress/run/in.txt`（直前の `st try` や `st repro` の入力）や、`st try <(printf '3\n1 2 3\n')` のようなプロセス置換でもいい。
- FILE を複数渡すと（`st try cases/*.txt` など）1 ファイル 1 行で判定と時間を出し、失敗したものだけ、その行のすぐ後に入力と出力を出す。
- `st try -c in.txt` のように `-c` / `-i` の直後に C++ のソース（`.cpp` `.cc` `.cxx` `.c++` `.C`）でないファイルを書くと、st はそれを FILE として扱い直し、SRC は既定の checker.cpp / interactor.cpp にする。
- 終了コードは、全部 OK（または判定なし）なら 0、WA などがあれば 1、CHECKER_FAIL か INTERACTOR_FAIL があれば 2。
