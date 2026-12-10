# ビルド

main、愚直解、gen、checker、interactor を並列にビルドする。フラグは `-std=gnu++20 -O2 -DLOCAL -static`（`--san` のときは `-static` なし）。

| オプション | 内容 |
| --- | --- |
| `--san` | `-fsanitize=address,undefined -fno-omit-frame-pointer -g -D_GLIBCXX_DEBUG` を足す（下の注意を参照） |
| `--cxxflags "..."` | さらにフラグを足す。環境変数 `STRESS_CXXFLAGS` でもいい（`--cxxflags` が優先）。空白を含む引数もクォートして書ける。`-` で始まるときは `--cxxflags=-O0` や `--cxxflags="-O0 -g"` のように `=` でつなぐ |

- include パスには stress-test のディレクトリ（`stress/gen.hpp` などを読むため）、ACL、`$CP_LIBRARY_DIR`（既定 `~/cp-library`）を入れる。ACL は環境変数 `ACL_DIR`、なければ問題のディレクトリの `ac-library/` を使う（`atcoder/` を含むディレクトリを指す）。
- 問題のディレクトリに `pch_acl.hpp.gch` があり、ソースが `#include <atcoder/...>` を含むときは、`-include pch_acl.hpp` を付けてプリコンパイル済みヘッダを使う。main と愚直解だけで、`--san` のときは使わない。`pch_acl.hpp` 本体が無くフラグ不一致で `.gch` を使えなかったときは、PCH なしで自動でやり直す。
- `-static`（静的リンク）は、起動のたびの動的リンクを省いて 1 回 0.5 ms ほど速く起動するため。数 ms で終わるケースを何千回も回すときに効く。libstdc++ や libc の静的ライブラリが無くてリンクに失敗したときは、`-static` なしで自動でやり直す。
- main と愚直解には `-include stress/leftover.hpp -DSTRESS_LEFTOVER_NAME=main`（愚直解は `=ref`）を足す（[入力の読み残し](leftover.md)）。`--no-leftover` のときは足さない。
- バイナリは `.stress/bin/<種類>-<ハッシュ>` に置く。ハッシュはソースのパスとフラグから作るので、`--san` の有無などで別のバイナリになる。
- ソースか、それが include しているファイルが変わったときだけ再ビルドする。
- `--san`: ASan と `_GLIBCXX_DEBUG` が見つけたもの（範囲外アクセスなど）はその場でプログラムを止めるので RE になる。UBSan が見つけたもの（符号付き整数のオーバーフローなど）は stderr に出すだけで止まらないので、ほかに問題がなければ OK のままになる。RE にしたいときは `--cxxflags=-fno-sanitize-recover=undefined` を足す。

ビルドに失敗したらエラーを出して終了コード 2 で止まる。
