cmake_minimum_required(VERSION 3.10)
project(MipuWorld)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -msse4.2")
set(CMAKE_CXX_STANDARD 23)

set(CMAKE_PREFIX_PATH "C:/msys64/ucrt64")

set(CMAKE_CXX_COMPILER "C:/msys64/ucrt64/bin/c++.exe")
set(CMAKE_C_COMPILER "C:/msys64/ucrt64/bin/cc.exe")


set(architecture "UNKNOWN")
if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
    # x86_64
    set(architecture "X86_64")
    message(STATUS "Info: x86_64 or AMD64 processor")
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|ARM64")
    # ARM64
    set(architecture "ARM64")
    message(STATUS "Info: ARM64 or aarch64 processor")
else()
    set(architecture "${CMAKE_SYSTEM_PROCESSOR}")
    message(STATUS "Info: I dont know what the processor do you have (${CMAKE_SYSTEM_PROCESSOR})")
endif()


find_package(PkgConfig REQUIRED)
pkg_check_modules(LUAJIT REQUIRED IMPORTED_TARGET luajit)

find_package(sol2 REQUIRED)

# Напоминание на будущее мне: надо позаботиться о кроссплатформенности
# UDP: Пути прописаны ровно так, какие образуются при компиляции, если следовать инструкции из самой репозитории
add_library(bgfx STATIC IMPORTED)
set_target_properties(bgfx PROPERTIES IMPORTED_LOCATION "${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/cmake-build/cmake/bgfx/libbgfx.a")

add_library(bx STATIC IMPORTED)
set_target_properties(bx PROPERTIES IMPORTED_LOCATION "${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/cmake-build/cmake/bx/libbx.a")

add_library(bimg STATIC IMPORTED)
set_target_properties(bimg PROPERTIES IMPORTED_LOCATION "${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/cmake-build/cmake/bimg/libbimg.a")

set(SHADER_SRC_DIR "${CMAKE_CURRENT_SOURCE_DIR}/client/shaders")
set(SHADER_BIN_DIR "${CMAKE_CURRENT_BINARY_DIR}/shaders")

set(SHADERC_EXE "${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/cmake-build/cmake/bgfx/shaderc") 


function(__compile_shader SHADER_NAME TYPE PLATFORM PROFILE SHADERPFOEILEDIR)
    # Создание директорий, если они отсутствуют
    file(MAKE_DIRECTORY "${SHADER_BIN_DIR}")
    file(MAKE_DIRECTORY "${SHADER_BIN_DIR}/${SHADERPFOEILEDIR}")

    set(BIN_OUTPUT_PATH "${SHADER_BIN_DIR}/${SHADERPFOEILEDIR}/${SHADER_NAME}.bin")

    if (PROFILE STREQUAL "spirv")
        message(WARNING "Any platform with SPIR-V profile will be forced to Linux (IDK why)")
        set(PLATFORM linux)
    endif()

    add_custom_command(
        OUTPUT "${BIN_OUTPUT_PATH}"
        COMMAND ${SHADERC_EXE} 
            -f "${SHADER_SRC_DIR}/${SHADER_NAME}.sc" 
            -o "${BIN_OUTPUT_PATH}" 
            --type ${TYPE} 
            --platform ${PLATFORM}
            -p ${PROFILE}
            -i "${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/cmake-build/_deps/bgfx-src"
            -i "${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/cmake-build/_deps/bgfx-src/src"
        DEPENDS
             "${SHADER_SRC_DIR}/${SHADER_NAME}.sc"
             "${SHADER_SRC_DIR}/varying.def.sc"
        COMMENT "Compiling shader ${SHADER_NAME} with ${PROFILE} (${SHADERPFOEILEDIR}) profile for ${PLATFORM} platform..."
    )

    set_source_files_properties("${BIN_OUTPUT_PATH}" PROPERTIES GENERATED TRUE)
    
    set_property(GLOBAL APPEND PROPERTY GLOBAL_GENERATED_SHADERS "${BIN_OUTPUT_PATH}")

endfunction()

function (compile_shader_all_types SHADER_NAME TYPE PLATFORM)
    # Разные примечания
    # OpenGL и OpenGL ES - устаревшие графические библиотеки, поэтому я придержусь только последней версии

    string(TOLOWER "${PLATFORM}" p)

    # DirectX 11 и DirectX 12. Только для Windows
    if (p STREQUAL "windows")
        __compile_shader("${SHADER_NAME}" "${TYPE}" "${p}" s_5_0 dx11)

        __compile_shader("${SHADER_NAME}" "${TYPE}" "${p}" s_6_0 dx12)
    endif()

    # Vulkan и WebGPU. Windows, Linux(и Android), а также AssemblyJS. Вообщем, везде
    # Однако отсутствует только в WebGL и платофрмах Apple
    if (NOT p STREQUAL "ios" AND NOT p STREQUAL "osx" AND NOT p STREQUAL "webgl")
        __compile_shader("${SHADER_NAME}" "${TYPE}" "${p}" spirv vulkan)
    endif()

    # OpenGL. Тоже, что и с Vulkan, только кроме Android
    if (NOT p STREQUAL "ios" AND NOT p STREQUAL "osx" AND NOT p STREQUAL "asmjs" AND NOT p STREQUAL "webgl" AND NOT p STREQUAL "android")
        # shaderc слепо преобразует свой язык в GLSL
        # Но строго с профилем <150

        # ПОЕТОМУ ЕСЛИ ЧТОТА НИ РАБОТАЕТ
        # Нада профиль 150
        # UDP: 150 профиль пропал из bgfx
         __compile_shader("${SHADER_NAME}" "${TYPE}" "${p}" 440 opengl)
        #__compile_shader("${SHADER_NAME}" "${TYPE}" "${p}" 150 opengl)
    endif()  

    # OpenGL ES. Вроде только Android и вебе (WebGL)
    if (p STREQUAL "android")
        # А используется ли в iOS?
        # Прочем вряд ли уже давно
        __compile_shader("${SHADER_NAME}" "${TYPE}" "${p}" 310_es opengl_es)
    endif()
    # WebGL. Оно основано только на OpenGL ES 3
    if (p STREQUAL "webgl" OR p STREQUAL "asmjs")
        __compile_shader("${SHADER_NAME}" "${TYPE}" "${p}" 300_es opengl_es)
    endif()

    # Системы Apple. У них используется только metal
    if (p STREQUAL "ios" OR p STREQUAL "osx")
        __compile_shader("${SHADER_NAME}" "${TYPE}" "${p}" metal metal)
    endif()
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
find_package(RmlUi REQUIRED)

target_link_libraries(tinygltf INTERFACE nlohmann_json::nlohmann_json)


compile_shader_all_types(vs_simple vertex "${CMAKE_SYSTEM_NAME}")
compile_shader_all_types(vs_2d_simple vertex "${CMAKE_SYSTEM_NAME}")
compile_shader_all_types(vs_3d_simple vertex "${CMAKE_SYSTEM_NAME}")
compile_shader_all_types(vs_3d_simple1 vertex "${CMAKE_SYSTEM_NAME}")
compile_shader_all_types(fs_simple fragment "${CMAKE_SYSTEM_NAME}")
compile_shader_all_types(fs_3d_light fragment "${CMAKE_SYSTEM_NAME}")
compile_shader_all_types(fs_post fragment "${CMAKE_SYSTEM_NAME}")
compile_shader_all_types(fs_transparency fragment "${CMAKE_SYSTEM_NAME}")
compile_shader_all_types(fs_depth_only fragment "${CMAKE_SYSTEM_NAME}")
compile_shader_all_types(fs_ao fragment "${CMAKE_SYSTEM_NAME}")
compile_shader_all_types(fs_aobl fragment "${CMAKE_SYSTEM_NAME}")
compile_shader_all_types(fs_final fragment "${CMAKE_SYSTEM_NAME}")
compile_shader_all_types(fs_upsample fragment "${CMAKE_SYSTEM_NAME}")
compile_shader_all_types(fs_downsample fragment "${CMAKE_SYSTEM_NAME}")
compile_shader_all_types(fs_blur fragment "${CMAKE_SYSTEM_NAME}")
compile_shader_all_types(fs_brightpass fragment "${CMAKE_SYSTEM_NAME}")
compile_shader_all_types(fs_rmlui fragment "${CMAKE_SYSTEM_NAME}")
compile_shader_all_types(vs_rmlui vertex "${CMAKE_SYSTEM_NAME}")
message(STATUS "Platform: ${CMAKE_SYSTEM_NAME}")

get_property(GENERATED_SHADERS GLOBAL PROPERTY GLOBAL_GENERATED_SHADERS)
add_custom_target(shaders DEPENDS ${GENERATED_SHADERS})

link_directories("${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/cmake")

add_executable(mpclient 
    client/client_ver2.cpp
)
add_dependencies(mpclient shaders)

target_compile_definitions(mpclient PRIVATE 
    $<$<CONFIG:Debug>:BX_CONFIG_DEBUG=1>
    $<$<NOT:$<CONFIG:Debug>>:BX_CONFIG_DEBUG=0>
    CLIENT
    ARCH_${architecture}
)

target_include_directories(mpclient PRIVATE client engine
    "${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/cmake-build/_deps/bgfx-src/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/cmake-build/_deps/bx-src/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/bgfx.cmake/cmake-build/_deps/bimg-src/include"
)

# Эта инструкция полностью снимает все ограничения компилятора, что очень важно для sol2
target_compile_options(mpclient PRIVATE -Wa,-mbig-obj)

target_link_libraries(mpclient PRIVATE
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
    RmlUi::RmlUi
)

add_executable(mpserver server/main.cpp)
target_include_directories(mpserver PRIVATE)
target_compile_options(mpserver PRIVATE -Wa,-mbig-obj)
target_link_libraries(mpserver PRIVATE
    stdc++exp
    enet ws2_32 winmm
    glm::glm
    tinygltf
    magic_enum
    Jolt::Jolt
    sol2::sol2
    PkgConfig::LUAJIT
)
target_compile_definitions(mpserver PRIVATE SERVER ARCH_${architecture})







if(NOT CMAKE_BUILD_TYPE)
    message(STATUS "Warning: You didnt set a build type but if you want set a debug use the '-DCMAKE_BUILD_TYPE=Debug' flag")
else()
    message(STATUS "Info: Build type is a ${CMAKE_BUILD_TYPE}")
endif()

string(TOUPPER "${CMAKE_BUILD_TYPE}" uppercase_CMAKE_BUILD_TYPE)

#Дебаг
if(uppercase_CMAKE_BUILD_TYPE STREQUAL "DEBUG")
    if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        # Полностью должно отключить
        # 1. Оптимизацию
        # 2. fno-inline - убирает встраивание функций

        # А также:
        # 1. Сборка включает лог всех возможных ошибок
        # 2. А также должен помочь в дебаге(gdb, drmingw, или ещё что-то)

        add_compile_options(-g -O0 -fno-inline -fno-omit-frame-pointer)
        add_link_options(-g)

        add_compile_options(-Wall -Wextra -Wpedantic)
        
        # На практике такая сборка в разы тяжелее, чем с оптмизацией, почему-тов
    endif()
else()
    if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(-O3 -march=native -ffunction-sections -fdata-sections)
        add_link_options(-Wl,--gc-sections)
        
        if (architecture MATCHES "X86_64")
            add_compile_options(-mfma -mavx2)
        endif()

        if(uppercase_CMAKE_BUILD_TYPE STREQUAL "RELWITHDEBINFO")
            add_compile_options(-g -fno-omit-frame-pointer)
        else()
            add_compile_definitions(NDEBUG)
            add_link_options(-s)
        endif()

        include(CheckIPOSupported)
        check_ipo_supported(RESULT lto_supported)
        if(lto_supported)
            set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)
        endif()
    endif()
endif()