kanso_port_program(BeFAR
	OUTPUT_NAME BeFAR
)

set(_befar_dirs
	${CMAKE_CURRENT_SOURCE_DIR}/ArcPanel
	${CMAKE_CURRENT_SOURCE_DIR}/BazaLib
	${CMAKE_CURRENT_SOURCE_DIR}/BF_GUI
	${CMAKE_CURRENT_SOURCE_DIR}/Experimental
	${CMAKE_CURRENT_SOURCE_DIR}/FilesPanel
	${CMAKE_CURRENT_SOURCE_DIR}/FtpPanel
	${CMAKE_CURRENT_SOURCE_DIR}/ImageViewer
	${CMAKE_CURRENT_SOURCE_DIR}/Search
	${CMAKE_CURRENT_SOURCE_DIR}/TextViewer
)
target_include_directories(kanso_port_BeFAR PRIVATE ${_befar_dirs})
if(TARGET BeFAR)
	target_include_directories(BeFAR PRIVATE ${_befar_dirs})
endif()
