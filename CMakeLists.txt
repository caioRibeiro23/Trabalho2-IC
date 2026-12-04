cmake_minimum_required(VERSION 3.16)
project(Trabalho2IC LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(f_cvrp
    src/instance.cpp
    src/solution.cpp
    src/constructive.cpp
    src/operators.cpp
    src/sa.cpp
    src/tabu.cpp
    src/search.cpp
    src/validation.cpp
    src/visualization.cpp
)
target_include_directories(f_cvrp PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(f_cvrp_main src/main.cpp)
target_link_libraries(f_cvrp_main PRIVATE f_cvrp)

add_executable(f_cvrp_experiments experiments/run.cpp)
target_link_libraries(f_cvrp_experiments PRIVATE f_cvrp)

add_executable(f_cvrp_example tests/test_example.cpp)
target_link_libraries(f_cvrp_example PRIVATE f_cvrp)

add_executable(f_cvrp_instance tests/test_instance.cpp)
target_link_libraries(f_cvrp_instance PRIVATE f_cvrp)

add_executable(f_cvrp_construtive tests/test_construtive.cpp src/visualization.cpp)
target_link_libraries(f_cvrp_construtive PRIVATE f_cvrp)

add_executable(f_cvrp_sa tests/test_sa.cpp)
target_link_libraries(f_cvrp_sa PRIVATE f_cvrp)

add_executable(f_cvrp_tabu tests/test_tabu.cpp)
target_link_libraries(f_cvrp_tabu PRIVATE f_cvrp)

add_executable(f_cvrp_search tests/test_search.cpp)
target_link_libraries(f_cvrp_search PRIVATE f_cvrp)