kanso_port_program(Gloom3D
	OUTPUT_NAME Gloom3D
)

set(_gloom_dirs
	${CMAKE_CURRENT_SOURCE_DIR}/engine
	${CMAKE_CURRENT_SOURCE_DIR}/gloom
)
target_include_directories(kanso_port_Gloom3D PRIVATE ${_gloom_dirs})
if(TARGET Gloom3D)
	target_include_directories(Gloom3D PRIVATE ${_gloom_dirs})
endif()
