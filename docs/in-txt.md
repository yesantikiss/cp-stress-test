# in.txt への書き出し

`st run` と `st repro` は失敗すると入力を問題のディレクトリの in.txt にコピーする。`--no-to-in` を付けるとコピーしない。あとからコピーしたいときは [`st last --to-in`](commands/last.md)、退避した手書きの in.txt を戻すときは [`st restore`](commands/restore.md) を使う。

- st は書き出した in.txt の SHA-1 を `.stress/in.txt.sha1` に残す。
- コピーの前に in.txt があり、空でなく、中身がそれと違う（手で書いた、書き換えた）ときだけ `.stress/in.txt.bak` に退避する。
- st が書き出したものを上書きするときは退避しないので、失敗が続いても `.bak` には手書きの in.txt が残る。
- 退避は 1 つだけ。手書きの in.txt を書き換えて、また失敗すると `.bak` はその新しい方になる。
