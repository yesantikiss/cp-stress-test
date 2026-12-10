# ドキュメントの目次

## はじめに

- [README](../README.md): 入れ方と最初の 1 回
- [目的から探す](recipes.md): やりたいことから、使うコマンドや関数を引く

## コマンド

- [コマンド一覧](commands/README.md): 全コマンド、どのコマンドでどのオプションが使えるか、終了コード
- [st run](commands/run.md): ランダムテストを回す（`st` だけでもいい）
- [st repro](commands/repro.md): 失敗したケースを 1 つ再現する
- [st try](commands/try.md): 手で書いた入力で判定する
- [st make](commands/make.md): 入力ファイルだけ書き出す
- [st bench](commands/bench.md): main の実行時間と最大メモリを測る
- [st classify](commands/classify.md): 小さい入力を答えで分けて一覧にする
- [st last](commands/last.md) / [st restore](commands/restore.md) / [st clean](commands/clean.md) / [st init](commands/init.md)

## しくみ

- [判定と実行環境](verdict.md): 判定の種類、比較方法（`--cmp`）、スタックや出力の上限、実行時間の表示
- [seed と cap、縮小](seed.md): ケースの決まり方と、失敗したあと小さい入力を探し直すしくみ
- [並列実行](parallel.md): `-j` と `STRESS_JOBS`、本数の選び方
- [in.txt への書き出し](in-txt.md): 失敗した入力のコピーと、手書きの in.txt の退避
- [入力の読み残し](leftover.md): 入力を最後まで読まずに終わったときの警告
- [ビルド](build.md): コンパイルのフラグ、`--san`、PCH、ライブラリの場所
- [.stress/ の中身](stress-dir.md): 保存した失敗や作業場所のファイル

## ファイルの書き方

- [gen.cpp](gen/README.md): ジェネレーターと `stress/gen.hpp` の関数（型ごとのページへの目次）
- [checker.cpp](checker.md): スペシャルジャッジと `stress/judge.hpp`
- [インタラクティブ問題](interactive.md): interactor.cpp、`stress/interact.hpp`、適応的な interactor

## このライブラリ自体のこと

- [このライブラリのテスト](testing.md): テストの回し方（`bash tests/run_tests.sh`）、何を確かめているか、CI、テストしていないもの
