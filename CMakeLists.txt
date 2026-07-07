cmake_minimum_required(VERSION 3.10)
project(MipuWorld)

set(CMAKE_BUILD_TYPE Debug)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -msse4.2")
set(CMAKE_CXX_STANDARD 23)


set(CMAKE_PREFIX_PATH "C:/msys64/ucrt64")

set(CMAKE_CXX_COMPILER "C:/msys64/ucrt64/bin/c++.exe")
set(CMAKE_C_COMPILER "C:/msys64/ucrt64/bin/cc.exe")


# add_subdirectory(bgfx.cmake)
# include("${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/cmake/bgfx-macros.cmake")

find_package(PkgConfig REQUIRED)
pkg_check_modules(LUAJIT REQUIRED IMPORTED_TARGET luajit)

find_package(sol2 REQUIRED)

add_library(bgfx STATIC IMPORTED)
set_target_properties(bgfx PROPERTIES IMPORTED_LOCATION "C:/dev/test/bgfx.cmake/cmake/bgfx/libbgfx.a")

add_library(bx STATIC IMPORTED)
set_target_properties(bx PROPERTIES IMPORTED_LOCATION "C:/dev/test/bgfx.cmake/cmake/bx/libbx.a")

add_library(bimg STATIC IMPORTED)
set_target_properties(bimg PROPERTIES IMPORTED_LOCATION "C:/dev/test/bgfx.cmake/cmake/bimg/libbimg.a")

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
    "C:/dev/test/tinygltf"
)

target_include_directories(magic_enum INTERFACE 
    "C:/dev/test/magic_enum"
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


#bgfx_add_shader(v_simple
#    TYPE VERTEX 
#    SOURCE "${SHADER_SRC_DIR}/vs_simple.sc" 
#    OUTPUT "${SHADER_BIN_DIR}/vs_simple.bin"
#    VARIABLE COMPILED_VS
#)

#bgfx_add_shader(f_simple
#    TYPE FRAGMENT
#    SOURCE "${SHADER_SRC_DIR}/fs_simple.sc" 
#    OUTPUT "${SHADER_BIN_DIR}/fs_simple.bin"
#    VARIABLE COMPILED_FS
#)
compile_shader(vs_simple vertex)
compile_shader(vs_2d_simple vertex)
compile_shader(vs_3d_simple vertex)
compile_shader(fs_simple fragment)
compile_shader(fs_3d_light fragment)
compile_shader(fs_post fragment)
compile_shader(fs_transparency fragment)

set_source_files_properties("${SHADER_BIN_DIR}/vs_simple.bin" PROPERTIES GENERATED TRUE)
set_source_files_properties("${SHADER_BIN_DIR}/fs_simple.bin" PROPERTIES GENERATED TRUE)

set_source_files_properties("${SHADER_BIN_DIR}/vs_2d_simple.bin" PROPERTIES GENERATED TRUE)
set_source_files_properties("${SHADER_BIN_DIR}/vs_3d_simple.bin" PROPERTIES GENERATED TRUE)
set_source_files_properties("${SHADER_BIN_DIR}/fs_3d_light.bin" PROPERTIES GENERATED TRUE)
set_source_files_properties("${SHADER_BIN_DIR}/fs_post.bin" PROPERTIES GENERATED TRUE)
set_source_files_properties("${SHADER_BIN_DIR}/fs_transparency.bin" PROPERTIES GENERATED TRUE)

link_directories("C:/dev/test/bgfx.cmake/cmake")

add_executable(mainclient 
    client/client_ver2.cpp
    "${SHADER_BIN_DIR}/vs_simple.bin"
    "${SHADER_BIN_DIR}/fs_simple.bin"
    "${SHADER_BIN_DIR}/vs_2d_simple.bin"
    "${SHADER_BIN_DIR}/vs_3d_simple.bin"
    "${SHADER_BIN_DIR}/fs_3d_light.bin"
    "${SHADER_BIN_DIR}/fs_post.bin"
    "${SHADER_BIN_DIR}/fs_transparency.bin"
)

target_compile_definitions(mainclient PRIVATE 
    $<$<CONFIG:Debug>:BX_CONFIG_DEBUG=1>
    $<$<NOT:$<CONFIG:Debug>>:BX_CONFIG_DEBUG=0>
    CLIENT
)

target_include_directories(mainclient PRIVATE client engine
    "C:/dev/test/bgfx.cmake/bgfx/include"
    "C:/dev/test/bgfx.cmake/bx/include"
    "C:/dev/test/bgfx.cmake/bimg/include"
)
target_link_libraries(mainclient PRIVATE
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
    stdc++exp
)

#add_custom_command(TARGET mainclient POST_BUILD
#    COMMAND ${CMAKE_COMMAND} -E copy_directory
#        "${CMAKE_BINARY_DIR}/client/shaders"
#        "$<TARGET_FILE_DIR:mainclient>/shaders"
#    COMMENT "Copying compiled shaders to executable directory..."
#)

add_executable(mainserver server/main.cpp)
target_include_directories(mainserver PRIVATE)
target_link_libraries(mainserver PRIVATE
    enet ws2_32 winmm
    glm::glm
    tinygltf
    magic_enum
    Jolt::Jolt
    sol2::sol2
    PkgConfig::LUAJIT
    stdc++exp
)
target_compile_definitions(mainserver PRIVATE SERVER)
