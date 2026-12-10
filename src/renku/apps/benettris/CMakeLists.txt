kanso_port_program(BeNetTris
	OUTPUT_NAME BeNetTris
)

set(_benettris_dirs
	${CMAKE_CURRENT_SOURCE_DIR}/Application
	${CMAKE_CURRENT_SOURCE_DIR}/ColorMenuItem
	${CMAKE_CURRENT_SOURCE_DIR}/Debug
	${CMAKE_CURRENT_SOURCE_DIR}/Fenetres
	${CMAKE_CURRENT_SOURCE_DIR}/FieldClasses
	${CMAKE_CURRENT_SOURCE_DIR}/Network
	${CMAKE_CURRENT_SOURCE_DIR}/Preferences
	${CMAKE_CURRENT_SOURCE_DIR}/Share
	${CMAKE_CURRENT_SOURCE_DIR}/Views
)
target_include_directories(kanso_port_BeNetTris PRIVATE ${_benettris_dirs})
if(TARGET BeNetTris)
	target_include_directories(BeNetTris PRIVATE ${_benettris_dirs})
endif()
