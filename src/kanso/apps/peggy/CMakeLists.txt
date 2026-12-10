kanso_port_program(Peggy
	OUTPUT_NAME Peggy
)

set(_peggy_dirs
	${CMAKE_CURRENT_SOURCE_DIR}/src
)
target_include_directories(kanso_port_Peggy PRIVATE ${_peggy_dirs})
if(TARGET Peggy)
	target_include_directories(Peggy PRIVATE ${_peggy_dirs})
endif()
