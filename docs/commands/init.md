# st init

stress-test の `templates/` から雛形をコピーする。

```bash
st init            # gen.cpp
st init -c         # gen.cpp と checker.cpp
st init -i         # gen.cpp と interactor.cpp
st init gen2.cpp   # gen.cpp の雛形を gen2.cpp という名前で置く
```

| オプション | 内容 |
| --- | --- |
| `NAME` | 置くファイルの名前（gen.cpp だけを置くとき） |
| `-c` `--checker` | checker.cpp の雛形も置く |
| `-i` `--interactor` | interactor.cpp の雛形も置く |
| `--force` | 同じ名前のファイルがあっても上書きする |

- 同じ名前のファイルがあれば飛ばす。
- `NAME`: `-c` や `-i` と一緒に書いた名前は無視する。
