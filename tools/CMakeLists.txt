add_executable(islamic-probe probe.cpp)
target_link_libraries(islamic-probe PRIVATE islamic-times Qt6::Core)

add_executable(islamic-calc calc.cpp)
target_link_libraries(islamic-calc PRIVATE islamic-times Qt6::Core)
