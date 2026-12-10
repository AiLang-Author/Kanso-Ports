# Makefile sources live under V0.5.2BeBuilder and Kernel.
# The older editor and the add-on tree are not the recipe build.
renku_port_program(BeBuilder
	OUTPUT_NAME BeBuilder
)

set(_bebuilder_dirs
	${CMAKE_CURRENT_SOURCE_DIR}/V0.5.2BeBuilder
	${CMAKE_CURRENT_SOURCE_DIR}/V0.5.2BeBuilder/CodeGenerator
	${CMAKE_CURRENT_SOURCE_DIR}/V0.5.2BeBuilder/Component
	${CMAKE_CURRENT_SOURCE_DIR}/V0.5.2BeBuilder/PropertyEditor
	${CMAKE_CURRENT_SOURCE_DIR}/Kernel
)
target_include_directories(renku_port_BeBuilder PRIVATE ${_bebuilder_dirs})
if(TARGET BeBuilder)
	target_include_directories(BeBuilder PRIVATE ${_bebuilder_dirs})
endif()
