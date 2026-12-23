# 拾账（Shizhang）

一款使用 **C++ / Qt Widgets** 开发的桌面端个人财务管理系统，界面模拟手机 App 的尺寸与交互形式（设计尺寸 390 × 844），作为 Qt 课程结课作业。

当前版本已接入 **SQLite 数据库**：账单、分类、预算都保存在项目根目录的 `shizhang.db` 中，重启后数据依然存在。SQLite 无需安装服务器、无需账号密码，首次运行自动建表并写入默认分类，账单从空开始，直接在「记账」页添加自己的收支即可。

## 界面预览

| 页面 | 说明 |
| --- | --- |
| 首页 | 欢迎语、本月收入/支出/结余、预算进度、最近五条账单、快捷记账 |
| 记账 | 收支切换、金额输入、分类选择、日期、备注、保存校验 |
| 账单 | 月份切换、收支/分类/关键词筛选、账单列表、右键查看/修改/删除 |
| 统计 | 月度概览、分类占比饼图、近半年收支趋势柱状图、消费排行 |
| 我的 | 个人信息、预算管理、分类管理、深色模式、软件介绍 |

## 技术栈

- 语言：C++17
- GUI：Qt 6 Widgets（不使用 Qt Quick / QML / WebView）
- 界面：纯代码布局 + QSS 主题（`resources/styles/main.qss`）
- 图表：Qt Charts（**可选**，未安装时统计页自动显示占位区域）
- 数据：SQLite（Qt SQL 模块，单文件数据库，随程序自动创建）
- 构建：CMake + Ninja（也支持 MinGW Makefiles / MSVC）
- 平台：Windows 10 / 11

## 目录结构

```text
Shizhang/
├── CMakeLists.txt
├── README.md
├── main.cpp
├── mainwindow/
│   ├── MainWindow.h
│   └── MainWindow.cpp            # 页面容器、底部导航、页面间信号转发
├── ui/
│   ├── NavBar.h / .cpp           # 底部导航栏
│   ├── Widgets.h / .cpp          # 通用卡片、分类徽标、账单行等复用控件
│   ├── HomePage.h / .cpp
│   ├── AddBillPage.h / .cpp
│   ├── BillPage.h / .cpp
│   ├── StatisticsPage.h / .cpp
│   └── SettingsPage.h / .cpp
├── models/
│   ├── Bill.h
│   ├── Category.h
│   ├── Budget.h
│   └── Statistics.h              # 统计用聚合结构（CategoryStat / TrendPoint / MonthlyStatistics）
├── database/
│   ├── DatabaseManager.h / .cpp  # SQLite 连接、建表与默认分类初始化
│   ├── BillDao.h / .cpp          # 账单增删改查
│   ├── CategoryDao.h / .cpp      # 分类查询
│   └── BudgetDao.h / .cpp        # 预算按月份读写
├── services/
│   ├── BillService.h / .cpp      # 记账业务：校验、查询、增删改
│   ├── BudgetService.h / .cpp    # 预算业务
│   └── StatisticsService.h / .cpp# 统计计算
├── resources/
│   ├── resources.qrc
│   ├── styles/main.qss
│   └── icons/nav_*.svg
└── docs/
    └── DEVELOPMENT.md            # 目录职责、公共接口、开发规范
```

## 编译运行

### 环境要求

- Qt 6.x（`Widgets`、`Sql` 必需，`Charts` 可选）
- CMake 3.16+
- C++17 编译器（MinGW 或 MSVC）

### 使用 Qt Creator

1. 用 Qt Creator 打开 `Shizhang/CMakeLists.txt`。
2. 选择带 Qt 6 的套件（如 `Desktop Qt 6.x MinGW 64-bit`）。
3. 构建并运行。

> **重要：构建目录请使用纯英文路径**（例如 `D:\workspace\shizhang_build`）。
> 在 Windows 下，若构建目录包含中文（例如 `D:\workspace\Qt课程作业\build`），Qt 的 `moc` 工具可能无法在该路径创建临时文件，导致构建失败。源码放在中文目录本身没有问题。

### 使用命令行（MinGW + Ninja）

```powershell
# 1. 配置（按自己的 Qt 安装路径修改 CMAKE_PREFIX_PATH）
cmake -S "Shizhang" -B "D:\workspace\shizhang_build" -G Ninja `
      -DCMAKE_BUILD_TYPE=Release `
      -DCMAKE_PREFIX_PATH="D:/Qt/6.8.2/mingw_64"

# 2. 编译
cmake --build "D:\workspace\shizhang_build"

# 3. 运行
D:\workspace\shizhang_build\bin\Shizhang.exe
```

需要运行在 Qt Creator 之外的电脑上时，可用 `windeployqt` 拷贝运行库：

```powershell
windeployqt D:\workspace\shizhang_build\bin\Shizhang.exe
```

### 关于 Qt Charts

`CMakeLists.txt` 使用 `find_package(Qt6 QUIET COMPONENTS Charts)` 探测 Qt Charts：

- 找到时：自动链接 `Qt6::Charts` 并定义 `SHIZHANG_HAS_CHARTS`，统计页绘制饼图与柱状图。
- 未找到时：项目仍可正常编译运行，统计页的图表位置显示虚线占位区域。

### 关于数据存储（SQLite）

- 数据库文件：项目根目录（与 `CMakeLists.txt` 同级的 `Shizhang` 文件夹）下的 `shizhang.db`，首次运行自动创建；所有构建配置共用这一份数据。
- 首次运行会自动建表（`categories` / `bills` / `budgets`）并写入 12 个默认分类，账单为空。
- 支持中文备注，所有 SQL 均使用 `prepare()` + `bindValue()` 参数化绑定。
- 想清空所有数据：关闭程序后删除 `shizhang.db` 即可，下次启动会重新初始化。
- 打包到其他电脑时，`windeployqt` 会自动带上 `sqldrivers/qsqlite.dll`，无需安装数据库服务。

## 当前阶段完成情况

已完成：

- 完整的项目目录与 CMake 配置
- 五个独立页面 + `QStackedWidget` 切换 + 底部导航
- 手机 App 风格的 QSS 主题与复用控件
- 统一数据模型（Bill / Category / Budget / Statistics）
- 业务层（BillService、BudgetService、StatisticsService）与 SQLite 数据访问层
- 账单、分类、预算持久化到 `shizhang.db`，重启后数据保留
- 从空账单开始，支持自行添加、筛选、删除账单
- 页面间通过信号槽通信的完整链路（保存 → 主窗口 → 三个页面刷新）
- 账单筛选、删除、预算修改等基础交互

尚未实现（不属于本阶段范围）：

- 用户注册 / 登录
- 完整统计口径
- 分类的新增 / 修改 / 删除界面
- 完整深色模式（当前仅保留切换入口）

## 相关文档

- [docs/DEVELOPMENT.md](docs/DEVELOPMENT.md)：目录分工、页面公共接口、信号槽约定与后续开发规范

## 团队协作约定（摘要）

1. 页面只通过信号与槽对外通信，不直接访问其他页面的控件。
2. 所有数据读取与修改集中在 `services/`，页面不自行保存业务数据。
3. SQL 只允许出现在 `database/` 目录，且统一使用参数化查询。
4. 业务校验与计算放在 `services/` 目录。
5. 公共数据结构统一放在 `models/` 目录，不得在页面中自行定义重复结构。
6. 全局样式统一写在 `resources/styles/main.qss`，颜色不要散落在各个页面里。
