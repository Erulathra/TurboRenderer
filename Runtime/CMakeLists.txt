set(RUNTIME_TARGET_NAME Turbo)

add_executable(${RUNTIME_TARGET_NAME} main.cpp)
target_link_libraries(${RUNTIME_TARGET_NAME} TurboEngine)

# Symlink Content
add_custom_command(
   TARGET ${RUNTIME_TARGET_NAME} POST_BUILD
   COMMAND ${CMAKE_COMMAND} -E create_symlink
   ${CMAKE_SOURCE_DIR}/Content
   ${CMAKE_CURRENT_BINARY_DIR}/Content
)