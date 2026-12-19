# Kasen (歌仙) 0.7.0, a multitrack DAW.
# Sources: https://github.com/rations/kasen
#   943ab796d9d32b35137fa7774b0ac7774b1856f6
# VST3 SDK, linked statically (build only):
#   https://github.com/rations/VST3-renku
#   320c8ae93cac96ccc226e2ee1c7d1c00b51b3632
# LV2 hosting, linked statically (lilv, zix, serd, sord, sratom):
#   https://github.com/rations/LV2-renku
#   010b8c4359e15c653c8110d6b8b882a362af6e7b
# The Media Kit backend is built in. JACK, Wine, and vstbridge are not
# required to build or start Kasen.

if(NOT KASEN_VST3_DIR)
	foreach(cand "$ENV{HOME}/kanso-audio/VST3-renku" "$ENV{HOME}/VST3-renku")
		if(EXISTS "${cand}/vst3sdk/public.sdk/source/vst/hosting/module.cpp")
			set(KASEN_VST3_DIR "${cand}")
			break()
		endif()
	endforeach()
endif()
set(KASEN_VST3_DIR "${KASEN_VST3_DIR}" CACHE PATH
	"VST3-renku checkout. The SDK is linked into Kasen; it is not installed.")
if(NOT EXISTS "${KASEN_VST3_DIR}/vst3sdk/public.sdk/source/vst/hosting/module.cpp")
	message(FATAL_ERROR
		"Kasen needs VST3-renku. Clone https://github.com/rations/VST3-renku "
		"and set KASEN_VST3_DIR.")
endif()
set(VST3 "${KASEN_VST3_DIR}/vst3sdk")

if(NOT KASEN_LV2_STAGE)
	foreach(cand "$ENV{HOME}/kanso-audio/LV2-renku/build/stage"
			"$ENV{HOME}/LV2-renku/build/stage")
		if(EXISTS "${cand}/lib/pkgconfig/lilv-0.pc")
			set(KASEN_LV2_STAGE "${cand}")
			break()
		endif()
	endforeach()
endif()
set(KASEN_LV2_STAGE "${KASEN_LV2_STAGE}" CACHE PATH
	"LV2-renku static prefix (meson --default-library=static, then install).")
if(NOT EXISTS "${KASEN_LV2_STAGE}/lib/pkgconfig/lilv-0.pc")
	message(FATAL_ERROR
		"Kasen needs the LV2-renku static stage. From an LV2-renku checkout: "
		"make stack  (lilv tools disabled if sndfile.pc is unavailable). "
		"Then set KASEN_LV2_STAGE to build/stage.")
endif()

execute_process(
	COMMAND ${CMAKE_COMMAND} -E env
		"PKG_CONFIG_PATH=${KASEN_LV2_STAGE}/lib/pkgconfig"
		pkg-config --cflags lilv-0 zix-0 lv2
	OUTPUT_VARIABLE KASEN_LV2_CFLAGS
	OUTPUT_STRIP_TRAILING_WHITESPACE
	RESULT_VARIABLE KASEN_LV2_CFLAGS_RC)
execute_process(
	COMMAND ${CMAKE_COMMAND} -E env
		"PKG_CONFIG_PATH=${KASEN_LV2_STAGE}/lib/pkgconfig"
		pkg-config --static --libs lilv-0 zix-0
	OUTPUT_VARIABLE KASEN_LV2_LIBS
	OUTPUT_STRIP_TRAILING_WHITESPACE
	RESULT_VARIABLE KASEN_LV2_LIBS_RC)
if(NOT KASEN_LV2_CFLAGS_RC EQUAL 0 OR NOT KASEN_LV2_LIBS_RC EQUAL 0)
	message(FATAL_ERROR "pkg-config failed for the LV2-renku stage")
endif()

separate_arguments(KASEN_LV2_CFLAGS UNIX_COMMAND "${KASEN_LV2_CFLAGS}")
separate_arguments(KASEN_LV2_LIBS UNIX_COMMAND "${KASEN_LV2_LIBS}")
set(KASEN_LV2_INCLUDES)
set(KASEN_LV2_DEFINES)
foreach(flag IN LISTS KASEN_LV2_CFLAGS)
	if(flag MATCHES "^-I(.*)")
		list(APPEND KASEN_LV2_INCLUDES "${CMAKE_MATCH_1}")
	elseif(flag MATCHES "^-D(.*)")
		list(APPEND KASEN_LV2_DEFINES "${CMAKE_MATCH_1}")
	endif()
endforeach()

find_package(PkgConfig REQUIRED)
pkg_check_modules(KASEN_GLIB REQUIRED glib-2.0 gobject-2.0 gio-2.0)
pkg_check_modules(KASEN_SAMPLERATE REQUIRED samplerate)

if(NOT KASEN_DEP_PREFIX)
	set(KASEN_DEP_PREFIX "$ENV{HOME}/kanso-audio/host-prefix")
endif()
set(KASEN_DEP_PREFIX "${KASEN_DEP_PREFIX}" CACHE PATH
	"Optional prefix with sndfile.h when the system header is absent.")
find_path(KASEN_SNDFILE_INCLUDE sndfile.h
	PATHS "${KASEN_DEP_PREFIX}/usr/include" /usr/include
	REQUIRED)
# The system has the runtime soname. The unversioned libsndfile.so from the
# extracted dev package is a dangling relative symlink, so name it directly.
set(KASEN_SNDFILE_LIB "")
foreach(cand
		/usr/lib/x86_64-linux-gnu/libsndfile.so
		/lib/x86_64-linux-gnu/libsndfile.so
		/usr/lib/x86_64-linux-gnu/libsndfile.so.1
		/lib/x86_64-linux-gnu/libsndfile.so.1)
	if(EXISTS "${cand}")
		set(KASEN_SNDFILE_LIB "${cand}")
		break()
	endif()
endforeach()
if(KASEN_SNDFILE_LIB STREQUAL "")
	message(FATAL_ERROR "Kasen needs libsndfile.so.1")
endif()

# SDK objects the upstream Makefile compiles itself. They are not inside
# sdk_hosting. module_haiku.cpp is added to Kasen so it sees the kit headers.
set(KASEN_SDK_UNITS
	"${VST3}/public.sdk/source/vst/hosting/plugprovider.cpp"
	"${VST3}/public.sdk/source/common/memorystream.cpp")

function(kasen_static_sdk name)
	cmake_parse_arguments(SDK "" "" "SOURCES;LIBS" ${ARGN})
	add_library(${name} STATIC ${SDK_SOURCES})
	target_include_directories(${name} PRIVATE "${VST3}")
	target_compile_definitions(${name} PRIVATE RELEASE=1)
	target_compile_options(${name} PRIVATE -fPIC -w)
	set_target_properties(${name} PROPERTIES
		CXX_STANDARD 17
		CXX_STANDARD_REQUIRED ON
		POSITION_INDEPENDENT_CODE ON
		EXCLUDE_FROM_ALL TRUE)
	if(SDK_LIBS)
		target_link_libraries(${name} PUBLIC ${SDK_LIBS})
	endif()
endfunction()

kasen_static_sdk(kasen_vst3_base SOURCES
	"${VST3}/base/source/baseiids.cpp"
	"${VST3}/base/source/fbuffer.cpp"
	"${VST3}/base/source/fdebug.cpp"
	"${VST3}/base/source/fdynlib.cpp"
	"${VST3}/base/source/fobject.cpp"
	"${VST3}/base/source/fstreamer.cpp"
	"${VST3}/base/source/fstring.cpp"
	"${VST3}/base/source/timer.cpp"
	"${VST3}/base/source/updatehandler.cpp"
	"${VST3}/base/thread/source/fcondition.cpp"
	"${VST3}/base/thread/source/flock.cpp")
kasen_static_sdk(kasen_vst3_plug SOURCES
	"${VST3}/pluginterfaces/base/conststringtable.cpp"
	"${VST3}/pluginterfaces/base/coreiids.cpp"
	"${VST3}/pluginterfaces/base/funknown.cpp"
	"${VST3}/pluginterfaces/base/ustring.cpp")
kasen_static_sdk(kasen_vst3_common
	LIBS kasen_vst3_base kasen_vst3_plug
	SOURCES
	"${VST3}/public.sdk/source/common/commoniids.cpp"
	"${VST3}/public.sdk/source/common/commonstringconvert.cpp"
	"${VST3}/public.sdk/source/common/openurl.cpp"
	"${VST3}/public.sdk/source/common/readfile.cpp"
	"${VST3}/public.sdk/source/common/systemclipboard_linux.cpp"
	"${VST3}/public.sdk/source/common/systemclipboard_win32.cpp"
	"${VST3}/public.sdk/source/common/threadchecker_linux.cpp"
	"${VST3}/public.sdk/source/common/threadchecker_win32.cpp"
	"${VST3}/public.sdk/source/vst/vstpresetfile.cpp")
kasen_static_sdk(kasen_vst3_host
	LIBS kasen_vst3_common
	SOURCES
	"${VST3}/public.sdk/source/vst/hosting/connectionproxy.cpp"
	"${VST3}/public.sdk/source/vst/hosting/eventlist.cpp"
	"${VST3}/public.sdk/source/vst/hosting/hostclasses.cpp"
	"${VST3}/public.sdk/source/vst/hosting/module.cpp"
	"${VST3}/public.sdk/source/vst/hosting/parameterchanges.cpp"
	"${VST3}/public.sdk/source/vst/hosting/pluginterfacesupport.cpp"
	"${VST3}/public.sdk/source/vst/hosting/processdata.cpp"
	"${VST3}/public.sdk/source/vst/utility/stringconvert.cpp"
	"${VST3}/public.sdk/source/vst/vstinitiids.cpp"
	${KASEN_SDK_UNITS})

# The kit compile line puts -std=c++17 on every language. Last -std wins,
# so the C engine files name gnu99 on the source itself.
file(GLOB_RECURSE KASEN_C_SOURCES CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/*.c")
list(FILTER KASEN_C_SOURCES EXCLUDE REGEX "/jack_backend\\.c$")
set_source_files_properties(${KASEN_C_SOURCES}
	PROPERTIES COMPILE_FLAGS "-std=gnu99")

# VST3 headers typedef the same int8/int16 names as the VST2 ABI header.
# Only the VST3 translation units may see the SDK. The LV2 unit must not.
set_source_files_properties(
	"${CMAKE_CURRENT_SOURCE_DIR}/src/host/pluginhost.cpp"
	"${VST3}/public.sdk/source/vst/hosting/module_haiku.cpp"
	PROPERTIES
		INCLUDE_DIRECTORIES "${VST3}"
		COMPILE_DEFINITIONS "RELEASE=1"
		COMPILE_OPTIONS "-w")
set_source_files_properties(
	"${CMAKE_CURRENT_SOURCE_DIR}/src/host/pluginhost_lv2.cpp"
	PROPERTIES
		INCLUDE_DIRECTORIES "${KASEN_LV2_INCLUDES}"
		COMPILE_DEFINITIONS "${KASEN_LV2_DEFINES}")

kanso_port_program(Kasen
	RDEFS src/ui/Kasen.rdef
	PACKAGE_SUMMARY "Multitrack audio workstation"
	EXCLUDE jack_backend.c
	LIBS
		kanso_media
		kanso_midi
		kanso_tracker
		kasen_vst3_host
		${KASEN_GLIB_LINK_LIBRARIES}
		${KASEN_SAMPLERATE_LINK_LIBRARIES}
		${KASEN_SNDFILE_LIB}
		${KASEN_LV2_LIBS}
		pthread
		dl
		m)

set(KASEN_APP_INCLUDES
	"${CMAKE_CURRENT_SOURCE_DIR}/src"
	${KASEN_GLIB_INCLUDE_DIRS}
	${KASEN_SAMPLERATE_INCLUDE_DIRS}
	"${KASEN_SNDFILE_INCLUDE}")
foreach(kasen_target IN ITEMS Kasen kanso_port_Kasen)
	if(TARGET ${kasen_target})
		target_include_directories(${kasen_target} PRIVATE ${KASEN_APP_INCLUDES})
		target_compile_options(${kasen_target} PRIVATE -pthread)
		target_sources(${kasen_target} PRIVATE
			"${VST3}/public.sdk/source/vst/hosting/module_haiku.cpp")
	endif()
endforeach()

# Private copies of glib, sndfile, samplerate, and libstdc++. The guest
# image has none of the first three, and its libstdc++ stops at
# GLIBCXX_3.4.30. These host libraries need only glibc 2.38. $ORIGIN/../kasen
# is searched before /usr/lib. libbe and libkanso stay the guest copies.
if(TARGET Kasen)
	# Install rewrites the rpath. $ORIGIN/../.. is /usr/lib from the module,
	# so libbe and libkanso stay the guest copies. The bundle is first.
	set_target_properties(Kasen PROPERTIES
		INSTALL_RPATH "\$ORIGIN/../kasen;\$ORIGIN/../..")
	set_property(TARGET Kasen APPEND PROPERTY BUILD_RPATH "\$ORIGIN/../kasen")
	if(TARGET kanso_bin_Kasen)
		set_target_properties(kanso_bin_Kasen PROPERTIES
			INSTALL_RPATH "\$ORIGIN/../lib/kanso/apps")
	endif()
	set(KASEN_BUNDLE_DIR "${CMAKE_CURRENT_BINARY_DIR}/bundle")
	execute_process(
		COMMAND /usr/bin/python3
			"${CMAKE_CURRENT_SOURCE_DIR}/pack-hostlibs.py"
			"${KASEN_BUNDLE_DIR}"
		RESULT_VARIABLE KASEN_BUNDLE_RC
		ERROR_VARIABLE KASEN_BUNDLE_ERR)
	if(NOT KASEN_BUNDLE_RC EQUAL 0)
		message(FATAL_ERROR "Kasen host library bundle failed: ${KASEN_BUNDLE_ERR}")
	endif()
	file(GLOB KASEN_BUNDLE_LIBS "${KASEN_BUNDLE_DIR}/*")
	install(FILES ${KASEN_BUNDLE_LIBS}
		DESTINATION usr/lib/kanso/kasen
		COMPONENT kpac-kasen
		EXCLUDE_FROM_ALL)
endif()
