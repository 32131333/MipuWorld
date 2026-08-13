cmake_minimum_required(VERSION 3.10)
project(MipuWorld)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -msse4.2")
set(CMAKE_CXX_STANDARD 23)

# Используйте дебаг-билд в самый критический уж момент, когда ничего уже не спасает
# код огромный, а баг один
# set(CMAKE_BUILD_TYPE Debug)

# Задаём тип сборки по умолчанию в Debug, если он не был передан извне
#if(NOT CMAKE_BUILD_TYPE)
#    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Choose the type of build." FORCE)
#endif()

set(CMAKE_PREFIX_PATH "C:/msys64/ucrt64")

set(CMAKE_CXX_COMPILER "C:/msys64/ucrt64/bin/c++.exe")
set(CMAKE_C_COMPILER "C:/msys64/ucrt64/bin/cc.exe")


# add_subdirectory(bgfx.cmake)
# include("${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/cmake/bgfx-macros.cmake")

find_package(PkgConfig REQUIRED)
pkg_check_modules(LUAJIT REQUIRED IMPORTED_TARGET luajit)

find_package(sol2 REQUIRED)

# Напоминание на будущее мне: надо позаботиться о кроссплатформенности
add_library(bgfx STATIC IMPORTED)
set_target_properties(bgfx PROPERTIES IMPORTED_LOCATION "${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/cmake/bgfx/libbgfx.a")

add_library(bx STATIC IMPORTED)
set_target_properties(bx PROPERTIES IMPORTED_LOCATION "${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/cmake/bx/libbx.a")

add_library(bimg STATIC IMPORTED)
set_target_properties(bimg PROPERTIES IMPORTED_LOCATION "${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/cmake/bimg/libbimg.a")

set(SHADER_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/client/shaders")
set(SHADER_BIN_DIR "${CMAKE_CURRENT_BINARY_DIR}/shaders")

set(SHADERC_EXE "${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/cmake/bgfx/shaderc.exe") 

function(compile_shader SHADER_NAME TYPE)
    add_custom_command(
        OUTPUT "${SHADER_BIN_DIR}/${SHADER_NAME}.bin"
        COMMAND ${SHADERC_EXE} 
            -f "${SHADER_SRC_DIR}/${SHADER_NAME}.sc" 
            -o "${SHADER_BIN_DIR}/${SHADER_NAME}.bin" 
            --type ${TYPE} 
            --platform windows # или linux/osx
            -p s_5_0 # профиль шейдеров (для DX11 это s_5_0)
            -i "${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/cmake/bgfx"
            -i "${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/bgfx/src"
        DEPENDS "${SHADER_SRC_DIR}/${SHADER_NAME}.sc"
        COMMENT "Compiling shader ${SHADER_NAME}..."
    )
endfunction()


# Создаем "интерфейсную" цель для библиотеки
add_library(tinygltf INTERFACE)
add_library(magic_enum INTERFACE)

# Указываем, где лежат заголовочные файлы
target_include_directories(tinygltf INTERFACE 
    "${CMAKE_CURRENT_SOURCE_DIR}/tinygltf"
)

target_include_directories(magic_enum INTERFACE 
    "${CMAKE_CURRENT_SOURCE_DIR}/magic_enum"
)

add_compile_definitions(
    JPH_SHARED_LIBRARY
    JPH_DISABLE_ASSERTS
    NDEBUG
)
add_compile_options(
    -DJPH_DISABLE_ASSERTS
    -DNDEBUG
)


find_package(nlohmann_json REQUIRED)
find_package(Jolt REQUIRED)
find_package(glm REQUIRED)

target_link_libraries(tinygltf INTERFACE nlohmann_json::nlohmann_json)


compile_shader(vs_simple vertex)
compile_shader(vs_2d_simple vertex)
compile_shader(vs_3d_simple vertex)
compile_shader(vs_3d_simple1 vertex)
compile_shader(fs_simple fragment)
compile_shader(fs_3d_light fragment)
compile_shader(fs_post fragment)
compile_shader(fs_transparency fragment)
compile_shader(fs_depth_only fragment)

set_source_files_properties("${SHADER_BIN_DIR}/vs_simple.bin" PROPERTIES GENERATED TRUE)
set_source_files_properties("${SHADER_BIN_DIR}/fs_simple.bin" PROPERTIES GENERATED TRUE)

set_source_files_properties("${SHADER_BIN_DIR}/vs_2d_simple.bin" PROPERTIES GENERATED TRUE)
set_source_files_properties("${SHADER_BIN_DIR}/vs_3d_simple.bin" PROPERTIES GENERATED TRUE)
set_source_files_properties("${SHADER_BIN_DIR}/vs_3d_simple1.bin" PROPERTIES GENERATED TRUE)
set_source_files_properties("${SHADER_BIN_DIR}/fs_3d_light.bin" PROPERTIES GENERATED TRUE)
set_source_files_properties("${SHADER_BIN_DIR}/fs_post.bin" PROPERTIES GENERATED TRUE)
set_source_files_properties("${SHADER_BIN_DIR}/fs_transparency.bin" PROPERTIES GENERATED TRUE)
set_source_files_properties("${SHADER_BIN_DIR}/fs_depth_only.bin" PROPERTIES GENERATED TRUE)

link_directories("${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/cmake")

add_executable(mainclient 
    client/client_ver2.cpp
    "${SHADER_BIN_DIR}/vs_simple.bin"
    "${SHADER_BIN_DIR}/fs_simple.bin"
    "${SHADER_BIN_DIR}/vs_2d_simple.bin"
    "${SHADER_BIN_DIR}/vs_3d_simple.bin"
    "${SHADER_BIN_DIR}/vs_3d_simple1.bin"
    "${SHADER_BIN_DIR}/fs_3d_light.bin"
    "${SHADER_BIN_DIR}/fs_post.bin"
    "${SHADER_BIN_DIR}/fs_transparency.bin"
    "${SHADER_BIN_DIR}/fs_depth_only.bin"
)

target_compile_definitions(mainclient PRIVATE 
    $<$<CONFIG:Debug>:BX_CONFIG_DEBUG=1>
    $<$<NOT:$<CONFIG:Debug>>:BX_CONFIG_DEBUG=0>
    CLIENT
)

target_include_directories(mainclient PRIVATE client engine
    "${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/bgfx/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/bx/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/bimg/include"
)

# Эта инструкция полностью снимает все ограничения компилятора, что очень важно для sol2
target_compile_options(mainclient PRIVATE -Wa,-mbig-obj)

target_link_libraries(mainclient PRIVATE
    stdc++exp
    glm::glm
    SDL2main
    SDL2
    -mconsole
    bgfx bx bimg
    enet ws2_32 winmm
    Jolt::Jolt
    tinygltf
    magic_enum
    sol2::sol2
    PkgConfig::LUAJIT
)

add_executable(mainserver server/main.cpp)
target_include_directories(mainserver PRIVATE)
target_compile_options(mainserver PRIVATE -Wa,-mbig-obj)
target_link_libraries(mainserver PRIVATE
    stdc++exp
    enet ws2_32 winmm
    glm::glm
    tinygltf
    magic_enum
    Jolt::Jolt
    sol2::sol2
    PkgConfig::LUAJIT
)
target_compile_definitions(mainserver PRIVATE SERVER)




if(NOT CMAKE_BUILD_TYPE)
    message(STATUS "Warning: You didnt set a build type but if you want set a debug use the '-DCMAKE_BUILD_TYPE=Debug' flag")
endif()

#Дебаг
if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    # Полностью должно отключить
    # 1. Оптимизацию
    # 2. fno-inline - убирает встраивание функций
    
    # А также:
    # 1. Сборка включает лог всех возможных ошибок
    # 2. А также должен помочь в дебаге(gdb, drmingw, или ещё что-то)

    add_compile_options(-g -O0 -fno-inline -fno-omit-frame-pointer)
    
    add_link_options(-g)
endif()