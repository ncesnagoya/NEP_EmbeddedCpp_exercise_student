#!/usr/bin/env bash
# watch-node（見守りセンサーノード）の自動チェック
#
# 使い方: bash tools/check_watch_node.sh start    または   bash tools/check_watch_node.sh answer
# （通常は make check-watch-node / make check-watch-node-answer から呼び出す）
#
# start（受講者用）:
#   各段階の start/ を警告なしでビルドでき，実行結果が模範解答と一致するかを確認する。
#   初期状態では，段階1〜4は不具合が残っているのでNGになる。
# answer（講師用。answer/ があるときだけ使える）:
#   [1] 初期コードが，意図した不具合のとおりの実行結果になる
#   [2] 模範解答と段階2の実演が，期待どおりの実行結果になる
#   [3] C++の機能で防ぐはずの誤りが，コンパイル時に検出される
#
# コンパイラを変えるとき: CXX=clang++ make check-watch-node-answer

set -u

MODE="${1:?usage: check_watch_node.sh start|answer}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SRC="$ROOT/watch-node"
BUILD="$ROOT/build/check-watch-node-$MODE"
EXPECTED="$ROOT/tools/expected_watch_node"
CMAKE="${CMAKE:-cmake}"
CXX="${CXX:-g++}"

PASS=0
FAIL=0
ok()  { echo "  [OK] $1"; PASS=$((PASS+1)); }
ng()  { echo "  [NG] $1"; FAIL=$((FAIL+1)); }

case "$MODE" in
  start) ;;
  answer)
    if [ ! -d "$SRC/steps/step1/answer" ]; then
      echo "模範解答（watch-node/steps/*/answer）がないため実行できない" >&2
      exit 2
    fi ;;
  *) echo "usage: check_watch_node.sh start|answer" >&2; exit 2 ;;
esac

echo "=== watch-node（$MODE）チェック開始 ==="

if ! "$CMAKE" --version > /dev/null 2>&1; then
  ng "CMakeを実行できない（$CMAKE）。別の場所にあるときは CMAKE=/path/to/cmake を指定する"
  exit 1
fi

# 毎回作り直す（前回の警告を見落とさないため）
rm -rf "$BUILD"
mkdir -p "$BUILD"
if ! "$CMAKE" -S "$SRC" -B "$BUILD" -DCMAKE_CXX_COMPILER="$CXX" > "$BUILD/configure.log" 2>&1; then
  ng "CMakeの設定に失敗（詳細: ${BUILD#"$ROOT"/}/configure.log）"
  tail -15 "$BUILD/configure.log" | sed 's/^/    | /'
  exit 1
fi

# run_target ターゲット名 期待値のファイル名 説明
run_target() {
  local log="$BUILD/$1.build.log" out="$BUILD/$1.txt"
  if ! "$CMAKE" --build "$BUILD" --target "$1" > "$log" 2>&1; then
    ng "$3: コンパイルエラー（詳細: ${log#"$ROOT"/}）"
    grep -E 'error' "$log" | head -5 | sed 's/^/    | /'
    return
  fi
  # リンカの警告（ld: warning）は環境によるものなので数えない
  if grep -v '^ld: ' "$log" | grep -q 'warning:'; then
    ng "$3: コンパイル時に警告が出ている"
    grep 'warning:' "$log" | head -5 | sed 's/^/    | /'
    return
  fi
  if ! "$BUILD/$1" > "$out" 2>&1; then
    ng "$3: 実行時エラー"
  elif diff -u --strip-trailing-cr "$EXPECTED/$2.txt" "$out" > "$out.diff"; then
    ok "$3"
  else
    ng "$3: 実行結果が期待と異なる（-が期待，+が実際）"
    tail -n +4 "$out.diff" | grep '^[-+]' | head -10 | sed 's/^/    | /'
  fi
}

if [ "$MODE" = "start" ]; then
  for s in 1 2 3 4; do
    run_target "step${s}_start" "step${s}_answer" "段階${s}"
  done
  run_target extra_start extra_answer "発展課題（書き直しても実行結果が変わらない）"
else
  for s in step1 step2 step3 step4 extra; do
    run_target "${s}_start" "${s}_start" "$s 初期コード"
    run_target "${s}_answer" "${s}_answer" "$s 模範解答"
  done
  run_target step2_race_unguarded step2_race_unguarded "step2 実演（割込み禁止なし）"
  run_target step2_race_guarded step2_race_guarded "step2 実演（割込み禁止あり）"

  # --- コンパイル時に検出されるべき誤りの確認 ---
  # detects 説明 インクルード先 エラーに含まれる語 正しいコード 誤ったコード
  # 正しいコードが通ることも確かめ，無関係なエラーを「検出できた」と数えないようにする
  FLAGS="-std=c++17 -Wall -Wextra -Werror -fno-exceptions -fno-rtti -fsyntax-only -I$SRC/sim"
  detects() {
    local log="$BUILD/probe.log"
    printf '%s\n' "$4" > "$BUILD/probe_ok.cpp"
    printf '%s\n' "$5" > "$BUILD/probe_ng.cpp"
    if ! $CXX $FLAGS -I"$2" "$BUILD/probe_ok.cpp" > "$log" 2>&1; then
      ng "$1: 正しいコードがコンパイルできない"
      head -5 "$log" | sed 's/^/    | /'
    elif $CXX $FLAGS -I"$2" "$BUILD/probe_ng.cpp" > "$log" 2>&1; then
      ng "$1: 誤りが検出されない"
    elif grep -qE "$3" "$log"; then
      ok "$1"
    else
      ng "$1: 想定と異なるエラーになった"
      head -5 "$log" | sed 's/^/    | /'
    fi
  }

  A="$SRC/steps"
  detects "段階1: センサの代わりにピンを渡すとエラー" "$A/step1/answer" "Pin" \
    '#include "board.hpp"
void f() { board::configure(board::Sensor::Motion, board::Rate::Every1s); }' \
    '#include "board.hpp"
void f() { board::configure(board::Pin::Alarm, board::Rate::Every1s); }'
  detects "段階2: IrqGuardをコピーするとエラー" "$A/step2/answer" "deleted" \
    '#include "irq_guard.hpp"
void f() { IrqGuard a; }' \
    '#include "irq_guard.hpp"
void f() { IrqGuard a; IrqGuard b(a); }'
  detects "段階3: 戻り値を無視すると警告" "$A/step3/answer" "unused-result" \
    '#include "temperature.hpp"
bool f(const Sample& s) { return temperature_x10(s).has_value(); }' \
    '#include "temperature.hpp"
void f(const Sample& s) { temperature_x10(s); }'

  mkdir -p "$BUILD/frame16"
  sed 's|^    std::uint8_t reserved;|    std::uint32_t timestamp_ms;\
    std::uint8_t reserved;|' "$A/step4/answer/frame.hpp" > "$BUILD/frame16/frame16.hpp"
  detects "段階4: フレームが8バイトでなくなるとエラー" "$BUILD/frame16" "8バイト|static assertion|static_assert" \
    "#include \"$A/step4/answer/frame.hpp\"" \
    '#include "frame16.hpp"'
fi

echo "=== watch-node（$MODE）結果: OK ${PASS} 件 / NG ${FAIL} 件 ==="
[ $FAIL -eq 0 ]
