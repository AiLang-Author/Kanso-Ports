# Client, server, and the input_server device and filter.
set(_remote_dirs
	${CMAKE_CURRENT_SOURCE_DIR}/RCClient
	${CMAKE_CURRENT_SOURCE_DIR}/RCServer
	${CMAKE_CURRENT_SOURCE_DIR}/RCInputDevice
	${CMAKE_CURRENT_SOURCE_DIR}/RCInputFilter
	${CMAKE_CURRENT_SOURCE_DIR}/Shared
)

kanso_port_program(RCClient
	OUTPUT_NAME RCClient
	EXCLUDE
		RCServer/InputListener.cpp
		RCServer/InputServer.cpp
		RCServer/Main.cpp
		RCServer/Preferences.cpp
		RCServer/ScreenListener.cpp
		RCServer/ScreenServer.cpp
		RCServer/ScreenShot.cpp
		RCInputDevice/dbout.cpp
		RCInputDevice/RCInputDevice.cpp
		RCInputFilter/RCInputFilter.cpp
)
target_include_directories(kanso_port_RCClient PRIVATE ${_remote_dirs})
if(TARGET RCClient)
	target_include_directories(RCClient PRIVATE ${_remote_dirs})
endif()

kanso_port_program(RCServer
	OUTPUT_NAME RCServer
	EXCLUDE
		RCClient/ClientApp.cpp
		RCClient/ClientView.cpp
		RCClient/ClientWin.cpp
		RCClient/ControlWindow.cpp
		RCClient/InputClient.cpp
		RCClient/Main.cpp
		RCClient/PixelRateCalculator.cpp
		RCClient/ScreenClient.cpp
		RCInputDevice/dbout.cpp
		RCInputDevice/RCInputDevice.cpp
		RCInputFilter/RCInputFilter.cpp
)
target_include_directories(kanso_port_RCServer PRIVATE ${_remote_dirs})
if(TARGET RCServer)
	target_include_directories(RCServer PRIVATE ${_remote_dirs})
endif()

kanso_port_addon(RCInputDevice
	KIND devices
	OUTPUT_NAME RCInputDevice
	SOURCES
		RCInputDevice/dbout.cpp
		RCInputDevice/RCInputDevice.cpp
		Shared/ClientIO.cpp
		Shared/Password.cpp
		Shared/proto.cpp
	INCLUDES ${_remote_dirs}
)

kanso_port_addon(RCInputFilter
	KIND filters
	OUTPUT_NAME RCInputFilter
	SOURCES
		RCInputFilter/RCInputFilter.cpp
		Shared/ClientIO.cpp
		Shared/Password.cpp
		Shared/proto.cpp
	INCLUDES ${_remote_dirs}
)
