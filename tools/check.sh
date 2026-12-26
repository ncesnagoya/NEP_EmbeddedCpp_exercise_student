#!/usr/bin/env bash
# 演習の自動チェックスクリプト
#
# 使い方: bash tools/check.sh step1   または   bash tools/check.sh step2
# （通常は make check-step1 / make check-step2 から呼び出す）
#         bash tools/check.sh all ... prep，step1，step2，step3 を続けて確認する（make check）
#
# チェック内容:
#   prep:（前提知識のミニ演習）
#     [1] prep/problem がコンパイルできる（C言語）
#     [2] 実行結果が期待出力（予習教材.md）と一致する
#   step1:
#     [1] step1/problem がコンパイルできる（演習1, 2）
#     [2] 実行結果が期待出力（４演習.pdf p.26 演習2,3）と一致する
#     [3] コピーコンストラクタ，コピー代入演算子，stream_ が private になっている（演習3）
#   step2:
#     [1] step2/problem がコンパイルできる（演習4〜8）
#     [2] 実行結果の要点が期待出力（４演習.pdf p.36）と一致する
#         ※演習7で data と buffer の型を変更すると written size と read size は変わるため，
#           型に依存しない行のみ確認する
#     [3] binary_file が名前空間の中に定義されている（演習5）
#   step2a（演習4〜6） / step2b（演習7，8）:
#     内容は tools/check_step2_parts.sh を参照
#   step3:（モダンC++オプション演習）
#     [1] step3-modern/problem がコンパイルできる（演習M-1, M-2）
#     [2] 実行結果が期待出力と一致する
#     [3] コピーコンストラクタとコピー代入演算子に = delete が書かれている（演習M-1）
#   watch-node / watch-node-answer:（Zoom講義の演習）
#     内容は tools/check_watch_node.sh を参照
#
# prep，step1，step2，step3 は，環境変数 CHECK_DIR で確認するフォルダを選べる
#   CHECK_DIR=problem ... 受講者が編集するフォルダ（省略時）
#   CHECK_DIR=answer  ... 模範解答（講師用マスターのCIで使う）

set -u

STEP="${1:?usage: check.sh all|prep|step1|step2|step2a|step2b|step3|watch-node|watch-node-answer}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"

# --- まとめて確認する場合と，別スクリプトで確認する演習 -------------------
case "$STEP" in
  all) # 途中にNGがあっても最後まで確認し，1つでもNGがあれば失敗として終わる
    STATUS=0
    for s in prep step1 step2 step3; do
      bash "$ROOT/tools/check.sh" "$s" || STATUS=1
    done
    exit $STATUS ;;
  watch-node)        exec bash "$ROOT/tools/check_watch_node.sh" start ;;
  watch-node-answer) exec bash "$ROOT/tools/check_watch_node.sh" answer ;;
  step2a) exec bash "$ROOT/tools/check_step2_parts.sh" a ;;
  step2b) exec bash "$ROOT/tools/check_step2_parts.sh" b ;;
esac

CHECK_DIR="${CHECK_DIR:-problem}"

PASS=0
FAIL=0
ok()  { echo "  [OK] $1"; PASS=$((PASS+1)); }
ng()  { echo "  [NG] $1"; FAIL=$((FAIL+1)); }

# --- prep（C言語のミニ演習）は専用処理 -----------------------------------
if [ "$STEP" = "prep" ]; then
  SRC="$ROOT/prep/$CHECK_DIR"
  BUILD="$ROOT/build/check-prep"
  TOOLS="$ROOT/tools"
  CC="${CC:-cc}"
  CFLAGS="${CFLAGS:--Wall -Wextra}"
  mkdir -p "$BUILD"
  echo "=== prep チェック開始（prep/${CHECK_DIR}） ==="
  if $CC $CFLAGS -o "$BUILD/byte_store" "$SRC"/*.c 2> "$BUILD/build.log"; then
    ok "コンパイル成功"
    ( cd "$BUILD" && ./byte_store > output.txt 2>&1 )
    if [ $? -ne 0 ]; then
      ng "実行時エラー"
    elif diff -u --strip-trailing-cr "$TOOLS/expected_prep.txt" "$BUILD/output.txt" > "$BUILD/output.diff"; then
      ok "出力が期待値と一致（予習教材.md の期待出力）"
    else
      ng "出力が期待値と異なる"
      sed 's/^/    | /' "$BUILD/output.diff"
    fi
  else
    ng "コンパイルエラー（詳細: build/check-prep/build.log）"
    sed 's/^/    | /' "$BUILD/build.log" | head -15
  fi
  echo "=== prep 結果: OK ${PASS} 件 / NG ${FAIL} 件 ==="
  [ $FAIL -eq 0 ]
  exit $?
fi

if [ "$STEP" = "step3" ]; then
  SRC="$ROOT/step3-modern/$CHECK_DIR"
else
  SRC="$ROOT/$STEP/$CHECK_DIR"
fi
BUILD="$ROOT/build/check-$STEP"
TOOLS="$ROOT/tools"
CXX="${CXX:-g++}"
CXXFLAGS="${CXXFLAGS:--std=c++11 -Wall -Wextra}"

mkdir -p "$BUILD"
echo "=== ${STEP} チェック開始（${SRC#"$ROOT"/}） ==="

# --- [1] ビルド ---------------------------------------------------------
if $CXX $CXXFLAGS -o "$BUILD/app" "$SRC"/*.cpp 2> "$BUILD/build.log"; then
  ok "コンパイル成功"
  BUILD_OK=1
else
  ng "コンパイルエラー（詳細: build/check-$STEP/build.log）"
  sed 's/^/    | /' "$BUILD/build.log" | head -15
  BUILD_OK=0
fi

# --- [2] 実行と出力チェック ---------------------------------------------
if [ "$BUILD_OK" = "1" ]; then
  ( cd "$BUILD" && ./app > output.txt 2>&1 )
  RET=$?
  # Windowsでは改行がCRLFになるため，比較の前にLFにそろえる
  tr -d '\r' < "$BUILD/output.txt" > "$BUILD/output.lf" && mv "$BUILD/output.lf" "$BUILD/output.txt"
  if [ $RET -ne 0 ]; then
    ng "実行時エラー（終了コード $RET）"
  elif [ "$STEP" = "step1" ]; then
    if diff -u --strip-trailing-cr "$TOOLS/expected_step1.txt" "$BUILD/output.txt" > "$BUILD/output.diff"; then
      ok "出力が期待値と一致（４演習.pdf p.26）"
    else
      ng "出力が期待値と異なる"
      sed 's/^/    | /' "$BUILD/output.diff"
    fi
  elif [ "$STEP" = "step3" ]; then
    OUT="$BUILD/output.txt"
    head -1 "$OUT" | grep -q "^is open? Y$" \
      && ok "ファイルを開けている（is open? Y）" \
      || ng "1行目が 'is open? Y' でない"
    grep -q "^same$" "$OUT" \
      && ok "書き込みデータと読み込みデータが一致（same）" \
      || ng "'same' が出力されていない"
    grep -q "^after move: moved=Y bf=N$" "$OUT" \
      && ok "ムーブで所有権が移動している（演習M-2 / RAII）" \
      || ng "move の確認行が期待と異なる"
  else
    # step2: 演習7でdataとbufferの型を変えるとwritten sizeとread sizeは変わるため要点のみ確認
    OUT="$BUILD/output.txt"
    head -1 "$OUT" | grep -q "^is open? Y$" \
      && ok "ファイルを開けている（is open? Y）" \
      || ng "1行目が 'is open? Y' でない"
    # read size は 256 × bufferの要素の大きさ（型を変えなければ256）
    RSIZE="$(sed -nE 's/^read size = ([1-9][0-9]{0,8})$/\1/p' "$OUT" | head -1)"
    [ -n "$RSIZE" ] && [ $((RSIZE % 256)) -eq 0 ] \
      && ok "読み込みサイズが正しい（read size = ${RSIZE}）" \
      || ng "read size が256の倍数でない（256 × bufferの要素の大きさになる）"
    tail -1 "$OUT" | grep -q "^same$" \
      && ok "書き込みデータと読み込みデータが一致（same）" \
      || ng "最終行が 'same' でない"
  fi
fi

# --- [3] コンパイルエラーになるべきコードの確認 -------------------------
# （本体がコンパイルできない間は判定できないためスキップ）
probe_compiles() { $CXX $CXXFLAGS -fsyntax-only -I"$SRC" "$TOOLS/$1" 2> /dev/null; }

if [ "$BUILD_OK" != "1" ]; then
  echo "  [--] アクセス制御/名前空間/=deleteの確認はコンパイル成功後に行います"
elif [ "$STEP" = "step1" ]; then
  EX3=1
  probe_compiles probe_copy_step1.cpp   && { EX3=0; ng "演習3未完了: コピーコンストラクタが private になっていない"; }
  probe_compiles probe_assign_step1.cpp && { EX3=0; ng "演習3未完了: コピー代入演算子が private になっていない"; }
  probe_compiles probe_stream_step1.cpp && { EX3=0; ng "演習3未完了: stream_ が private になっていない"; }
  [ $EX3 -eq 1 ] && ok "アクセス制御が機能している（演習3: コピーの禁止，stream_ の非公開）"
elif [ "$STEP" = "step3" ]; then
  # ムーブを宣言したクラスは = delete を書かなくてもコピーできないため，宣言の有無を文字で調べる
  # （コメントを除き，空白と改行を取り除いてから照合する）
  DECL="$(sed 's://.*$::' "$SRC/binary_file.h" | tr -d ' \t\r\n')"
  ARG='\((constbinary_file|binary_fileconst)&[A-Za-z0-9_]*\)=delete;'
  M1=1
  grep -qE "binary_file$ARG" <<< "$DECL" || { M1=0; ng "演習M-1未完了: コピーコンストラクタに = delete が書かれていない"; }
  grep -qE "operator=$ARG"   <<< "$DECL" || { M1=0; ng "演習M-1未完了: コピー代入演算子に = delete が書かれていない"; }
  [ $M1 -eq 1 ] && ok "コピーが = delete で禁止されている（演習M-1）"
else
  if probe_compiles probe_namespace_step2.cpp; then
    ng "演習5未完了: binary_file が名前空間の中に定義されていない"
  else
    ok "名前空間が定義されている（演習5）"
  fi
fi

# --- 結果 ----------------------------------------------------------------
echo "=== ${STEP} 結果: OK ${PASS} 件 / NG ${FAIL} 件 ==="
[ $FAIL -eq 0 ]
