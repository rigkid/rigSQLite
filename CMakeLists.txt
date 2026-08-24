file(READ "${CMAKE_CURRENT_LIST_DIR}/pack.json" PACK_JSON)
string(JSON PACK_NAME GET "${PACK_JSON}" name)

add_library(${PACK_NAME} STATIC
	src/rigSQLite.cpp
	src/rigSQLite.h
	src/SqliteDb.cpp
	src/SqliteDb.h
	third_party/sqlite/sqlite3.c
)
target_link_libraries(${PACK_NAME} PUBLIC rigkit)
target_include_directories(${PACK_NAME} PRIVATE
	${CMAKE_CURRENT_LIST_DIR}/third_party/sqlite
)
target_include_directories(${PACK_NAME} PUBLIC
	$<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/src>
)
target_compile_definitions(${PACK_NAME} PRIVATE
	SQLITE_THREADSAFE=0
	SQLITE_OMIT_LOAD_EXTENSION
	SQLITE_DQS=0
)
if(MSVC)
	set_source_files_properties(third_party/sqlite/sqlite3.c PROPERTIES COMPILE_FLAGS "/W0")
else()
	set_source_files_properties(third_party/sqlite/sqlite3.c PROPERTIES COMPILE_FLAGS "-w")
endif()
if(UNIX AND NOT APPLE)
	target_link_libraries(${PACK_NAME} PRIVATE m)
endif()
message(STATUS "Configured pack: ${PACK_NAME}")
