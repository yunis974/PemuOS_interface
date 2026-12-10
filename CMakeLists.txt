cmake_minimum_required(VERSION 3.20)
project(PemuOS_interface LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Debug par défaut (symboles -g, pas d'optimisation) ; Release : -DCMAKE_BUILD_TYPE=Release
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Type de build" FORCE)
endif()

# ---------------------------------------------------------------------------
# SDL3 : une seule, celle du système.
# NRL la trouve via pkg-config, nds_frontend via find_package(SDL3 CONFIG).
# On exige la config CMake ici : si elle manque, on échoue au lieu de laisser
# nds_frontend télécharger une deuxième SDL3.
# ---------------------------------------------------------------------------
find_package(SDL3 CONFIG REQUIRED)
message(STATUS "SDL3 système : ${SDL3_VERSION} (${SDL3_DIR})")

# ---------------------------------------------------------------------------
# NRL : sous-module git dans external/NRL
# Init après un clone : git submodule update --init --recursive
# Changeable avec : cmake -B build -DNRL_DIR=/autre/chemin
# ---------------------------------------------------------------------------
set(NRL_DIR "${PROJECT_SOURCE_DIR}/external/NRL" CACHE PATH "Chemin vers la Node Rendering Library")
add_subdirectory(${NRL_DIR} ${CMAKE_BINARY_DIR}/nrl EXCLUDE_FROM_ALL)

# ---------------------------------------------------------------------------
# nds_frontend : sous-module git dans external/nds_frontend
# Exécutable séparé pour l'instant (aucun lien avec pemuos_interface).
# ---------------------------------------------------------------------------
set(NDS_FRONTEND_DIR "${PROJECT_SOURCE_DIR}/external/nds_frontend")
add_subdirectory(${NDS_FRONTEND_DIR} ${CMAKE_BINARY_DIR}/nds_frontend)

# CONTOURNEMENT : nds_frontend/CMakeLists.txt utilise ${CMAKE_SOURCE_DIR}/src et
# ${CMAKE_SOURCE_DIR}/include. En sous-projet, CMAKE_SOURCE_DIR = racine de PemuOS,
# donc la cible se retrouve sans sources. On les rajoute ici sans toucher au
# sous-module. Le vrai correctif (dans nds_frontend) : remplacer CMAKE_SOURCE_DIR
# par CMAKE_CURRENT_SOURCE_DIR ; ce bloc devient alors inactif tout seul.
get_target_property(_nds_sources nds-frontend SOURCES)
if(NOT _nds_sources)
    file(GLOB_RECURSE _nds_sources CONFIGURE_DEPENDS "${NDS_FRONTEND_DIR}/src/*.c")
    target_sources(nds-frontend PRIVATE ${_nds_sources})
    target_include_directories(nds-frontend PRIVATE "${NDS_FRONTEND_DIR}/include")
endif()

# ---------------------------------------------------------------------------
# pemuos_interface
# ---------------------------------------------------------------------------
file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/src/*.cpp"
     "${PROJECT_SOURCE_DIR}/src/*.c")
add_executable(pemuos_interface ${APP_SOURCES})
target_include_directories(pemuos_interface PRIVATE "${PROJECT_SOURCE_DIR}/include")
target_link_libraries(pemuos_interface PRIVATE nrl nds_frontend)
target_compile_options(pemuos_interface PRIVATE -Wall -Wextra -Wno-missing-field-initializers)

# Copie les assets de CE projet à côté de l'exécutable
add_custom_command(TARGET pemuos_interface POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${PROJECT_SOURCE_DIR}/assets
        $<TARGET_FILE_DIR:pemuos_interface>/assets
)
