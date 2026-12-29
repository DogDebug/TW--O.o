# TW--O.o
software development internship

## 软件开发实习 · Qt Widgets

用 Qt Creator 打开根目录的 `CMakeLists.txt`，选择桌面 Qt 6 套件并配置项目。在左下角选择运行目标后按 **Ctrl+R**。

### 第一阶段 · 事件与自绘

| 作业 | 运行目标 | 练习内容 |
| --- | --- | --- |
| [点墨 · 涂鸦板](sketch/) | `Sketch` | 鼠标事件、自绘、信号槽、图片读写 |
| [星轨 · 记忆翻牌](memory/) | `StarPairs` | 状态管理、定时器、翻牌动画、分档纪录 |

![点墨运行截图](docs/sketch.png)

![星轨运行截图](docs/memory.png)

### 第二阶段 · Model/View、文件与网络

| 作业 | 运行目标 | 练习内容 |
| --- | --- | --- |
| [晴窗 · 城市天气](weather/) | `Skyline` | 异步网络、收藏筛选、JSON 缓存、自绘天气卡片 |
| [拾页 · Markdown 笔记](notes/) | `InkNotes` | 笔记搜索、语法高亮、预览、自动保存、JSON 导入导出 |

![晴窗运行截图](docs/weather.png)

![拾页运行截图](docs/notes.png)

### 第三阶段 · 多线程与 CMake

| 作业 | 运行目标 | 练习内容 |
| --- | --- | --- |
| [分形渲染器](fractal/) | `Fractal` | 后台渲染、滚轮缩放、拖动与换色 |
| [文件搜索器](finder/) | `FileFinder` | 后台递归扫描、批量更新表格、取消搜索 |

![分形渲染器](docs/fractal.png)
![文件搜索器](docs/finder.png)

### 命令行构建

需要 C++17、Qt 6.2 及以上版本（Widgets、Network、Concurrent、Test 和 SVG 图标插件）、CMake 和 Ninja。以下以 Ubuntu 上安装到个人目录的 Qt 6.12.1 为例。

```bash
export PATH="$HOME/Qt/Tools/CMake/bin:$HOME/Qt/Tools/Ninja:$PATH"
cmake -S . -B build -G Ninja -DCMAKE_PREFIX_PATH="$HOME/Qt/6.12.1/gcc_64"
cmake --build build --parallel 4
ctest --test-dir build --output-on-failure
./build/Sketch
./build/StarPairs
./build/Skyline
./build/InkNotes
./build/Fractal
./build/FileFinder
```

只编译应用时可以在配置命令末尾加 `-DBUILD_TESTING=OFF`。测试使用 Qt 的离屏平台，不需要桌面会话。
