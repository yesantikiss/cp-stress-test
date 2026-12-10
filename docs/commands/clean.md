# st clean

```bash
st clean [--all]
```

`.stress/` の fail、run、last、bench、make、classify と、`/dev/shm` に置いた作業場所を消す（[.stress/ の中身](../stress-dir.md)）。

| オプション | 内容 |
| --- | --- |
| `--all` | ビルド済みのバイナリ（`.stress/bin/`）も消す |
