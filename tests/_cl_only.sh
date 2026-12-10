#!/usr/bin/env bash
# gen.hpp / adaptive.hpp の単体テストと、わざとバグらせた解でのドライバの動作確認。
# 何を確かめているかは docs/testing.md。
set -uo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
build_dir="${TMPDIR:-/tmp}/cp-stress-test-cltests"
mkdir -p "$build_dir"
fail=0
check() {  # check <name> <expected exit> <command...>
    local name="$1" want="$2"; shift 2
    "$@" >"$build_dir/$name.log" 2>&1
    local got=$?
    if [ "$got" -eq "$want" ]; then echo "ok   $name"; else echo "FAIL $name (exit $got, want $want)"; tail -20 "$build_dir/$name.log"; fail=1; fi
}
kind_is() {  # kind_is <check の名前> <判定>: その check が保存した失敗（ログの saved: の行）の meta.json の kind
    local dir got=""
    dir="$(sed -n 's/^saved: //p' "$build_dir/$1.log" | tail -1)"
    [ -n "$dir" ] && got="$(python3 -c 'import json,sys;print(json.load(open(sys.argv[1]+"/meta.json"))["kind"])' "$dir" 2>/dev/null)"
    if [ "$got" = "$2" ]; then echo "ok   $1_kind"; else echo "FAIL $1_kind (kind '$got', want '$2')"; fail=1; fi
}
log_lacks() {  # log_lacks <名前> <check の名前> <grep -E のパターン>
    if grep -qE "$3" "$build_dir/$2.log"; then echo "FAIL $1 (/$3/ in $2.log)"; grep -E "$3" "$build_dir/$2.log" | head -5; fail=1; else echo "ok   $1"; fi
}
log_has() {  # log_has <名前> <check の名前> <grep -E のパターン>
    if grep -qE "$3" "$build_dir/$2.log"; then echo "ok   $1"; else echo "FAIL $1 (no /$3/ in $2.log)"; tail -20 "$build_dir/$2.log"; fail=1; fi
}

st() { python3 "$root/stress.py" "$@"; }
# st classify（小さい入力を愚直解の出力で分ける）
work_cl="$build_dir/classify"
rm -rf "$work_cl" && cp -r "$root/tests/classify" "$work_cl" && cd "$work_cl"
cl_verify() {  # cl_verify <名前> <want> <check の名前>: .stress/classify/ の形と中身を verify.py で確かめる
    if python3 verify.py "$2" "$build_dir/$3.log" >"$build_dir/$1.log" 2>&1; then echo "ok   $1"; else echo "FAIL $1"; tail -5 "$build_dir/$1.log"; fail=1; fi
}
mkdir -p .stress/classify && echo stale > .stress/classify/stale.txt
check cl_raw 0 st classify --seed 1
cl_verify cl_raw_files xor cl_raw
[ ! -e .stress/classify/stale.txt ] && echo "ok   cl_recreated" || { echo "FAIL cl_recreated"; fail=1; }
[ "$(ls .stress/classify)" = "$(printf 'First.txt\nSecond.txt')" ] && echo "ok   cl_raw_names" || { echo "FAIL cl_raw_names ($(ls .stress/classify | tr '\n' ' '))"; fail=1; }
log_has cl_raw_summary cl_raw '^[0-9]+ distinct inputs \([0-9]+ duplicates skipped\)  2 labels  max guchoku [0-9]+ms'
log_has cl_raw_header  cl_raw 'prog=guchoku label=raw gens=nim max_cap=5 n=1000 base_seed=1'
log_has cl_raw_row     cl_raw '^First +[0-9]+ \([0-9]+%\)  \.stress/classify/First\.txt$'
# 例は小さい順に既定で 3 件。最初は n = 1 の入力
log_has cl_raw_example cl_raw '^    1 \| 1  case=[0-9]+:1:nim$'
[ "$(grep -c '^    ' "$build_dir/cl_raw.log")" -eq 6 ] && echo "ok   cl_raw_3_examples" || { echo "FAIL cl_raw_3_examples"; fail=1; }
# 同じ seed なら同じ結果
cp -r .stress/classify "$build_dir/cl_first"
check cl_same_seed 0 st classify --seed 1
diff -r "$build_dir/cl_first" .stress/classify >/dev/null && echo "ok   cl_same_seed_files" || { echo "FAIL cl_same_seed_files"; fail=1; }
rm -rf "$build_dir/cl_first"
# ファイルの ## の行を st repro に渡すと同じ入力になる
cl_id="$(sed -n 's/^## //p' .stress/classify/Second.txt | sed -n 3p)"
cl_body="$(awk -v id="## $cl_id" '$0==id{f=1;next} f&&/^$/{exit} f' .stress/classify/Second.txt)"
check cl_repro 0 st repro "$cl_id" --guchoku guchoku.cpp --main guchoku.cpp --no-to-in
[ "$(cat .stress/run/in.txt)" = "$cl_body" ] && echo "ok   cl_repro_same_input" || { echo "FAIL cl_repro_same_input ($cl_id)"; fail=1; }
# --max-cap 1 なら n = 1 の入力だけ（4 通り）
check cl_max_cap 0 st classify --seed 1 --max-cap 1 -n 100
log_has cl_max_cap_4 cl_max_cap '^4 distinct inputs \(96 duplicates skipped\)'
log_lacks cl_max_cap_only1 cl_max_cap 'case=[0-9]+:[02-9]:'
# --examples
check cl_examples0 0 st classify --seed 1 -n 200 --examples 0
log_lacks cl_examples0_none cl_examples0 '^    '
check cl_examples1 0 st classify --seed 1 -n 200 --examples 1
[ "$(grep -c '^    ' "$build_dir/cl_examples1.log")" -eq 2 ] && echo "ok   cl_examples1_two" || { echo "FAIL cl_examples1_two"; fail=1; }
# --prog main で main の出力で分ける
check cl_prog_main 0 st classify --seed 1 --prog main -n 300
cl_verify cl_prog_main_files sum cl_prog_main
log_has cl_prog_main_time cl_prog_main 'max main [0-9]+ms'
# --label sign / nonzero と、そのままの数のラベルは数の順に並ぶ
check cl_sign 0 st classify --seed 1 --guchoku guchoku_xor.cpp --label sign -n 300
cl_verify cl_sign_files sign cl_sign
[ "$(grep -oE '^(negative|zero|positive)' "$build_dir/cl_sign.log" | tr '\n' ' ')" = "negative zero positive " ] \
    && echo "ok   cl_sign_order" || { echo "FAIL cl_sign_order"; fail=1; }
check cl_nonzero 0 st classify --seed 1 --guchoku guchoku_xor.cpp --label nonzero -n 300
cl_verify cl_nonzero_files nonzero cl_nonzero
[ "$(grep -oE '^(zero|nonzero) ' "$build_dir/cl_nonzero.log" | tr '\n' ' ')" = "zero  nonzero  " ] \
    && echo "ok   cl_nonzero_order" || { echo "FAIL cl_nonzero_order"; fail=1; }
check cl_numeric 0 st classify --seed 1 --guchoku guchoku_xor.cpp -n 300 --examples 0
[ "$(grep -E '^-?[0-9]+ +[0-9]+ \(' "$build_dir/cl_numeric.log" | cut -d' ' -f1 | tr '\n' ' ')" = "-1 0 1 2 " ] \
    && echo "ok   cl_numeric_order" || { echo "FAIL cl_numeric_order"; fail=1; }
[ -f .stress/classify/-1.txt ] && echo "ok   cl_numeric_file" || { echo "FAIL cl_numeric_file"; fail=1; }
check cl_nonzero_bad 2 st classify --seed 1 --label nonzero -n 10
log_has cl_nonzero_bad_msg cl_nonzero_bad '^LABEL_FAIL  --label nonzero: .*Second'
# 自作のラベルのプログラム（.cpp、拡張子なし、実行できるスクリプト）。入力のパスを第 1 引数で受ける
check cl_label_cpp 0 st classify --seed 1 --label label.cpp -n 300
cl_verify cl_label_cpp_files labelprog cl_label_cpp
check cl_label_noext 0 st classify --seed 1 --label ./label -n 300
cl_verify cl_label_noext_files labelprog cl_label_noext
# ./label と label.cpp が両方あれば label.cpp を使う（古い ./label は使わない）
printf '#!/bin/sh\necho STALE\n' > label && chmod +x label
check cl_label_prefer_src 0 st classify --seed 1 --label ./label -n 100
log_lacks cl_label_prefer_src_no_stale cl_label_prefer_src 'STALE'
rm -f label
check cl_label_sh 0 st classify --seed 1 --label ./label.sh -n 100
[ "$(ls .stress/classify | tr '\n' ' ')" = "F.txt S.txt " ] && echo "ok   cl_label_sh_files" || { echo "FAIL cl_label_sh_files"; fail=1; }
check cl_label_re    2 st classify --seed 1 --label label_re.cpp -n 10
log_has cl_label_re_msg cl_label_re '^LABEL_FAIL  label program: exit 3'
log_has cl_label_re_stderr cl_label_re 'label crashed'
check cl_label_empty 2 st classify --seed 1 --label label_empty.cpp -n 10
log_has cl_label_empty_msg cl_label_empty 'printed nothing'
check cl_label_none  2 st classify --seed 1 --label nosuch -n 10
printf 'x\n' > notexec && check cl_label_noexec 2 st classify --seed 1 --label ./notexec -n 10
log_has cl_label_noexec_msg cl_label_noexec 'not executable'
# 改行や / を含むラベルは、見出しでは \n にし、ファイル名は _ にしてハッシュを付ける。行末の空白と末尾の空行は無視
check cl_multi 0 st classify --seed 1 --guchoku guchoku_multi.cpp -n 300
cl_verify cl_multi_files multi cl_multi
[ "$(ls .stress/classify | grep -cE '^[01]_a_b-[0-9a-f]{8}\.txt$')" -eq 2 ] && [ -f .stress/classify/0.txt ] && [ -f .stress/classify/1.txt ] \
    && echo "ok   cl_multi_names" || { echo "FAIL cl_multi_names ($(ls .stress/classify | tr '\n' ' '))"; fail=1; }
# 生成器をまたいでも同じ入力は 1 回だけ（n だけの入力なので 5 通り）
check cl_dedup_gens 0 st classify --gen-file gen_one.cpp --seed 1 -n 300
log_has cl_dedup_gens_5 cl_dedup_gens '^5 distinct inputs \(295 duplicates skipped\)'
log_has cl_dedup_gens_names cl_dedup_gens 'gens=one,two '
# STRESS_BIG は名前を書いたときだけ使う
check cl_big_named 0 st classify nim big --seed 1 -n 20 --examples 0
log_has cl_big_named_gens cl_big_named 'gens=nim,big '
log_lacks cl_big_default cl_raw 'gens=.*big'
# 愚直解の RE / TLE は 1 件で打ち切り、入力と st repro とそこまでの分類を出す（終了コード 1）
check cl_ref_re 1 st classify --seed 1 --guchoku guchoku_re.cpp
log_has cl_ref_re_kind  cl_ref_re '^REF_RE  guchoku: signal SIGABRT'
log_has cl_ref_re_repro cl_ref_re '^case=[0-9]+:[0-9]+:nim  ->  st repro [0-9]+:[0-9]+:nim --guchoku guchoku_re.cpp$'
log_has cl_ref_re_stderr cl_ref_re 'boom n=[4-9]'
log_has cl_ref_re_sofar cl_ref_re '^---- classified so far ----  [0-9]+ distinct inputs'
python3 -c '
import pathlib,sys
for f in pathlib.Path(".stress/classify").iterdir():
    for b in f.read_text().split("\n\n")[1:]:
        if int(b.split("\n")[1]) >= 4: sys.exit(1)
' && echo "ok   cl_ref_re_partial_files" || { echo "FAIL cl_ref_re_partial_files"; fail=1; }
cl_re_id="$(sed -n 's/^case=\([^ ]*\)  ->.*/\1/p' "$build_dir/cl_ref_re.log")"
check cl_ref_re_repro_run 1 st repro "$cl_re_id" --guchoku guchoku_re.cpp --main guchoku.cpp --no-to-in
kind_is cl_ref_re_repro_run REF_RE
check cl_ref_tle 1 st classify --seed 1 --guchoku guchoku_tle.cpp --ref-tl 0.3
log_has cl_ref_tle_kind cl_ref_tle '^REF_TLE  guchoku exceeded 0.3s'
check cl_main_re 1 st classify --seed 1 --prog main --main guchoku_re.cpp
log_has cl_main_re_kind  cl_main_re '^RE  main: signal SIGABRT'
log_has cl_main_re_repro cl_main_re 'st repro [0-9]+:[0-9]+:nim --main guchoku_re.cpp$'
# 一番小さい入力で落ちたら分類は無く、前のファイルも残さない
check cl_first_fail 1 st classify --seed 1 --guchoku label_re.cpp -n 10
log_has cl_first_fail_msg cl_first_fail '分類したケースはない'
[ ! -e .stress/classify ] && echo "ok   cl_first_fail_no_dir" || { echo "FAIL cl_first_fail_no_dir"; fail=1; }
check cl_gen_fail 2 st classify --seed 1 --gen-file gen_bad.cpp
# 失敗は「入力の長さ -> 文字列」の順で一番前（一番小さい入力）のもの。n >= 4 で落ちるので n = 4 の入力になる
grep -A1 '^---- input ----$' "$build_dir/cl_ref_re.log" | tail -1 | grep -qx '4' \
    && echo "ok   cl_ref_re_smallest" || { echo "FAIL cl_ref_re_smallest"; fail=1; }
# -j: 並列でも -j 1 と同じファイル、同じ失敗、同じそこまでの分類になる
cl_same_j() {  # cl_same_j <名前> <want exit> <st classify の引数...>
    local name="$1" want="$2"; shift 2
    check "${name}_j1" "$want" st classify "$@" -j 1
    rm -rf "$build_dir/${name}_j1_files"; [ -d .stress/classify ] && cp -r .stress/classify "$build_dir/${name}_j1_files"
    check "${name}_j4" "$want" st classify "$@" -j 4
    log_has "${name}_j4_header" "${name}_j4" ' jobs=4$'
    local a b
    a="$(grep -E '^(case=|[A-Z_]+  )' "$build_dir/${name}_j1.log")"; b="$(grep -E '^(case=|[A-Z_]+  )' "$build_dir/${name}_j4.log")"
    if [ "$a" = "$b" ] && { { [ ! -d "$build_dir/${name}_j1_files" ] && [ ! -d .stress/classify ]; } || diff -r "$build_dir/${name}_j1_files" .stress/classify >/dev/null; }; then
        echo "ok   ${name}_same"; else echo "FAIL ${name}_same"; diff <(echo "$a") <(echo "$b") | head -5; fail=1; fi
    rm -rf "$build_dir/${name}_j1_files"
}
cl_same_j cl_j_raw     0 --seed 1
cl_same_j cl_j_label   0 --seed 2 --label label.cpp -n 500
cl_same_j cl_j_main    0 --seed 3 --prog main -n 500
cl_same_j cl_j_ref_re  1 --seed 1 --guchoku guchoku_re.cpp
cl_same_j cl_j_main_re 1 --seed 4 --prog main --main guchoku_re.cpp
cl_same_j cl_j_label_fail 2 --seed 1 --label nonzero -n 100
cl_same_j cl_j_gen_fail 2 --seed 1 --gen-file gen_bad.cpp
cl_same_j cl_j_tle     1 --seed 1 --guchoku guchoku_tle.cpp --ref-tl 0.3 -n 200
check cl_j_dedup 0 st classify --gen-file gen_one.cpp --seed 1 -n 300 -j 4
log_has cl_j_dedup_5 cl_j_dedup '^5 distinct inputs \(295 duplicates skipped\)'
check cl_j_leftover1 0 st classify --seed 1 --guchoku guchoku_leftover.cpp -n 50 -j 1
check cl_j_leftover 0 st classify --seed 1 --guchoku guchoku_leftover.cpp -n 50 -j 3
log_has cl_j_leftover_msg cl_j_leftover 'guchoku が [0-9]+ ケース中 [0-9]+ ケースで入力を読み残しています'
[ "$(grep -A1 読み残し "$build_dir/cl_j_leftover.log")" = "$(grep -A1 読み残し "$build_dir/cl_j_leftover1.log")" ] \
    && echo "ok   cl_j_leftover_same_example" || { echo "FAIL cl_j_leftover_same_example"; fail=1; }
# 既定は STRESS_JOBS（st run と同じ）。-j が優先
check cl_env_jobs 0 env STRESS_JOBS=3 python3 "$root/stress.py" classify --seed 1 -n 50
log_has cl_env_jobs_header cl_env_jobs ' jobs=3$'
check cl_env_jobs_override 0 env STRESS_JOBS=3 python3 "$root/stress.py" classify --seed 1 -n 50 -j 1
log_lacks cl_env_jobs_override_header cl_env_jobs_override 'jobs='
check cl_env_jobs_bad 2 env STRESS_JOBS=x python3 "$root/stress.py" classify --seed 1 -n 50
check cl_j_neg 2 st classify -j -1
# 入力の読み残しの警告
check cl_leftover 0 st classify --seed 1 --guchoku guchoku_leftover.cpp -n 50
log_has cl_leftover_msg cl_leftover 'guchoku が [0-9]+ ケース中 [0-9]+ ケースで入力を読み残しています'
check cl_no_leftover 0 st classify --seed 1 --guchoku guchoku_leftover.cpp -n 50 --no-leftover
log_lacks cl_no_leftover_msg cl_no_leftover '読み残し'
# 引数の検証
check cl_arg_n0      2 st classify -n 0
check cl_arg_cap0    2 st classify --max-cap 0
check cl_arg_ex_neg  2 st classify --examples -1
check cl_arg_ltl0    2 st classify --label-tl 0
check cl_arg_prog    2 st classify --prog checker
# st clean で消える
check cl_clean 0 st clean
[ ! -e .stress/classify ] && echo "ok   cl_clean_removed" || { echo "FAIL cl_clean_removed"; fail=1; }


[ "$fail" -eq 0 ] && echo PASS || echo SOMEFAIL
