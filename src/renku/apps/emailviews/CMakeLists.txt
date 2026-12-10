renku_port_program(EmailViews
	OUTPUT_NAME EmailViews
)

set(_emailviews_dirs
	${CMAKE_CURRENT_SOURCE_DIR}/reader
)
target_include_directories(renku_port_EmailViews PRIVATE ${_emailviews_dirs})
if(TARGET EmailViews)
	target_include_directories(EmailViews PRIVATE ${_emailviews_dirs})
endif()
