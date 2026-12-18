# 最低版本要求：3.21 起才有要用的生成器特性
cmake_minimum_required(VERSION 3.21)

# 只用 C++，不启用 C 编译器——少一个编译器检查，配置更快
project(SortingVisualizer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# 17：用 C++17（std::optional、std::string_view 都在里面）；
# REQUIRED ON：编译器不支持 17 就直接报错，而不是悄悄降级；
# EXTENSIONS OFF：禁止 gcc 那类扩展，保证代码是标准 C++。

if(MSVC)
    add_compile_options(/utf-8 /W4)
    add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN)
endif()
# /utf-8：告诉编译器源码是 UTF-8。不加它，源码里的中文会被按 GBK 解释，可能报 C4819 或显示乱码；
# /W4：警告等级调到最高，早点发现自己写的问题；
# NOMINMAX：windows.h 会定义 max/min 宏，和 std::max 打架，这里把它们关掉；
# WIN32_LEAN_AND_MEAN：减小 windows.h 的体积。
# 顺序很重要：这几行要写在 add_library 之前，否则不生效。

# 把实际源文件嵌入播放器，保持源文件行号，发布时无需携带源码。
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS src/Algorithms.cpp)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/Algorithms.cpp" ALGORITHM_SOURCE)
configure_file(src/AlgorithmSource.h.in generated/AlgorithmSource.h @ONLY)

add_library(sorting_core STATIC
    src/DataFactory.cpp
    src/Benchmark.cpp
    src/Experiment.cpp
    src/Types.cpp
    src/Ops.cpp
    src/Algorithms.cpp
    src/Catalog.cpp
    src/Verifier.cpp
    src/Runner.cpp
    src/App.cpp
    src/Console.cpp
    src/Player.cpp
)
target_include_directories(sorting_core PUBLIC include PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
# add_library(名字 STATIC 源文件...)：把列出的 .cpp 编成一个 .lib；
# 现在只有 src/App.cpp，以后每加一个实现文件就往这里补一行（src/Types.cpp、src/Verifier.cpp……）；
# PUBLIC include：凡是链接 sorting_core 的目标，自动获得 include/ 这个头文件搜索路径，不用各写一遍；
# 为什么不直接把 .cpp 分别塞进两个 exe？那样同样的代码编两遍，还容易两边不一致。

add_executable(sorting_app src/main.cpp)
target_link_libraries(sorting_app PRIVATE sorting_core)

add_executable(sorting_tests tests/test_main.cpp tests/TestSuite.cpp)
target_include_directories(sorting_tests PRIVATE tests)
target_link_libraries(sorting_tests PRIVATE sorting_core)
# 每个 add_executable 里只能有一个 main：sorting_app 的 main 在 src/main.cpp，sorting_tests 的 main 在 tests/test_main.cpp；
# PRIVATE 表示“这个依赖只给自己用，不传染给链接自己的目标”；
# target_include_directories(sorting_tests PRIVATE tests)：让测试代码能 #include "TestSuite.h"。漏了这行就会报“找不到 TestSuite.h”。

enable_testing()
add_test(NAME sorting_cases COMMAND sorting_tests)
# enable_testing()：打开本目录的测试功能，没有它 ctest 找不到任何测试；
# add_test：给测试起个名字（sorting_cases），命令就是 sorting_tests 这个目标——CMake 会自动换成 Debug/sorting_tests.exe 的路径；
# CTest 只看这个进程的退出码：0 通过，非 0 失败。这就是为什么 runAll 必须返回 0/1。
