cmake_minimum_required(VERSION 3.20)
project(PemuOS_interface LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Chemin vers NRL (on ne touche jamais à son code, on l'utilise juste)
# Changeable avec : cmake -B build -DNRL_DIR=/autre/chemin
set(NRL_DIR "$ENV{HOME}/NRL" CACHE PATH "Chemin vers la Node Rendering Library")

# Build NRL dans build/nrl, sans compiler son exemple
add_subdirectory(${NRL_DIR} ${CMAKE_BINARY_DIR}/nrl EXCLUDE_FROM_ALL)

file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/src/*.cpp")
add_executable(pemuos_interface ${APP_SOURCES})
target_link_libraries(pemuos_interface PRIVATE nrl)
target_compile_options(pemuos_interface PRIVATE -Wall -Wextra -Wno-missing-field-initializers)

# Copie les assets de CE projet à côté de l'exécutable
add_custom_command(TARGET pemuos_interface POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${PROJECT_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:pemuos_interface>/assets
)
