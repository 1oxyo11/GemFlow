cmake_minimum_required(VERSION 3.19)
project(GemFlow LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

# qt_standard_project_setup() 只默认开启 AUTOMOC/AUTOUIC，不会处理 .qrc；
# 不开 AUTORCC 的话 resources.qrc 会被静默忽略，运行时找不到 :/fonts/ClawdMono-Bold.ttf
set(CMAKE_AUTORCC ON)

# Windows 下给 exe 嵌入文件图标（资源管理器里显示的图标）：.rc 由模板生成，
# 里面写 .ico 的绝对路径，避免 windres 按构建目录解析相对路径失败
if(WIN32)
    enable_language(RC)
    set(APP_ICON_PATH "${CMAKE_CURRENT_SOURCE_DIR}/assets/icons/valley.ico")
    configure_file(app.rc.in ${CMAKE_CURRENT_BINARY_DIR}/app.rc @ONLY)
    set(APP_ICON_RC ${CMAKE_CURRENT_BINARY_DIR}/app.rc)
    # app.rc 只存 ico 路径，内容不随图标变化；把 ico 本身挂成依赖，换图标后 windres 才会重新编译
    set_source_files_properties(${APP_ICON_RC} PROPERTIES OBJECT_DEPENDS "${APP_ICON_PATH}")
endif()

# 源码按职责分目录：core=窗口外壳/公共布局，pages=各个页面，game=棋盘数据与控件
qt_add_executable(GemFlow
    WIN32 MACOSX_BUNDLE
    core/art.h
    main.cpp
    game/session.cpp pages/playtools.cpp
    core/widget.cpp
    core/widget.h
    core/basiclayout.cpp
    core/basiclayout.h
    core/confirmdialog.cpp
    core/confirmdialog.h
    core/stardialog.cpp
    core/stardialog.h
    pages/startpage.cpp
    pages/startpage.h
    pages/modepage.cpp
    pages/modepage.h
    pages/levelpage.cpp
    pages/levelpage.h
    pages/movespage.cpp
    pages/movespage.h
    pages/timedpage.cpp
    pages/timedpage.h
    pages/casualpage.cpp
    pages/casualpage.h
    pages/fnqpage.cpp
    pages/fnqpage.h
    pages/settingspage.cpp
    pages/settingspage.h
    game/gemboard.cpp
    game/gemboard.h
    game/matchengine.cpp
    game/matchengine.h
    game/scoremanager.cpp
    game/scoremanager.h
    game/progressstore.cpp
    game/progressstore.h
    game/boardwidget.cpp
    game/boardwidget.h
    resources.qrc
    ${APP_ICON_RC}
)

# 各目录都加进头文件搜索路径：跨目录/同目录都用 #include "xxx.h" 平铺写法，不用写相对路径
target_include_directories(GemFlow
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/core
        ${CMAKE_CURRENT_SOURCE_DIR}/pages
        ${CMAKE_CURRENT_SOURCE_DIR}/game
)

target_compile_features(GemFlow PRIVATE cxx_std_17)
target_link_libraries(GemFlow
    PRIVATE
        Qt::Core
        Qt::Widgets
        dwmapi
)

install(TARGETS GemFlow
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET GemFlow
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})

# Reference tests can also be configured independently with cmake -S tests.
include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
