add_library(islamic-times STATIC
    Types.h Types.cpp
    Calc.h Calc.cpp
    Methods.h Methods.cpp
    Hijri.h Hijri.cpp
    Year.h Year.cpp
    Cache.h Cache.cpp
    Events.h Events.cpp
    Countdown.h Countdown.cpp
    Map.h Map.cpp
    Downloader.h Downloader.cpp
    Service.h Service.cpp
)

target_include_directories(islamic-times PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(islamic-times PUBLIC Qt6::Core PRIVATE Qt6::Network)
target_compile_features(islamic-times PUBLIC cxx_std_17)
