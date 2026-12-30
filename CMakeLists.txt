cmake_minimum_required(VERSION 3.20)
project(woodmatrix C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(WMX_BUILD_TESTS "Build unit tests" ON)
option(WMX_BUILD_TOOLS "Build offline verification & acoustic calibration tool" ON)
option(WMX_ENABLE_SANITIZERS "Enable ASan + UBSan (Linux GCC/Clang)" OFF)
option(WMX_BUILD_WEB "Build Emscripten WebAssembly module" OFF)

if (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-Wall -Wextra -Werror)
    if (WMX_ENABLE_SANITIZERS)
        add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
        add_link_options(-fsanitize=address,undefined)
    endif()
endif()

set(WMX_CORE_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/core/wmx_voice.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/wmx_gen.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/wmx_chop.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/wmx_fx.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/wmx_storage.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/wmx_gfx.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/wmx_ui.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/wmx_engine.c"
)

add_library(wmx_core STATIC ${WMX_CORE_SOURCES})
target_include_directories(wmx_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/core/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/hal"
)
if (UNIX AND NOT EMSCRIPTEN)
    target_link_libraries(wmx_core PUBLIC m)
endif()

if (NOT EMSCRIPTEN AND NOT WMX_BUILD_WEB)
    add_library(wmx_hal_test STATIC
        "${CMAKE_CURRENT_SOURCE_DIR}/platform/test/wmx_hal_test.c"
    )
    target_include_directories(wmx_hal_test PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/hal"
        "${CMAKE_CURRENT_SOURCE_DIR}/core/include"
    )

    if (WMX_BUILD_TESTS)
        enable_testing()
        function(wmx_add_test name src)
            add_executable(${name} "${CMAKE_CURRENT_SOURCE_DIR}/${src}")
            target_link_libraries(${name} PRIVATE wmx_core wmx_hal_test)
            if (UNIX AND NOT APPLE)
                target_link_libraries(${name} PRIVATE m)
            endif()
            add_test(NAME ${name} COMMAND ${name})
        endfunction()

        wmx_add_test(test_wmx_dsp_synth  tests/unit/test_wmx_dsp_synth.c)
        wmx_add_test(test_wmx_seq_stack  tests/unit/test_wmx_seq_stack.c)
        wmx_add_test(test_wmx_perf_audio tests/unit/test_wmx_perf_audio.c)
    endif()

    if (WMX_BUILD_TOOLS)
        add_executable(wmx_verify "${CMAKE_CURRENT_SOURCE_DIR}/tools/wmx_verify.c")
        target_link_libraries(wmx_verify PRIVATE wmx_core wmx_hal_test)
        if (UNIX AND NOT APPLE)
            target_link_libraries(wmx_verify PRIVATE m)
        endif()
        set_target_properties(wmx_verify PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tools")
    endif()
endif()

if (EMSCRIPTEN OR WMX_BUILD_WEB)
    add_executable(woodmatrix_web "${CMAKE_CURRENT_SOURCE_DIR}/platform/web/main_web.c")
    target_include_directories(woodmatrix_web PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/hal")
    target_link_libraries(woodmatrix_web PRIVATE wmx_core)
    set_target_properties(woodmatrix_web PROPERTIES OUTPUT_NAME "woodmatrix" SUFFIX ".js")
    target_link_options(woodmatrix_web PRIVATE
        "-sMODULARIZE=1"
        "-sEXPORT_NAME=WoodMatrixModule"
        "-sALLOW_MEMORY_GROWTH=1"
        "-sEXPORTED_FUNCTIONS=['_malloc','_free','_wmx_web_init','_wmx_web_process','_wmx_web_service','_wmx_web_render','_wmx_web_fb_rgba','_wmx_web_button','_wmx_web_key','_wmx_web_encoder','_wmx_web_btn_led','_wmx_web_key_led']"
        "-sEXPORTED_RUNTIME_METHODS=['HEAPF32','HEAPU8']"
    )
endif()
