cmake_minimum_required(VERSION 3.16)
project(voltmesh LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(VOLTMESH_ASAN "Build with AddressSanitizer" OFF)

add_executable(volt_solve
  src/main_volt.cpp
  src/io_seal.cpp
  src/stamp.cpp
  src/dense_lu.cpp
  src/newton.cpp
  src/transient.cpp
  src/kcl_check.cpp
  src/err_metric.cpp
  src/mid_event.cpp
  src/dual_book.cpp
)
target_include_directories(volt_solve PRIVATE include)

if(VOLTMESH_ASAN)
  target_compile_options(volt_solve PRIVATE -fsanitize=address,undefined -fno-omit-frame-pointer -g -O1)
  target_link_options(volt_solve PRIVATE -fsanitize=address,undefined)
else()
  target_compile_options(volt_solve PRIVATE -O2 -g)
endif()
