kanso_port_program(Globe
	OUTPUT_NAME Globe
)

set(_globe_dirs
	${CMAKE_CURRENT_SOURCE_DIR}/src
	${CMAKE_CURRENT_SOURCE_DIR}/src/Timer
	${CMAKE_CURRENT_SOURCE_DIR}/src/Tool
	${CMAKE_CURRENT_SOURCE_DIR}/src/ToolTip
	${CMAKE_CURRENT_SOURCE_DIR}/src/URLView
)
target_include_directories(kanso_port_Globe PRIVATE ${_globe_dirs})
if(TARGET Globe)
	target_include_directories(Globe PRIVATE ${_globe_dirs})
endif()

