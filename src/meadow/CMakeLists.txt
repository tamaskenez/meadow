include(CheckCXXSymbolExists)
check_cxx_symbol_exists(cyl_bessel_i cmath HAVE_CYL_BESSEL_I)

# Compile and link, so the check also fails if the deployment target's standard library lacks them (e.g. libc++ before
# macOS 13.3).
include(CheckCXXSourceCompiles)
check_cxx_source_compiles("
#include <format>
#include <print>
int main()
{
    std::print(\"{}\", std::format(\"{}\", 1.5));
    std::println(\"{}\", 1);
}
" HAVE_STD_FORMAT_AND_PRINT)
# Same for the floating-point overloads of std::from_chars (e.g. libc++ before macOS 26.0).
check_cxx_source_compiles("
#include <charconv>
int main()
{
    const char s[] = \"1.5\";
    float f;
    double d;
    std::from_chars(s, s + 3, f);
    std::from_chars(s, s + 3, d);
}
" HAVE_STD_FROM_CHARS_FLOATING_POINT)

file(GLOB_RECURSE all_sources CONFIGURE_DEPENDS *.h *.cpp)
source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${all_sources})

# Test files live next to the sources they test: *_test.cpp, *_test_*.h, ...
set(test_filename_regex "/[^/]*_test[_.][^/]*$")

set(sources ${all_sources})
list(FILTER sources EXCLUDE REGEX "${test_filename_regex}")

if(NOT MEADOW_HAS_SDL)
    list(FILTER sources EXCLUDE REGEX "/sdl.*$")
    list(FILTER sources EXCLUDE REGEX "/SDL.*$")
endif()

add_library(meadow STATIC ${sources})
add_library(meadow::meadow ALIAS meadow)

target_precompile_headers(meadow
    PRIVATE pch.h
)
target_include_directories(meadow
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>/..
        $<INSTALL_INTERFACE:include
)

if(HAVE_CYL_BESSEL_I)
    target_compile_definitions(meadow PUBLIC MEADOW_HAS_CYL_BESSEL_I=1)
else()
    target_compile_definitions(meadow PUBLIC MEADOW_HAS_CYL_BESSEL_I=0)
    if(MEADOW_HAS_BOOST)
        target_link_libraries(meadow PRIVATE
            Boost::math
        )
    endif()
endif()

if(MEADOW_HAS_EIGEN)
    target_link_libraries(meadow PRIVATE
        Eigen3::Eigen
    )
endif()

if(MEADOW_HAS_ABSL)
    target_link_libraries(meadow PUBLIC
        absl::cleanup
        absl::log
        absl::check
    )
endif()

if(MEADOW_HAS_SDL)
    target_link_libraries(meadow PUBLIC
        SDL3::SDL3
    )
    get_target_property(sdl_include_dirs SDL3::Headers INTERFACE_INCLUDE_DIRECTORIES)
    target_include_directories(meadow SYSTEM PRIVATE ${sdl_include_dirs})
endif()

if(MEADOW_HAS_SDL_MIXER)
    target_link_libraries(meadow PUBLIC
        SDL3_mixer::SDL3_mixer-static
    )
endif()

if(MEADOW_HAS_MAGIC_ENUM)
    target_link_libraries(meadow PUBLIC
        magic_enum::magic_enum
    )
    get_target_property(v magic_enum::magic_enum SYSTEM)
    message(STATUS "magic_enum::magic_enum SYSTEM property is: \"${v}\"")
endif()

if(HAVE_STD_FORMAT_AND_PRINT)
    target_compile_definitions(meadow PUBLIC MEADOW_HAS_STD_FORMAT_AND_PRINT=1)
else()
    if(NOT MEADOW_HAS_FMT)
        message(FATAL_ERROR "std::format/std::print are not available for this target and meadow is built without fmt")
    endif()
    target_compile_definitions(meadow PUBLIC MEADOW_HAS_STD_FORMAT_AND_PRINT=0)
    target_link_libraries(meadow PUBLIC
        fmt::fmt
    )
endif()

if(HAVE_STD_FROM_CHARS_FLOATING_POINT)
    target_compile_definitions(meadow PUBLIC MEADOW_HAS_STD_FROM_CHARS_FLOATING_POINT=1)
else()
    target_compile_definitions(meadow PUBLIC MEADOW_HAS_STD_FROM_CHARS_FLOATING_POINT=0)
endif()

foreach(dependency IN LISTS dependencies)
    if(MEADOW_HAS_${dependency})
        target_compile_definitions(meadow PUBLIC MEADOW_HAS_${dependency}=1)
    else()
        target_compile_definitions(meadow PUBLIC MEADOW_HAS_${dependency}=0)
    endif()
endforeach()

if(BUILD_TESTING)
    if(NOT TARGET magic_enum::magic_enum)
        find_package(magic_enum REQUIRED CONFIG)
    endif()

    set(test_sources ${all_sources})
    list(FILTER test_sources INCLUDE REGEX "${test_filename_regex}")

    add_executable(test_meadow ${test_sources})
    target_precompile_headers(test_meadow
        PRIVATE pch_test.h
    )
    target_link_libraries(test_meadow PRIVATE
        meadow
        GTest::gtest
        GTest::gtest_main
        magic_enum::magic_enum
    )
    include(GoogleTest)
    # The default 5 s isn't always enough, e.g. for the first launch of the x86_64 binary under Rosetta in CI.
    gtest_discover_tests(test_meadow DISCOVERY_TIMEOUT 60)
endif()
