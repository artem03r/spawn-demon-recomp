set(_spawn_port_args
  TITLE "Spawn: In the Demon's Hand"
  OUTPUT_NAME spawn-recomp
  SOURCES
    ${PROJECT_SOURCE_DIR}/src/spawn.cpp
)

# Optional branding and frontend assets owned by release-ui; guarded so configure remains valid
# even if generated concurrently before assets land.
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/icon.png")
  list(APPEND _spawn_port_args ICON "${CMAKE_CURRENT_SOURCE_DIR}/icon.png")
endif()
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/icon.ico")
  list(APPEND _spawn_port_args ICON_ICO "${CMAKE_CURRENT_SOURCE_DIR}/icon.ico")
endif()
if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/launcher")
  list(APPEND _spawn_port_args LAUNCHER_DIR "${CMAKE_CURRENT_SOURCE_DIR}/launcher")
endif()

dreamcomp_add_port(spawn ${_spawn_port_args})
