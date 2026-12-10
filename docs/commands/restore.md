# st restore

```bash
st restore [--force]
```

`.stress/in.txt.bak` を in.txt に戻す。失敗した入力を in.txt に書き出すときに、手で書いていた in.txt を退避したもの（[in.txt への書き出し](../in-txt.md)）。

| オプション | 内容 |
| --- | --- |
| `--force` | 今の in.txt を手で書き換えていても上書きする |

- 今の in.txt が st の書き出したものでなく（手で書き換えていて）、`.bak` とも違うときは、消さないように止まる。`--force` で上書きする。
- 戻したあとの in.txt は手書きとして扱うので、次に失敗したときはまた `.bak` に退避する。
