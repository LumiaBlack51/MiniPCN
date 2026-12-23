cmake_minimum_required(VERSION 3.16)
project(MiniPCN VERSION 1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(minipcn_core STATIC
    common/base.c common/list.c common/token.c common/tree.c
    scanner/cursor.c scanner/scanner.c
    parser/cst.c parser/cursor.c parser/parser.c parser/exercises.c
    parser/expression.c parser/statement.c parser/ast.c
    analyzer/scope.c analyzer/state.c analyzer/analyzer.c
    pipeline.c)
target_include_directories(minipcn_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

add_executable(minipcn main.c)
target_link_libraries(minipcn PRIVATE minipcn_core)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
