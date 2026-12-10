renku_port_program(VirtualBeLive
	OUTPUT_NAME VirtualBeLive
)

set(_vbl_dirs
	${CMAKE_CURRENT_SOURCE_DIR}/sources
	${CMAKE_CURRENT_SOURCE_DIR}/sources/interface
	${CMAKE_CURRENT_SOURCE_DIR}/sources/nodes
	${CMAKE_CURRENT_SOURCE_DIR}/sources/utils
)
target_include_directories(renku_port_VirtualBeLive PRIVATE ${_vbl_dirs})
if(TARGET VirtualBeLive)
	target_include_directories(VirtualBeLive PRIVATE ${_vbl_dirs})
endif()
