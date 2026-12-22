#!/usr/bin/env bash
# step2 を2つに分けて確認するスクリプト（make check-step2a / check-step2b から呼び出す）
#
#   a: 演習4（継承，仮想関数），演習5（名前空間），演習6（名前空間名の省略）
#   b: 演習7（多重定義），演習8（テンプレート化）
#
# step2/problem の中身を，型の性質を調べる小さなコードと組み合わせてコンパイルし，
# 演習ごとに完了しているかを表示する。受講者が付けた名前空間の名前は自動で読み取る。

set -u

PART="${1:?usage: check_step2_parts.sh a|b}"
case "$PART" in a|b) ;; *) echo "usage: check_step2_parts.sh a|b"; exit 2 ;; esac
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SRC="$ROOT/step2/problem"
BUILD="$ROOT/build/check-step2$PART"
CXX="${CXX:-g++}"
CXXFLAGS="${CXXFLAGS:--std=c++11 -Wall -Wextra}"
mkdir -p "$BUILD"

PASS=0
FAIL=0
ok() { echo "  [OK] $1"; PASS=$((PASS+1)); }
ng() { echo "  [NG] $1"; FAIL=$((FAIL+1)); }
finish() {
  echo "=== step2$PART 結果: OK ${PASS} 件 / NG ${FAIL} 件 ==="
  [ $FAIL -eq 0 ]
  exit $?
}

echo "=== step2$PART チェック開始 ==="

if $CXX $CXXFLAGS -o "$BUILD/app" "$SRC"/*.cpp 2> "$BUILD/build.log"; then
  ok "コンパイル成功"
else
  ng "コンパイルエラー（詳細: build/check-step2$PART/build.log）"
  sed 's/^/    | /' "$BUILD/build.log" | head -15
  echo "  [--] 演習ごとの確認は，コンパイルが成功してから行います"
  finish
fi

# 受講者が付けた名前空間の名前（まだなければ空）
NS="$(sed -nE 's/^[[:space:]]*namespace[[:space:]]+([A-Za-z_][A-Za-z0-9_:]*).*/\1/p' "$SRC/binary_file.h" | head -1)"

# 標準入力のコードが，binary_file.h と組み合わせてコンパイルできるかを調べる
compiles() {
  {
    echo '#include <type_traits>'
    echo '#include "binary_file.h"'
    [ -n "$NS" ] && echo "using namespace $NS;"
    cat
  } > "$BUILD/probe.cpp"
  $CXX $CXXFLAGS -fsyntax-only -I"$SRC" "$BUILD/probe.cpp" 2> /dev/null
}

if [ "$PART" = "a" ]; then
  compiles <<< 'static_assert(std::is_convertible<binary_file*, binary_io*>::value, "");' \
    && ok "binary_file が binary_io を public 継承している（演習4-1）" \
    || ng "演習4-1未完了: binary_file が binary_io を public 継承していない"

  compiles <<< 'static_assert(std::is_abstract<binary_io>::value && !std::is_abstract<binary_file>::value, "");' \
    && ok "純粋仮想関数が binary_file で上書きされている（演習4-2，4-3）" \
    || ng "演習4-2，4-3未完了: 純粋仮想関数の上書きがそろっていない"

  ( cd "$BUILD" && ./app 2>&1 ) | tr -d '\r' > "$BUILD/output.txt"
  if grep -qE '^(seek|tell|read|write)' "$BUILD/output.txt" && ! grep -qE '^(read|written) size = ' "$BUILD/output.txt"; then
    ng "演習4-2未完了: 出力に関数名が混ざっている（verify に virtual が付いていない）"
  elif grep -qE '^is open\? Y$' "$BUILD/output.txt" && grep -qE '^written size = [0-9]+$' "$BUILD/output.txt" \
       && grep -qE '^same$' "$BUILD/output.txt"; then
    ok "実行結果が期待どおり（verify も binary_file 側が呼ばれている）"
  else
    ng "実行結果が期待と異なる（build/check-step2a/output.txt）"
  fi

  if [ -z "$NS" ]; then
    ng "演習5未完了: binary_file.h に名前空間がない"
    ng "演習6未確認: 演習5を先に行う"
  else
    ok "名前空間 $NS が定義されている（演習5）"
    if grep -qE '^[[:space:]]*using[[:space:]]' "$SRC/main.cpp" && ! grep -qE "^[^/]*${NS}::binary_file[[:space:]]+bf" "$SRC/main.cpp"; then
      ok "名前空間名を省略して binary_file を使っている（演習6）"
    else
      ng "演習6未完了: main.cpp で名前空間名を省略していない"
    fi
  fi
else
  # read と write の第一引数に渡せる型を数える
  COUNT=0
  LIST=""
  while IFS= read -r t; do
    if compiles <<< "std::size_t probe(binary_file& f, $t* r, const $t* w) { return f.read(r, 1) + f.write(w, 1); }"; then
      COUNT=$((COUNT+1))
      LIST="$LIST${LIST:+，}$t"
    fi
  done <<'TYPES'
unsigned char
char
signed char
short
unsigned short
int
unsigned int
long
unsigned long
long long
unsigned long long
float
double
TYPES
  [ $COUNT -ge 3 ] \
    && ok "read と write に渡せる型が3種類以上ある（演習7）" \
    || ng "演習7未完了: read と write の両方に渡せる型が ${COUNT} 種類（${LIST:-なし}）。3種類必要"

  # 受講者が個別に定義しているはずのない型を渡せれば，テンプレートになっている
  compiles <<< 'struct probe_t { int a; }; std::size_t probe(binary_file& f, probe_t* r, const probe_t* w) { return f.read(r, 1) + f.write(w, 1); }' \
    && ok "read と write がテンプレートになっている（演習8）" \
    || ng "演習8未完了: read と write がテンプレートになっていない"
fi

finish
