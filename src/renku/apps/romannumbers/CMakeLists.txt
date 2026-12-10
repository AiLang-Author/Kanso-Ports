kanso_port_program(RomanNumbers
	OUTPUT_NAME RomanNumbers
)

set(_romannumbers_dirs
	${CMAKE_CURRENT_SOURCE_DIR}/SRC
)
target_include_directories(kanso_port_RomanNumbers PRIVATE ${_romannumbers_dirs})
if(TARGET RomanNumbers)
	target_include_directories(RomanNumbers PRIVATE ${_romannumbers_dirs})
endif()
