cmake_minimum_required(VERSION 3.20)

set(CMAKE_CXX_COMPILER clang++)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(BinomialPricer
    VERSION 1.0
    LANGUAGES CXX
)

set(CMAKE_CXX_FLAGS_DEBUG "-g -Wall -DDEBUG")
set(CMAKE_CXX_FLAGS_RELEASE "-O3")

# Interactive menu-based pricer
add_executable(binomial_pricer
    src/main.cpp
    src/binomial.cpp
    src/menu.cpp
)
target_include_directories(binomial_pricer PRIVATE include)

# Automated checks against reference values and limiting cases
add_executable(run_tests
    src/tests.cpp
    src/binomial.cpp
)
target_include_directories(run_tests PRIVATE include)

# Parameter sweeps for the experiments (prints CSV to standard output)
add_executable(sweep
    src/sweep.cpp
    src/binomial.cpp
)
target_include_directories(sweep PRIVATE include)
