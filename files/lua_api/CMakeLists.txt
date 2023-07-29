if (NOT DEFINED OPENMW_RESOURCES_ROOT)
    return()
endif()

set(LUA_API_FILES
    README.md
    coroutine.doclua
    global.doclua
    math.doclua
    string.doclua
    table.doclua
    openmw/async.lua
    openmw/core.lua
    openmw/nearby.lua
    openmw/self.lua
    openmw/ui.lua
    openmw/util.lua
    openmw/world.lua
    openmw/types.lua
    openmw/postprocessing.lua
    openmw/debug.lua
)

set(TYPES_FOLDER "${CMAKE_CURRENT_SOURCE_DIR}/openmw/types")

file(GLOB LUA_FILES "${TYPES_FOLDER}/*.lua")

set(COMBINED_CONTENT "")

foreach(LUA_FILE ${LUA_FILES})
    file(READ ${LUA_FILE} CONTENT)

    string(REPLACE "return nil" "" CONTENT "${CONTENT}")

    set(COMBINED_CONTENT "${COMBINED_CONTENT}\n${CONTENT}")
endforeach()

set(COMBINED_CONTENT "${COMBINED_CONTENT}\nreturn nil")

file(WRITE "${CMAKE_CURRENT_SOURCE_DIR}/openmw/types.lua" "${COMBINED_CONTENT}")

foreach (f ${LUA_API_FILES})
    copy_resource_file("${CMAKE_CURRENT_SOURCE_DIR}/${f}" "${OPENMW_RESOURCES_ROOT}" "resources/lua_api/${f}")
endforeach (f)

file(REMOVE "${CMAKE_CURRENT_SOURCE_DIR}/openmw/types.lua")
