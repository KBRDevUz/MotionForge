cmake_minimum_required(VERSION 3.16)
project(MotionForgeRecoveryTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
find_package(Qt5 5.12 REQUIRED COMPONENTS Core)

enable_testing()
add_executable(recovery-tests test_recovery.cpp ../../CppProject/Recovery/RecoveryStore.cpp)
target_link_libraries(recovery-tests PRIVATE Qt5::Core)
add_test(NAME recovery-store COMMAND recovery-tests)
