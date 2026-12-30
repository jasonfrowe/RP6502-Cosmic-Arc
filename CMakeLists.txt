cmake_minimum_required(VERSION 3.28)

include(${CMAKE_CURRENT_LIST_DIR}/tools/rp6502.cmake)

project(CosmicArc C CXX ASM)

add_executable(CosmicArc)
rp6502_asset(CosmicArc 0x10000 images/MainScreen_tiles.bin)
rp6502_asset(CosmicArc 0x13EC0 images/MainScreen_map.bin)
rp6502_asset(CosmicArc 0x14370 images/Mothership_map.bin)
rp6502_asset(CosmicArc 0x14820 images/laser.bin)
rp6502_asset(CosmicArc 0x15820 images/Asteroid.bin)
rp6502_asset(CosmicArc 0x15A20 images/beasties.bin)
rp6502_asset(CosmicArc 0x16420 images/lander.bin)
rp6502_asset(CosmicArc 0x17220 images/beam.bin)
rp6502_asset(CosmicArc help src/help.txt)
rp6502_asset(CosmicArc COSMIC1.BIN music/COSMIC1.BIN)
rp6502_asset(CosmicArc COSMIC2.BIN music/COSMIC2.BIN)

rp6502_executable(CosmicArc
    DATA file 
    RESET file
)

rp6502_web(CosmicArc)

# For size, at link time too: with LTO that is where the code is generated.
target_compile_options(CosmicArc PRIVATE -Os)
target_link_options(CosmicArc PRIVATE -Os)

target_sources(CosmicArc PRIVATE
    src/main.c
    src/menus.c
    src/starfield.c
    src/mothership.c
    src/laser.c
    src/asteroid.c
    src/beasties.c
    src/score.c
    src/input.c
    src/opl.c
    src/sound.c
    src/instruments.c
    src/lander.c
    src/defense.c
)

target_compile_definitions(CosmicArc PRIVATE USE_NATIVE_OPL2)

add_executable(GamepadMapper)
rp6502_executable(GamepadMapper
    DATA file
    RESET file
)

# For size, at link time too: with LTO that is where the code is generated.
target_compile_options(GamepadMapper PRIVATE -Os)
target_link_options(GamepadMapper PRIVATE -Os)

target_sources(GamepadMapper PRIVATE
    src/gamepad_mapper.c
    src/input.c
)
