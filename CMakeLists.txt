cmake_minimum_required(VERSION 3.20)
project(Cache)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

if (NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Choose the type of build." FORCE)
endif ()

add_executable(Cache
        main.cpp
        Datasets/dataset_parser.cpp
        Datasets/dataset_parser.h
        Datasets/dataset.h
        CacheImplementations/cache_interface.h
        CacheImplementations/LRUPolicy.h
        CacheImplementations/LFUPolicy.h
        CacheImplementations/AdaptiveReplacementPolicy.h
        CacheImplementations/LIRSPolicy.h
)

# Подключение GoogleTest через FetchContent
include(FetchContent)
FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/03597a01ee50ed33e9dfd640b249b4be3799d395.zip
)
# Фикс для Windows (предотвращает конфликт настроек Runtime Library в MSVC)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Настройка тестов
enable_testing()

# Создаём исполняемый файл для тестов
add_executable(CommonTests
        Tests/common_tests.cpp
        Tests/sequential_scans.cpp
        Tests/lru_tests.cpp
        Tests/lfu_tests.cpp
)
target_link_libraries(CommonTests PRIVATE GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(CommonTests)


#if(MSVC)
#    target_compile_options(Cache PRIVATE /O2 /Oi /Ot /GL)
#    target_link_options(Cache PRIVATE /LTCG)
#else()
#    target_compile_options(Cache PRIVATE -O3 -march=native -flto)
#    target_link_options(Cache PRIVATE -flto)
#endif()