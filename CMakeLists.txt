cmake_minimum_required(VERSION 3.21)

project(uw-ui VERSION 0.1.0 LANGUAGES CXX)

# uw-ui: the widgets the Unlikelyware plugin editors share, for DPF's NanoVG (README.md).
# Header-only, so each plugin compiles them inside its own DGL_NAMESPACE, with its own flags:
# two plugins on different versions can sit in one host.
#
# A project may set these (as cache variables, before add_subdirectory()), or a build with -D:
#   UW_UI_KNOBS  ring   a flat cap with a ring in the section colour (the default)
#                cap    the cap itself in the section colour, with a thinner ring
#   UW_UI_CAPS   panel    ring's cap is the panel colour, lightened (the default)
#                neutral  ring's cap is a neutral grey
#   UW_UI_CAP_SHADE  either form's cap, darker (to -50) or lighter (to 50), in percent; -15 by default
set(UW_UI_KNOBS     "ring"  CACHE STRING "Knobs: ring or cap")
set(UW_UI_CAPS      "panel" CACHE STRING "Ring knobs' caps: panel or neutral")
set(UW_UI_CAP_SHADE "-15"   CACHE STRING "Caps: percent darker (-) or lighter")
set_property(CACHE UW_UI_KNOBS PROPERTY STRINGS ring cap)
set_property(CACHE UW_UI_CAPS PROPERTY STRINGS panel neutral)
if(NOT UW_UI_KNOBS MATCHES "^(ring|cap)$")
    message(FATAL_ERROR "UW_UI_KNOBS is \"${UW_UI_KNOBS}\"; it must be ring or cap")
endif()
if(NOT UW_UI_CAPS MATCHES "^(panel|neutral)$")
    message(FATAL_ERROR "UW_UI_CAPS is \"${UW_UI_CAPS}\"; it must be panel or neutral")
endif()

if(NOT UW_UI_CAP_SHADE MATCHES "^-?[0-9]+$" OR UW_UI_CAP_SHADE LESS -50 OR UW_UI_CAP_SHADE GREATER 50)
    message(FATAL_ERROR "UW_UI_CAP_SHADE is \"${UW_UI_CAP_SHADE}\"; it must be a whole number from -50 to 50")
endif()

option(UW_UI_TESTS "Build uw-ui's tests" ${PROJECT_IS_TOP_LEVEL})

add_library(uw-ui INTERFACE)
add_library(uw::ui ALIAS uw-ui)
target_include_directories(uw-ui INTERFACE src)
target_compile_features(uw-ui INTERFACE cxx_std_17)
target_compile_definitions(uw-ui INTERFACE
    UW_UI_KNOBS_CAP=$<STREQUAL:${UW_UI_KNOBS},cap>
    UW_UI_CAPS_NEUTRAL=$<STREQUAL:${UW_UI_CAPS},neutral>
    UW_UI_CAP_SHADE=${UW_UI_CAP_SHADE})
if(APPLE)
    # Compiled into the target that links uw::ui, with its visibility. Link it PRIVATE.
    target_sources(uw-ui INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/src/uw/ui/BackingScale_mac.mm")
endif()

if(UW_UI_TESTS)
    enable_testing()
    # The parts that need no DGL: the knob's law and the panel's layout.
    add_executable(uw-ui-tests tests/Tests.cpp)
    target_include_directories(uw-ui-tests PRIVATE src)
    target_compile_features(uw-ui-tests PRIVATE cxx_std_17)
    target_compile_options(uw-ui-tests PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME uw-ui COMMAND uw-ui-tests)
endif()
