# 最低版本要求：3.21 起才有要用的生成器特性
cmake_minimum_required(VERSION 3.21)  # 限定可接受的最低 CMake 版本

# 只用 C++，不启用 C 编译器——少一个编译器检查，配置更快
project(SortingVisualizer LANGUAGES CXX)  # 声明工程名并启用 C++ 编译器

set(CMAKE_CXX_STANDARD 17)  # 所有目标使用 C++17
set(CMAKE_CXX_STANDARD_REQUIRED ON)  # 不允许降级到较旧标准
set(CMAKE_CXX_EXTENSIONS OFF)  # 关闭编译器专有语言扩展
# 17：用 C++17（std::optional、std::string_view 都在里面）；
# REQUIRED ON：编译器不支持 17 就直接报错，而不是悄悄降级；
# EXTENSIONS OFF：禁止 gcc 那类扩展，保证代码是标准 C++。

if(MSVC)  # 仅对微软编译器应用以下配置
    add_compile_options(/utf-8 /W4)  # 使用 UTF-8 并打开第四级警告
    add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN)  # 避免 Windows 宏干扰标准库并精简系统头文件
endif()  # 结束微软编译器专用配置
# /utf-8：告诉编译器源码是 UTF-8。不加它，源码里的中文会被按 GBK 解释，可能报 C4819 或显示乱码；
# /W4：警告等级调到最高，早点发现自己写的问题；
# NOMINMAX：windows.h 会定义 max/min 宏，和 std::max 打架，这里把它们关掉；
# WIN32_LEAN_AND_MEAN：减小 windows.h 的体积。
# 顺序很重要：这几行要写在 add_library 之前，否则不生效。

# 把实际源文件嵌入播放器，保持源文件行号，发布时无需携带源码。
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS src/Algorithms.cpp)  # 算法实现变化时触发重新配置以同步界面源码
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/src/Algorithms.cpp" ALGORITHM_SOURCE)  # 读入整个算法源文件，保留物理行号
configure_file(src/AlgorithmSource.h.in generated/AlgorithmSource.h @ONLY)  # 将模板中用 @ 包围的变量替换成源码

add_library(sorting_core STATIC  # 将下面的实现文件编译成共用静态库
    src/DataFactory.cpp  # 生成测试样本
    src/Benchmark.cpp  # 计时、任务调度与排名
    src/Experiment.cpp  # 参数选择和对比页面
    src/Types.cpp  # 定义动作接口的析构函数
    src/Ops.cpp  # 操作统计和帧通知
    src/Algorithms.cpp  # 具体排序实现
    src/Catalog.cpp  # 算法信息与源码索引
    src/Verifier.cpp  # 排序结果校验
    src/Runner.cpp  # 动画演示流程
    src/App.cpp  # 主控和算法选择页
    src/Menu.cpp  # 菜单排版及点击判断
    src/Console.cpp  # Windows 控制台绘制和输入
    src/Player.cpp  # 动画控制和帧等待
)  # 结束静态库源文件列表
target_include_directories(sorting_core PUBLIC include PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")  # 公开项目头文件目录，生成的源码头文件只供库内部使用
# add_library(名字 STATIC 源文件...)：把列出的 .cpp 编成一个 .lib；
# PUBLIC include：凡是链接 sorting_core 的目标，自动获得 include/ 这个头文件搜索路径，不用各写一遍；
# 为什么不直接把 .cpp 分别塞进两个 exe？那样同样的代码编两遍，还容易两边不一致。

add_executable(sorting_app src/main.cpp)  # 用主程序入口生成演示程序
target_link_libraries(sorting_app PRIVATE sorting_core)  # 把演示程序链接到公共实现

add_executable(sorting_tests tests/test_main.cpp tests/TestSuite.cpp)  # 用独立入口和测试用例生成测试程序
target_include_directories(sorting_tests PRIVATE tests)  # 仅给测试目标添加测试头文件目录
target_link_libraries(sorting_tests PRIVATE sorting_core)  # 测试与演示共用同一份核心实现
# 每个 add_executable 里只能有一个 main：sorting_app 的 main 在 src/main.cpp，sorting_tests 的 main 在 tests/test_main.cpp；
# PRIVATE 表示“这个依赖只给自己用，不传染给链接自己的目标”；
# target_include_directories(sorting_tests PRIVATE tests)：让测试代码能 #include "TestSuite.h"。漏了这行就会报“找不到 TestSuite.h”。

enable_testing()  # 启用 CTest 测试注册
add_test(NAME sorting_cases COMMAND sorting_tests)  # 让 CTest 运行测试程序并检查退出状态
# enable_testing()：打开本目录的测试功能，没有它 ctest 找不到任何测试；
# add_test：给测试起个名字（sorting_cases），命令就是 sorting_tests 这个目标——CMake 会自动换成 Debug/sorting_tests.exe 的路径；
# CTest 只看这个进程的退出码：0 通过，非 0 失败。这就是为什么 runAll 必须返回 0/1。
