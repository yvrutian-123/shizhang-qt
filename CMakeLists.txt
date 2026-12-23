cmake_minimum_required(VERSION 3.16)

project(Shizhang VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt 元对象 / 资源自动处理
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Sql)

# Qt Charts 属于可选模块：未安装时项目依然可以编译运行，统计页显示占位区域
find_package(Qt6 QUIET COMPONENTS Charts)

set(SHIZHANG_SOURCES
    main.cpp

    mainwindow/MainWindow.h
    mainwindow/MainWindow.cpp

    ui/NavBar.h
    ui/NavBar.cpp
    ui/Widgets.h
    ui/Widgets.cpp
    ui/HomePage.h
    ui/HomePage.cpp
    ui/AddBillPage.h
    ui/AddBillPage.cpp
    ui/BillPage.h
    ui/BillPage.cpp
    ui/StatisticsPage.h
    ui/StatisticsPage.cpp
    ui/SettingsPage.h
    ui/SettingsPage.cpp

    ui/desktop/Theme.h
    ui/desktop/Theme.cpp
    ui/desktop/DesktopCharts.h
    ui/desktop/DesktopCharts.cpp
    ui/desktop/DesktopHomePage.h
    ui/desktop/DesktopHomePage.cpp
    ui/desktop/DesktopAddPage.h
    ui/desktop/DesktopAddPage.cpp
    ui/desktop/DesktopBillsPage.h
    ui/desktop/DesktopBillsPage.cpp
    ui/desktop/DesktopStatsPage.h
    ui/desktop/DesktopStatsPage.cpp
    ui/desktop/DesktopSettingsPage.h
    ui/desktop/DesktopSettingsPage.cpp
    ui/desktop/DesktopMainWindow.h
    ui/desktop/DesktopMainWindow.cpp

    models/Bill.h
    models/Category.h
    models/Budget.h
    models/Statistics.h

    database/DatabaseManager.h
    database/DatabaseManager.cpp
    database/BillDao.h
    database/BillDao.cpp
    database/CategoryDao.h
    database/CategoryDao.cpp
    database/BudgetDao.h
    database/BudgetDao.cpp

    services/BillService.h
    services/BillService.cpp
    services/BudgetService.h
    services/BudgetService.cpp
    services/StatisticsService.h
    services/StatisticsService.cpp

    resources/resources.qrc
)

qt_add_executable(Shizhang WIN32 ${SHIZHANG_SOURCES})

target_include_directories(Shizhang PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# 数据库固定放在可执行文件同目录：避免把中文源码路径写入构建定义，
# 否则 moc 在解析定义时会因路径编码错乱而报 Shizhang_autogen Error 1。

target_link_libraries(Shizhang PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
)

if(TARGET Qt6::Charts)
    target_link_libraries(Shizhang PRIVATE Qt6::Charts)
    target_compile_definitions(Shizhang PRIVATE SHIZHANG_HAS_CHARTS)
    message(STATUS "Shizhang: 已启用 Qt Charts 统计图表")
else()
    message(STATUS "Shizhang: 未找到 Qt Charts，统计页将使用占位区域")
endif()

