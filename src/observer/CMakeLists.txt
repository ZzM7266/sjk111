MESSAGE(STATUS "This is CMAKE_CURRENT_SOURCE_DIR dir " ${CMAKE_CURRENT_SOURCE_DIR})

INCLUDE_DIRECTORIES(${CMAKE_CURRENT_SOURCE_DIR})

find_package(FLEX REQUIRED)
find_package(BISON REQUIRED)

set(PARSER_WORKDIR ${CMAKE_CURRENT_SOURCE_DIR}/sql/parser)
set(LEXER_SOURCES ${PARSER_WORKDIR}/lex_sql.cpp)
set(LEXER_HEADERS ${PARSER_WORKDIR}/lex_sql.h)
set(PARSER_SOURCES ${PARSER_WORKDIR}/yacc_sql.cpp)
set(PARSER_HEADERS ${PARSER_WORKDIR}/yacc_sql.hpp)

flex_target(lex ${PARSER_WORKDIR}/lex_sql.l "${LEXER_SOURCES}" DEFINES_FILE "${LEXER_HEADERS}")
bison_target(yacc ${PARSER_WORKDIR}/yacc_sql.y "${PARSER_SOURCES}" DEFINES_FILE "${PARSER_HEADERS}")
add_flex_bison_dependency(lex yacc)

FILE(GLOB_RECURSE ALL_SRC *.cpp *.c)
SET(MAIN_SRC ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp)
MESSAGE("MAIN SRC: " ${MAIN_SRC})
SET(LIB_SRC ${LIB_SRC} ${LEXER_SOURCES} ${PARSER_SOURCES})
FOREACH (F ${ALL_SRC})

    IF (NOT ${F} STREQUAL ${MAIN_SRC})
        SET(LIB_SRC ${LIB_SRC} ${F})
        MESSAGE("Use " ${F})
    ENDIF()

ENDFOREACH (F)

# ===================== 【修改点1：替换libevent和jsoncpp的查找方式】 =====================
# 原代码：
# SET(LIBEVENT_STATIC_LINK TRUE)
# FIND_PACKAGE(Libevent CONFIG REQUIRED)
# FIND_PACKAGE(jsoncpp CONFIG REQUIRED)
# 替换为：自动查找系统安装的libevent（解决硬编码路径问题）+ 适配nlohmann/json（替代jsoncpp）
# find_package(PkgConfig REQUIRED)
# pkg_check_modules(LIBEVENT REQUIRED libevent)
find_path(LIBEVENT_INCLUDE_DIR NAMES event.h PATHS /usr/include /usr/local/include)
find_library(LIBEVENT_CORE_LIBRARY NAMES event_core PATHS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib)
find_library(LIBEVENT_PTHREADS_LIBRARY NAMES event_pthreads PATHS /usr/lib /usr/lib/x86_64-linux-gnu /usr/local/lib)
SET(LIBEVENT_LIBRARIES ${LIBEVENT_CORE_LIBRARY} ${LIBEVENT_PTHREADS_LIBRARY})
# 引入libevent的头文件和库路径
include_directories(${LIBEVENT_INCLUDE_DIRS})
link_directories(${LIBEVENT_LIBRARY_DIRS})

# ===================== 【修改点2：替换链接库列表】 =====================
# 原代码：
# SET(LIBRARIES common pthread dl libevent::core libevent::pthreads)
# 替换为：移除libevent::core/libevent::pthreads（改用系统库变量），删除jsoncpp（改用nlohmann/json）
SET(LIBRARIES common pthread dl ${LIBEVENT_LIBRARIES})
SET(LIBRARIES 
    common 
    pthread 
    dl 
    ${LIBEVENT_LIBRARIES} 
    event_pthreads  # 补充 libevent 线程组件
    ${PROJECT_SOURCE_DIR}/deps/3rd/usr/local/lib/libjsoncpp.so  # 直接指定 jsoncpp 库路径
)

# 指定目标文件位置
SET(EXECUTABLE_OUTPUT_PATH ${PROJECT_BINARY_DIR}/bin)
MESSAGE("Binary directory:" ${EXECUTABLE_OUTPUT_PATH})
SET(LIBRARY_OUTPUT_PATH ${PROJECT_BINARY_DIR}/lib)
MESSAGE("Archive directory:" ${LIBRARY_OUTPUT_PATH})

ADD_EXECUTABLE(observer ${MAIN_SRC})
TARGET_LINK_LIBRARIES(observer observer_static)

ADD_LIBRARY(observer_static STATIC ${LIB_SRC})

SET_TARGET_PROPERTIES(observer_static PROPERTIES OUTPUT_NAME observer)
TARGET_LINK_LIBRARIES(observer_static ${LIBRARIES} oblsm)

# Target 必须在定义 ADD_EXECUTABLE 之后， programs 不受这个限制
# TARGETS和PROGRAMS 的默认权限是OWNER_EXECUTE, GROUP_EXECUTE, 和WORLD_EXECUTE，即755权限， programs 都是处理脚本类
# 类型分为RUNTIME／LIBRARY／ARCHIVE, prog
INSTALL(TARGETS observer observer_static 
    RUNTIME DESTINATION bin
    ARCHIVE DESTINATION lib)