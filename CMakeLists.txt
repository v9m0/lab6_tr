cmake_minimum_required(VERSION 3.14 FATAL_ERROR)
project(antlr4_lab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(CTest)

# 1. Подключение ANTLR4 C++ Runtime
#    Сначала пробуем найти уже установленный runtime
#    Если не нашли — подтягиваем исходники через FetchContent
find_library(ANTLR4_LIB antlr4-runtime)
find_path(ANTLR4_INCLUDE antlr4-runtime.h PATH_SUFFIXES antlr4-runtime include/antlr4-runtime)

if(ANTLR4_LIB AND ANTLR4_INCLUDE)
    message(STATUS "Found pre-installed ANTLR4 runtime: ${ANTLR4_LIB}")
    message(STATUS "ANTLR4 headers: ${ANTLR4_INCLUDE}")

    add_library(antlr4_static UNKNOWN IMPORTED)
    set_target_properties(antlr4_static PROPERTIES
        IMPORTED_LOCATION "${ANTLR4_LIB}"
        INTERFACE_INCLUDE_DIRECTORIES "${ANTLR4_INCLUDE}"
    )
else()
    message(STATUS "Pre-installed ANTLR4 runtime not found — using FetchContent")
    message(STATUS "(first build may take a while because ANTLR4 runtime is being compiled)")

    include(FetchContent)

    set(ANTLR4_WITH_STATIC_CRT OFF CACHE BOOL "" FORCE)
    set(ANTLR_BUILD_CPP_TESTS OFF CACHE BOOL "" FORCE)
    set(ANTLR_BUILD_SHARED OFF CACHE BOOL "" FORCE)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(DISABLE_WARNINGS ON CACHE BOOL "" FORCE)

    FetchContent_Declare(
        antlr4_runtime
        GIT_REPOSITORY https://github.com/antlr/antlr4.git
        GIT_TAG        4.13.2
        SOURCE_SUBDIR  runtime/Cpp
    )
    FetchContent_MakeAvailable(antlr4_runtime)
endif()

# 2. ANTLR4 Tool
#    Java нужна только для генерации кода из .g4
#    Порядок такой:
#      a) путь из переменной окружения ANTLR_JAR_PATH
#      b) jar внутри tools/
#      c) скачать в build/
find_package(Java COMPONENTS Runtime REQUIRED)

set(ANTLR_JAR "")

if(DEFINED ENV{ANTLR_JAR_PATH} AND EXISTS "$ENV{ANTLR_JAR_PATH}")
    set(ANTLR_JAR "$ENV{ANTLR_JAR_PATH}")
    message(STATUS "Using ANTLR JAR from environment: ${ANTLR_JAR}")
else()
    file(GLOB LOCAL_ANTLR_JARS "${CMAKE_CURRENT_SOURCE_DIR}/tools/antlr-*-complete.jar")
    list(LENGTH LOCAL_ANTLR_JARS LOCAL_ANTLR_JAR_COUNT)
    if(LOCAL_ANTLR_JAR_COUNT GREATER 0)
        list(GET LOCAL_ANTLR_JARS 0 ANTLR_JAR)
        message(STATUS "Using ANTLR JAR from tools/: ${ANTLR_JAR}")
    else()
        set(ANTLR_JAR "${CMAKE_CURRENT_BINARY_DIR}/antlr-4.13.2-complete.jar")
        if(NOT EXISTS "${ANTLR_JAR}")
            message(STATUS "Downloading ANTLR 4.13.2 JAR...")
            file(DOWNLOAD
                "https://www.antlr.org/download/antlr-4.13.2-complete.jar"
                "${ANTLR_JAR}"
                SHOW_PROGRESS
                STATUS ANTLR_JAR_DOWNLOAD_STATUS
            )
            list(GET ANTLR_JAR_DOWNLOAD_STATUS 0 ANTLR_JAR_DOWNLOAD_CODE)
            if(NOT ANTLR_JAR_DOWNLOAD_CODE EQUAL 0)
                list(GET ANTLR_JAR_DOWNLOAD_STATUS 1 ANTLR_JAR_DOWNLOAD_MESSAGE)
                message(FATAL_ERROR "Failed to download ANTLR JAR: ${ANTLR_JAR_DOWNLOAD_MESSAGE}")
            endif()
        endif()
    endif()
endif()

# 3. Генерация parser/lexer из grammar/ClassLang.g4
set(GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")
file(MAKE_DIRECTORY "${GENERATED_DIR}")

set(GRAMMAR_FILE "${CMAKE_CURRENT_SOURCE_DIR}/grammar/ClassLang.g4")

set(ANTLR_GENERATED_SOURCES
    "${GENERATED_DIR}/ClassLangLexer.cpp"
    "${GENERATED_DIR}/ClassLangParser.cpp"
    "${GENERATED_DIR}/ClassLangBaseVisitor.cpp"
    "${GENERATED_DIR}/ClassLangBaseListener.cpp"
    "${GENERATED_DIR}/ClassLangVisitor.cpp"
    "${GENERATED_DIR}/ClassLangListener.cpp"
)

set(ANTLR_GENERATED_HEADERS
    "${GENERATED_DIR}/ClassLangLexer.h"
    "${GENERATED_DIR}/ClassLangParser.h"
    "${GENERATED_DIR}/ClassLangBaseVisitor.h"
    "${GENERATED_DIR}/ClassLangBaseListener.h"
    "${GENERATED_DIR}/ClassLangVisitor.h"
    "${GENERATED_DIR}/ClassLangListener.h"
)

set(ANTLR_GENERATED_BYPRODUCTS
    "${GENERATED_DIR}/ClassLang.interp"
    "${GENERATED_DIR}/ClassLang.tokens"
    "${GENERATED_DIR}/ClassLangLexer.interp"
    "${GENERATED_DIR}/ClassLangLexer.tokens"
)

add_custom_command(
    OUTPUT ${ANTLR_GENERATED_SOURCES} ${ANTLR_GENERATED_HEADERS}
    COMMAND ${Java_JAVA_EXECUTABLE} -jar "${ANTLR_JAR}"
        -Dlanguage=Cpp
        -visitor
        -listener
        -o "${GENERATED_DIR}"
        "${GRAMMAR_FILE}"
    DEPENDS
        "${GRAMMAR_FILE}"
    BYPRODUCTS ${ANTLR_GENERATED_BYPRODUCTS}
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMENT "Generating ANTLR4 C++ parser from grammar/ClassLang.g4"
)

# 4. Основной исполняемый файл
add_executable(main
    "${CMAKE_CURRENT_SOURCE_DIR}/src/main.cpp"
    ${ANTLR_GENERATED_SOURCES}
)

target_include_directories(main PRIVATE
    "${CMAKE_CURRENT_BINARY_DIR}"
    "${GENERATED_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_link_libraries(main PRIVATE antlr4_static)

# 5. Тесты
if(BUILD_TESTING)
    add_test(NAME positive_basic COMMAND main "${CMAKE_CURRENT_SOURCE_DIR}/examples/valid/basic.example")
    add_test(NAME positive_empty_class COMMAND main "${CMAKE_CURRENT_SOURCE_DIR}/examples/valid/empty_class.example")
    add_test(NAME negative_missing_semicolon COMMAND main "${CMAKE_CURRENT_SOURCE_DIR}/examples/invalid/missing_semicolon.example")
    add_test(NAME negative_duplicate_field COMMAND main "${CMAKE_CURRENT_SOURCE_DIR}/examples/invalid/duplicate_field.example")
    add_test(NAME negative_same_name_as_class COMMAND main "${CMAKE_CURRENT_SOURCE_DIR}/examples/invalid/same_name_as_class.example")

    set_tests_properties(
        negative_missing_semicolon
        negative_duplicate_field
        negative_same_name_as_class
        PROPERTIES WILL_FAIL TRUE
    )
endif()

add_custom_target(check COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure DEPENDS main)
