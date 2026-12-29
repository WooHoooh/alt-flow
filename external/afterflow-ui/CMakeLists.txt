cmake_minimum_required(VERSION 3.21)
project(AfterflowUI VERSION 1.0.0 LANGUAGES CXX)

# header only: link this target and include <afterflow-ui/afterflow-ui.hpp>
add_library(afterflow_ui INTERFACE)
target_include_directories(afterflow_ui INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(afterflow_ui INTERFACE cxx_std_23)
