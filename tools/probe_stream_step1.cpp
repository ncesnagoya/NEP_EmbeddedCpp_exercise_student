// 演習3（アクセス制御）の確認用コード
// メンバー変数 stream_が private になっていれば，このファイルは
// コンパイルエラーになる（= 演習3が完了している）
#include "binary_file.h"

void probe()
{
  binary_file bf("probe", false);
  bf.stream_ = nullptr; // 演習3完了後はコンパイルエラーになるべき
}
