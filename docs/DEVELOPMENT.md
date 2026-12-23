# 开发指南（DEVELOPMENT）

本文档面向小组四位成员，说明「拾账」的分层结构、各目录职责、公共接口以及后续开发时应遵守的约定。

项目使用 **SQLite** 保存数据：数据库是项目根目录下的单个 `shizhang.db` 文件，随程序自动创建，组员无需安装或配置任何数据库服务器。

## 1. 分层结构

```text
┌──────────────────────────────────────────────┐
│ UI 层        ui/*.cpp  五个页面 + 复用控件    │
│              只负责展示、交互、发出信号        │
├──────────────────────────────────────────────┤
│ 协调层       mainwindow/MainWindow            │
│              页面容器、导航、信号转发与刷新    │
├──────────────────────────────────────────────┤
│ 业务层       services/BillService             │
│              services/BudgetService           │
│              services/StatisticsService       │
│              校验、计算、查询                  │
├──────────────────────────────────────────────┤
│ 数据访问层   database/BillDao、CategoryDao     │
│              database/BudgetDao               │
│              唯一允许编写 SQL 的地方            │
├──────────────────────────────────────────────┤
│ 连接管理     database/DatabaseManager          │
│              SQLite 连接、建表、默认分类        │
├──────────────────────────────────────────────┤
│ 数据模型     models/*.h                       │
│              Bill / Category / Budget / 统计   │
└──────────────────────────────────────────────┘
```

调用方向严格自上而下：**UI → MainWindow → Service → DAO → SQLite**。
UI 不直接访问数据，Service 不引用任何 UI 类型。

## 2. 目录职责

| 目录 | 职责 | 允许做的事 | 禁止做的事 |
| --- | --- | --- | --- |
| `mainwindow/` | 应用外壳、页面切换、信号转发 | 创建页面、连接页面信号、调用 Service 取数、调用页面 setter 回填 | 编写具体页面布局 |
| `ui/` | 页面与复用控件 | 布局、QSS 属性设置、输入校验提示、发出自定义信号 | 直接访问其他页面的控件、自行保存业务数据集合 |
| `models/` | 全局数据结构 | 纯 C++ 结构体、枚举、轻量辅助函数 | 依赖 Qt Widgets |
| `database/` | 数据库连接与 SQL | 打开 SQLite、建表、参数化增删改查 | 业务校验、界面提示 |
| `services/` | 业务逻辑 | 数据校验、统计计算、调用 DAO | 引用 UI 类型、直接写 SQL |
| `resources/` | QSS 与图标 | 主题颜色、控件样式、SVG 图标 | 页面布局逻辑 |

## 3. 启动流程

`main.cpp`：

1. 创建 `QApplication`，设置字体（Microsoft YaHei UI）。
2. 调用 `DatabaseManager::instance().open()`：打开 `shizhang.db`，首次运行自动建表并写入默认分类；失败时弹窗提示并退出。
3. 加载 `:/styles/main.qss` 作为全局样式。
4. 创建 `MainWindow`，按 390 × 844 设计尺寸居中显示（超出屏幕时自动裁剪）。
5. `MainWindow` 构造时创建五个页面并放入 `QStackedWidget`，然后调用 `loadInitialData()` 从数据库读取数据填充页面。

## 4. 主窗口与页面的协作方式

`MainWindow` 是唯一持有 `BillService`、`BudgetService`、`StatisticsService`、`Budget` 的对象：

- 页面**只发出信号**，不处理数据。
- `MainWindow` 收到信号后调用 Service，再把结果通过页面的 `setXxx()` 方法回填。
- 这样四个成员可以各自开发页面，互不影响。

### 4.1 页面公共接口

| 页面 | 数据回填方法 | 对外信号 |
| --- | --- | --- |
| `HomePage` | `setCategories`、`setOverview`、`setBudget`、`setRecentBills` | `quickAddRequested()`、`billsRequested()` |
| `AddBillPage` | `setCategories`、`resetForm` | `billSaved(const Bill &)` |
| `BillPage` | `setCategories`、`setBills` | `filtersChanged()`、`refreshRequested()`、`billDetailRequested(int)`、`billEditRequested(int)`、`billDeleteRequested(int)` |
| `StatisticsPage` | `setStatistics(const MonthlyStatistics &)` | `monthChanged(const QString &yearMonth)` |
| `SettingsPage` | `setCategories`、`setBudgetAmount`、`setDarkMode` | `budgetChanged(double)`、`darkModeToggled(bool)` |
| `NavBar` | `setCurrentIndex` | `currentChanged(int)` |

页面读取自身筛选条件（供 `MainWindow` 查询时使用）：

- `BillPage::currentMonth()` → `yyyy-MM`
- `BillPage::currentTypeFilter()` → `-1` 全部 / `0` 支出 / `1` 收入
- `BillPage::currentCategoryFilter()` → `-1` 全部
- `BillPage::currentKeyword()`
- `StatisticsPage::currentMonth()` → `yyyy-MM`

### 4.2 一条完整的保存链路（新增功能可照此模式）

```text
AddBillPage 点击保存
  → 内部基础校验（金额、分类、日期、备注长度）
  → emit billSaved(Bill)
  → MainWindow::handleBillSaved(const Bill &)
        → BillService::addBill(bill, &error)      // 业务层再校验一次
        → 成功后：m_addBillPage->resetForm()
                  refreshHome() / refreshBills() / refreshStatistics(...)
                  goToPage(PageHome)
```

## 5. 页面如何刷新

- 首页：`MainWindow::refreshHome()` 中组合 `StatisticsService::monthlyStatistics` 与 `BillService::recentBills`，再调用 `setOverview`、`setBudget`、`setRecentBills`。
- 账单页：`MainWindow::refreshBills()` 读取 `BillPage` 的筛选条件，调用 `BillService::query`，再 `setBills`。
- 统计页：`MainWindow::refreshStatistics(yearMonth)` 生成 `MonthlyStatistics` 后 `setStatistics`。

**不要**在页面内部保存业务数据集合，也不要让页面自己去查 Service，避免出现两份数据源。

## 6. 样式与主题约定

颜色统一写在 `resources/styles/main.qss`，页面代码中只设置 `role`、`variant` 等动态属性，不写内联颜色。

| 角色属性 | 含义 |
| --- | --- |
| `QFrame#card` | 白色圆角卡片 |
| `role="pageTitle"` | 页面大标题 |
| `role="section"` | 区块标题 |
| `role="secondary"` | 次级说明文字 |
| `role="income"` / `role="expense"` | 收入 / 支出金额颜色 |
| `role="hero"` | 首页结余大字 |
| `role="error"` | 表单错误提示 |
| `role="empty"` | 空状态提示 |
| `variant="primary"` / `"ghost"` / `"month"` | 按钮样式 |
| `nav="true"` | 底部导航按钮 |

新增样式时优先复用以上属性；需要新属性时在 QSS 中集中追加，避免在 `.cpp` 中散落 `setStyleSheet`。

## 7. 编码规范

1. 头文件使用 `#pragma once`，类名使用大驼峰，成员变量 `m_` 前缀，方法使用小驼峰。
2. 只做声明所需的前向声明（`class QLabel;`），在 `.cpp` 中包含对应头文件，减少编译依赖。
3. 所有 QWidget 派生对象创建时传入 `parent`，由 Qt 父子机制负责释放；**不要**对子控件 `delete`。
4. 值传递结构体时使用 `const Bill &`、`const QList<Bill> &` 等 `const` 引用。
5. 每个类的职责写中文注释；对外接口（`setXxx`、信号）写明用途与参数含义。
6. 不使用绝对坐标布局；统一用 `QVBoxLayout` / `QHBoxLayout` / `QGridLayout`，页面内容放在 `QScrollArea` 中。
7. 新增页面必须：继承 `QWidget`、实现 `setXxx` 回填接口、只发出信号、把信号接入 `MainWindow::connectSignals()`。
8. SQL 只写在 `database/` 的 DAO 中，统一使用 `prepare()` + `bindValue()`，禁止字符串拼接用户输入。

## 8. 数据说明

### 8.1 SQLite 数据库

- 数据库文件：项目根目录（与 `CMakeLists.txt` 同级）下的 `shizhang.db`，首次运行由 `DatabaseManager` 自动创建；Debug / Release 等所有构建共用同一份数据。
- 路径由 CMake 编译宏 `SHIZHANG_SOURCE_DIR` 提供；若源码目录不可写，会自动退回可执行文件目录。
- 表结构：`categories`（分类）、`bills`（账单）、`budgets`（按月预算）。
- 首次运行写入 12 个默认分类（支出 7 个、收入 5 个），账单表为空。
- 删除 `shizhang.db` 即可清空数据，下次启动重新初始化。
- 连接名固定为 `shizhang`，全项目只通过 `DatabaseManager::database()` 取连接。

### 8.2 数据流向

- 记账、账单、统计页的所有数据都通过 `MainWindow` 调用 Service 获取。
- `BillService` → `BillDao` / `CategoryDao`；`BudgetService` → `BudgetDao`。
- `StatisticsService` 只做计算，数据由 `MainWindow` 传入。
- 新增账单后立即可在首页、账单页、统计页看到；重启程序后数据仍然存在。
- 分类新增 / 修改 / 删除尚未提供界面；如需扩展，在 `CategoryDao` 中补充方法并在设置页接入。

## 9. 后续开发指引

### 9.1 预算管理

- 预算按月份保存在 `budgets` 表中，`MainWindow` 启动时通过 `BudgetService::budgetOfMonth` 读取；首次使用 amount 为 0（首页显示“未设置预算”）。
- `SettingsPage` 的预算对话框通过 `budgetChanged(double)` 回传，`MainWindow` 调用 `BudgetService::saveBudget` 写入数据库后刷新首页。

### 9.2 账单详情 / 修改

- `BillPage` 已发出 `billDetailRequested(int)` 与 `billEditRequested(int)`。
- 建议新建 `BillDetailDialog`（放入 `ui/`），由 `MainWindow` 打开并传入 `BillService::findById` 的结果；修改成功后调用 `refreshBills()` 等刷新方法。

### 9.3 图表

- 统计页的饼图/柱状图受 `SHIZHANG_HAS_CHARTS` 宏控制。
- 新增图表时保持相同模式：`#ifdef SHIZHANG_HAS_CHARTS` 中创建 `QChartView`，`#else` 创建占位 `QFrame`，不要让缺少 Charts 的环境编译失败。

### 9.4 深色模式

- `SettingsPage` 已提供开关信号 `darkModeToggled(bool)`。
- 推荐做法：在 `resources/styles/` 下新增 `dark.qss`，由 `MainWindow` 根据开关替换 `qApp->setStyleSheet()`，页面本身不需要改代码。当前阶段只提示"后续版本开放"。

## 10. 常见问题

| 现象 | 原因与处理 |
| --- | --- |
| 构建时报 `moc: Cannot create ...` | 构建目录包含中文。把构建目录改到纯英文路径，例如 `D:\workspace\shizhang_build` |
| 统计页没有图表，只有虚线框 | 未安装 Qt Charts 或 CMake 未找到，属于预期降级行为 |
| `undefined reference to vtable` | 新增了带 `Q_OBJECT` 的类但未加入 `CMakeLists.txt` 源文件列表，或未重新执行 CMake 配置 |
| 修改 QSS 后界面没变化 | QSS 在启动时加载一次，需要重新运行；确认资源已加入 `resources.qrc` |
| 启动提示“数据库初始化失败” | 检查 `shizhang.db` 所在目录是否有写权限；`QSQLITE` 驱动是否随 Qt 一起安装 |
| 想清空所有数据 | 关闭程序后删除项目根目录下的 `shizhang.db`，重新启动会自动重建 |
| 中文备注乱码 | 确认数据库文件由本程序创建；SQL 统一使用 `prepare()` 绑定，不要手动拼接字符串 |
