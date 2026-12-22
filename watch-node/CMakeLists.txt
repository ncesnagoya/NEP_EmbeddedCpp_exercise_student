cmake_minimum_required(VERSION 3.16)
project(watch_node LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# 組込み開発を想定し，例外とRTTIを無効にする
add_compile_options(-Wall -Wextra -fno-exceptions -fno-rtti)

# 仮想ハードウェア（受講者は変更しない）
add_library(hw STATIC sim/hw.cpp)
target_include_directories(hw PUBLIC sim)

# 段階ごとに，初期コード（start）と模範解答（answer）を別の実行ファイルにする
# extraは発展課題。受講者への配布物にはanswerがないので，あるものだけをビルドする
foreach(step step1 step2 step3 step4 extra)
  foreach(kind start answer)
    set(dir steps/${step}/${kind})
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${dir}/main.cpp)
      add_executable(${step}_${kind} ${dir}/main.cpp)
      target_include_directories(${step}_${kind} PRIVATE ${dir})
      target_link_libraries(${step}_${kind} PRIVATE hw)
    endif()
  endforeach()
endforeach()

# 段階2の実演：割込みが処理の途中に入ったときの競合
# 段階2の模範解答と同じboard.hppとirq_guard.hppを，段階3の初期コードから使う
foreach(guarded 0 1)
  if(guarded)
    set(target step2_race_guarded)
  else()
    set(target step2_race_unguarded)
  endif()
  add_executable(${target} steps/step2/race/main.cpp)
  target_compile_definitions(${target} PRIVATE RACE_GUARDED=${guarded})
  target_include_directories(${target} PRIVATE steps/step3/start)
  target_link_libraries(${target} PRIVATE hw)
endforeach()
