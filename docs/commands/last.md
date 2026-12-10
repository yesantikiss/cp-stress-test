# st last

```bash
st last [--to-in]
```

直前に保存した失敗（`.stress/last`）を、走らせたときと同じ形で表示する。

| オプション | 内容 |
| --- | --- |
| `--to-in` | 失敗した入力を in.txt にコピーする |

- `--to-in`: `st run` や `st repro` を `--no-to-in` 付きで走らせたあとや、in.txt を書き換えたあとに使う。退避のしかたは自動の書き出しと同じ（[in.txt への書き出し](../in-txt.md)）。
