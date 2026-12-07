cmake_minimum_required(VERSION 3.23)
project(sqlite3_cmake LANGUAGES C)

find_package(Threads REQUIRED)

add_library(sqlite3 STATIC src/sqlite3.c src/sqlite3.h src/sqlite3ext.h)
target_include_directories(sqlite3 PUBLIC src/)
target_link_libraries(sqlite3 PRIVATE Threads::Threads m)

target_compile_definitions(sqlite3 PUBLIC SQLITE_ENABLE_RTREE)
target_compile_definitions(sqlite3 PUBLIC SQLITE_ENABLE_FTS4)
target_compile_definitions(sqlite3 PUBLIC SQLITE_ENABLE_FTS5)
target_compile_definitions(sqlite3 PUBLIC SQLITE_ENABLE_JSON1)
target_compile_definitions(sqlite3 PUBLIC SQLITE_ENABLE_RBU)
target_compile_definitions(sqlite3 PUBLIC SQLITE_ENABLE_STAT4)
