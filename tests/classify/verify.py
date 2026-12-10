"""st classify が書いた .stress/classify/ を確かめる。

python3 verify.py <want: xor / sum / sign / nonzero / labelprog / multi> <log>
- 各ファイルの形: "# ラベル 件数"、空行、"## SEED:CAP:NAME" と入力、空行区切り
- 件数が見出しと合う、入力の長さ -> 文字列の順、ファイルをまたいでも同じ入力が無い
- 入力から答えを計算し直して、ラベルが合っている
- ログの "N distinct inputs" と合計が合う
"""
import re
import sys
from pathlib import Path


def nim(inp: str) -> tuple[int, list[int]]:
    toks = list(map(int, inp.split()))
    return toks[0], toks[1:1 + toks[0]]


def expected(mode: str, inp: str) -> str:
    n, a = nim(inp)
    x = 0
    for v in a:
        x ^= v
    if mode == "xor":
        return "First" if x else "Second"
    if mode == "sum":
        return "First" if sum(a) % 2 else "Second"
    if mode == "sign":
        return "negative" if x - 1 < 0 else "zero" if x - 1 == 0 else "positive"
    if mode == "nonzero":
        return "zero" if x - 1 == 0 else "nonzero"
    if mode == "labelprog":
        return ("First" if x else "Second") + "-n" + ("odd" if n % 2 else "even")
    if mode == "multi":
        return f"{n % 2}\\na/b" if x else f"{n % 2}"
    raise SystemExit(f"unknown mode {mode}")


def main() -> None:
    mode, log = sys.argv[1], Path(sys.argv[2]).read_text()
    outdir = Path(".stress/classify")
    seen: set[str] = set()
    total = 0
    for f in sorted(outdir.iterdir()):
        text = f.read_text()
        blocks = text.split("\n\n")
        m = re.fullmatch(r"# (.+) (\d+)\n?", blocks[0])
        assert m, (f, blocks[0])
        label, count = m.group(1), int(m.group(2))
        items = []
        for b in blocks[1:]:
            mm = re.fullmatch(r"## (\d+):(\d+):(\w+)\n((?:.*\n?)+)", b)
            assert mm, (f, b)
            items.append(mm.group(4).rstrip("\n") + "\n")
        assert len(items) == count, (f, len(items), count)
        keys = [(len(s.encode()), s.encode()) for s in items]
        assert keys == sorted(keys), f"{f}: not sorted"
        for s in items:
            assert s not in seen, f"duplicate input across files: {s!r}"
            seen.add(s)
            want = expected(mode, s)
            assert want == label, (f, s, want, label)
        total += count
    m = re.search(r"^(\d+) distinct inputs", log, re.M) or re.search(r"(\d+) distinct inputs", log)
    assert m and int(m.group(1)) == total, (m and m.group(1), total)
    print(f"ok {total}")


main()
