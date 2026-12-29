# Windows 控制台 API 清单

## 标准输入与输出

- `HANDLE` — 资源句柄类型
- `GetStdHandle` — 获取指定的标准句柄
- `STD_INPUT_HANDLE` — 标准输入句柄标识
- `STD_OUTPUT_HANDLE` — 标准输出句柄标识
- `input` — 保存标准输入句柄的变量
- `out` — 保存标准输出句柄的变量

## 编码

- `CP_UTF8` — UTF-8 代码页（65001）
- `GetConsoleCP` — 获取输入代码页
- `GetConsoleOutputCP` — 获取输出代码页
- `SetConsoleCP` — 设置输入代码页
- `SetConsoleOutputCP` — 设置输出代码页
- `WideCharToMultiByte` — 将宽字符串转换为 UTF-8 字节

## 控制台模式

- `GetConsoleMode` — 读取输入或输出模式
- `SetConsoleMode` — 设置输入或输出模式
- `ENABLE_PROCESSED_OUTPUT` — 处理回车、换行等控制字符
- `ENABLE_VIRTUAL_TERMINAL_PROCESSING` — 解析颜色、清屏等终端控制序列
- `ENABLE_EXTENDED_FLAGS` — 允许修改快速编辑等扩展设置
- `ENABLE_MOUSE_INPUT` — 接收鼠标事件
- `ENABLE_WINDOW_INPUT` — 接收缓冲区大小变化事件
- `ENABLE_QUICK_EDIT_MODE` — 快速编辑模式，项目中关闭

## 窗口、光标与绘制

- `GetConsoleScreenBufferInfo` — 获取窗口边界和文字属性
- `GetConsoleCursorInfo` — 获取光标信息
- `SetConsoleCursorInfo` — 设置光标可见性等属性
- `SetConsoleCursorPosition` — 移动光标
- `WriteConsoleW` — 向控制台写入宽字符
- `FillConsoleOutputCharacterW` — 用空格填充指定区域
- `FillConsoleOutputAttribute` — 填充文字和背景属性

## 输入事件

- `ReadConsoleInputW` — 读取并移除事件，队列为空时等待
- `PeekConsoleInputW` — 查看事件，队列为空时立即返回
- `WINDOW_BUFFER_SIZE_EVENT` — 缓冲区大小变化事件
- `MOUSE_EVENT` — 鼠标事件
- `FROM_LEFT_1ST_BUTTON_PRESSED` — 鼠标左键按下状态
- `MOUSE_MOVED` — 鼠标移动
- `DOUBLE_CLICK` — 鼠标双击

## 数据类型与布尔常量

- `DWORD` — 32 位无符号整数
- `SHORT` — 16 位有符号整数
- `BOOL` — Windows 布尔类型
- `TRUE` — 真（1）
- `FALSE` — 假（0）

## 结构体与字段

- `COORD` — 字符格坐标
- `X`、`Y` — 列坐标、行坐标
- `CONSOLE_CURSOR_INFO` — 光标信息
- `ci.bVisible` — 光标是否可见
- `CONSOLE_SCREEN_BUFFER_INFO` — 屏幕缓冲区信息
- `csbi.wAttributes` — 当前文字和背景属性
- `SMALL_RECT` — 矩形边界
- `csbi.srWindow`、`info.srWindow` — 可见窗口范围
- `Left`、`Top`、`Right`、`Bottom` — 左、上、右、下边界
- `INPUT_RECORD` — 一条输入事件记录
- `event.EventType` — 事件类型
- `event.Event.MouseEvent` — 鼠标事件数据
- `MOUSE_EVENT_RECORD` — 鼠标事件记录类型
- `m.dwButtonState` — 鼠标按键状态
- `m.dwEventFlags` — 鼠标动作标志
- `m.dwMousePosition.X`、`m.dwMousePosition.Y` — 鼠标所在列、行

## 项目局部变量

- `mode` — 控制台模式
- `ci` — 光标信息
- `csbi`、`info` — 屏幕缓冲区信息
- `event` — 输入事件记录
- `m`、`mouse` — 鼠标事件引用
- `count` — 查看或读取的事件数
- `origin` — 可见窗口左上角
- `row` — 每行填充起点
- `y` — 当前行坐标
- `cols` — 每行填充的列数
- `filled` — 实际填充的字符格数
- `written` — 实际写入的宽字符数
- `need` — 转换为 UTF-8 所需的字节数

## 项目成员变量

- `oldInput_` — 原输入代码页
- `oldOutput_` — 原输出代码页
- `outputMode_` — 原输出模式
- `original_` — 原输入模式
- `changed_` — 输入模式是否修改成功
- `color_` — 终端控制序列是否启用成功
- `cursorVisible_` — 光标原先是否可见
- `draggingSpeed_` — 是否正在拖动倍速滑块

## 编译配置宏

- `NOMINMAX` — 禁用 Windows 的 min 和 max 宏
- `WIN32_LEAN_AND_MEAN` — 减少 windows.h 引入的头文件
