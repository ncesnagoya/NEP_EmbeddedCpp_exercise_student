# VS CodeのCMake Toolsから，すべての演習を選んで実行するための設定
# ターミナルで make を使う場合は，このファイルは使わない
cmake_minimum_required(VERSION 3.16)
project(embedded_cpp_exercise LANGUAGES C CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# e-Learningの演習（コンパイルオプションはMakefileと同じ）
# 未解答の演習はコンパイルエラーになるので，全体のビルドには含めない
add_executable(prep EXCLUDE_FROM_ALL prep/problem/byte_store.c)
target_compile_options(prep PRIVATE -Wall -Wextra)

function(add_elearning name dir)
  file(GLOB sources CONFIGURE_DEPENDS ${dir}/*.cpp)
  add_executable(${name} EXCLUDE_FROM_ALL ${sources})
  target_compile_options(${name} PRIVATE -Wall -Wextra)
  set_target_properties(${name} PROPERTIES
    CXX_STANDARD 11 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
endfunction()

add_elearning(elearning_step1 step1/problem)
add_elearning(elearning_step2 step2/problem)
add_elearning(elearning_step3 step3-modern/problem)

# Zoom講義の演習（step1_start など）
add_subdirectory(watch-node)
