# FastTraX and TraX. The find library and the regex engine compile into each
# program. Each program also compiles its Tracker add-on (AddOn.cpp).

set(_trax_shared
	${CMAKE_CURRENT_SOURCE_DIR}/Common/Support
	${CMAKE_CURRENT_SOURCE_DIR}/Common/UI
	${CMAKE_CURRENT_SOURCE_DIR}/FindLib/findlib
	${CMAKE_CURRENT_SOURCE_DIR}/FindLib/findutils
	${CMAKE_CURRENT_SOURCE_DIR}/FindLib/lib
	${CMAKE_CURRENT_SOURCE_DIR}/FRegex/source
	${CMAKE_CURRENT_SOURCE_DIR}/FRegex/lib
)

kanso_port_program(FastTraX
	OUTPUT_NAME FastTraX
	DEFINES _GNU_SOURCE
	EXCLUDE
		TraxSource/main/AddOn.cpp
		TraxSource/main/FindLibThread.cpp
		TraxSource/main/Init.cpp
		TraxSource/main/Trax.cpp
		TraxSource/UIMain/FolderPanel.cpp
		TraxSource/UIMain/JoinPanel.cpp
		TraxSource/UIMain/OptionsPanel.cpp
		TraxSource/UIMain/PredicatePanel.cpp
		TraxSource/UIMain/TraxWindow.cpp
)
target_include_directories(kanso_port_FastTraX PRIVATE
	${_trax_shared}
	${CMAKE_CURRENT_SOURCE_DIR}/FastTrax/main
	${CMAKE_CURRENT_SOURCE_DIR}/FastTrax/UIMain
	${HAIKU_SOURCE_DIR}/headers/os
)
if(TARGET FastTraX)
	target_include_directories(FastTraX PRIVATE
		${_trax_shared}
		${CMAKE_CURRENT_SOURCE_DIR}/FastTrax/main
		${CMAKE_CURRENT_SOURCE_DIR}/FastTrax/UIMain
		${HAIKU_SOURCE_DIR}/headers/os
	)
endif()

kanso_port_program(TraX
	OUTPUT_NAME TraX
	DEFINES _GNU_SOURCE
	EXCLUDE
		FastTrax/main/AddOn.cpp
		FastTrax/main/FastTrax.cpp
		FastTrax/main/FindLibThread.cpp
		FastTrax/UIMain/FastTraxWindow.cpp
)
target_include_directories(kanso_port_TraX PRIVATE
	${_trax_shared}
	${CMAKE_CURRENT_SOURCE_DIR}/TraxSource/main
	${CMAKE_CURRENT_SOURCE_DIR}/TraxSource/UIMain
	${HAIKU_SOURCE_DIR}/headers/os
)
if(TARGET TraX)
	target_include_directories(TraX PRIVATE
		${_trax_shared}
		${CMAKE_CURRENT_SOURCE_DIR}/TraxSource/main
		${CMAKE_CURRENT_SOURCE_DIR}/TraxSource/UIMain
		${HAIKU_SOURCE_DIR}/headers/os
	)
endif()
