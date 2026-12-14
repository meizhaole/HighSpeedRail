# 高铁票务管理系统

三人合作的数据结构与算法课程设计。使用 C11、CMake、终端菜单和 UTF-8 文本文件。车次和订单由手写单链表管理，候补使用链式队列。系统计划支持经停站查询、两种排序、区间售票、订单查询与退票，以及退票后的候补转单。

当前版本已提供公共头文件、空容器、可运行的菜单、模拟接口、测试数据和协作资料。业务函数仍返回 `HSR_NOT_IMPLEMENTED`。测试通过表示骨架可运行，业务用例需要由各成员实现并补测。

**第一次打开项目**，读完本页后，打开下方分工表里自己那份开发文档。开发时用 `src/` 中对应的模块，实现后用 `tests/` 中对应的测试验证。

## 目录

```text
HighSpeedRail/
├── CMakeLists.txt
├── include/common.h
├── src/
│   ├── main.c
│   ├── train/                   车次、经停站、区间库存
│   ├── order/                   订单、订票、退票
│   ├── waitlist/                候补队列、自动转单
│   └── ui/                      终端菜单和系统编排
├── data/trains.txt              四趟虚构车次
├── tests/
│   ├── test_train.c
│   ├── test_order.c
│   ├── test_waitlist.c
│   ├── smoke.cmake              正式入口冒烟测试
│   └── mocks/                   A、B 依赖替身
└── docs/
    ├── interface.md
    ├── collaboration/          三份独立开发文档
    └── reports/                三份实验报告模板
```

## 编译、运行和测试

从项目根目录操作。使用 CMake 3.21 或更新版本。

**macOS** 使用 Xcode Command Line Tools 提供的 C 编译器。若系统找不到 `cmake`，使用本机已安装的 CMake 可执行文件，或将其目录加入 PATH。

```bash
cmake -S . -B build
cmake --build build --parallel
ctest --test-dir build -R '^smoke$' --output-on-failure
./build/high_speed_rail
```

**Windows** 使用 Visual Studio 2022 或 Build Tools 的 C++ 桌面开发工具。在 PowerShell 中运行以下命令。生成器和 UTF-8 编译选项见 [CMake 的 VS 2022 说明](https://cmake.org/cmake/help/v3.28/generator/Visual%20Studio%2017%202022.html) 和 [MSVC UTF-8 说明](https://learn.microsoft.com/en-gb/cpp/build/reference/utf-8-set-source-and-executable-character-sets-to-utf-8?view=msvc-170)。

```powershell
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Debug
ctest --test-dir build -C Debug -R '^smoke$' --output-on-failure
chcp 65001
.\build\Debug\high_speed_rail.exe
```

首次手动运行会在 `data/` 创建 `orders.txt` 和 `waitlist.txt`，再次启动会沿用已有文件。运行数据与事务临时文件已加入 Git 忽略规则。

**全组共用的冒烟测试。** 默认配置只注册一项 `smoke`。每次合并后运行上面的 CTest 命令，使用 `tests/smoke.cmake` 检查正式程序能启动、读取菜单输入、正常退出，以及运行文件能初始化和恢复。测试数据写在 `build/test-work/smoke/`。业务接通后，由 C 在联调时把“业务功能未实现”的检查替换成一条真实查询及其预期车次。

**成员提交前自测。** 在配置命令后加 `-DBUILD_TESTING=ON -DHSR_BUILD_MEMBER_TESTS=ON`，再按各自开发文档构建并运行对应目标。三个独立测试各用自己的工作目录。只想构建程序时，可以在配置命令后加 `-DBUILD_TESTING=OFF`。

| CMake / CTest 目标 | 实现 | 模拟依赖 |
| --- | --- | --- |
| `high_speed_rail` | A、B、C 及入口 | 无 |
| `test_train` | A | 无 |
| `test_order` | B | 模拟 A |
| `test_waitlist` | C 的候补和菜单 | 模拟 A、B |
| `smoke`（CTest，共用） | 正式程序，多次启动 | 无 |

## 分工

| 成员 | 负责 | 开发文档 | 报告模板 |
| --- | --- | --- | --- |
| A | 车次单链表、文件读取、查票排序和区间库存 | [A 车票信息系统](docs/collaboration/A_车票信息系统.md) | [A 模块报告](docs/reports/A模块报告.md) |
| B | 订单单链表、订票退票、查询、持久化和启动回放 | [B 订单管理系统](docs/collaboration/B_订单管理系统.md) | [B 模块报告](docs/reports/B模块报告.md) |
| C | 候补链式队列、自动转单、持久化、终端交互和联调 | [C 候补与交互系统](docs/collaboration/C_候补与交互系统.md) | [C 模块报告](docs/reports/C模块报告.md) |

接口与数据格式统一查阅 [公共接口规范](docs/interface.md)。成员实现功能时，将各自测试中的占位期望逐项替换为业务断言。合并前确认同日时刻、严格全局 FIFO、手机号退票选定单笔订单，以及重启回放与候补来源去重规则。三份报告材料汇总为一份带程序附录的课设 PDF，正文不少于 1500 字。

## 共享样例

以下为成员实现后应验证的行为。默认运行数据从空订单和空候补开始。

| 场景 | 操作和期望 |
| --- | --- |
| 公共站点和两种排序 | 云桥→海汀查 2 张。按出发时间为 HX101、HX202，按运行时长为 HX202、HX101 |
| 正反向 | HX101 可查云桥→星湾。反查星湾→云桥只能匹配反向行驶的 HX404 |
| 余票与区间重叠 | HX101 云桥→星湾初始 2 张。订完青岚→星湾的 2 张后，云桥→星湾余票为 0，星湾→海汀仍为 4 张 |
| 退票与候补 | HX101 青岚→星湾先分别订两单各 1 张，再为另两位乘客候补 2 张和 1 张。退第一单后两条保留；退第二单后队首成单，下一条继续等待 |
| 重启 | 保留已退和新成单的记录，重新启动。按有效订单恢复库存，订单和候补号延续 |
