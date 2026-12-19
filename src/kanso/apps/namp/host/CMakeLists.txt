cmake_minimum_required(VERSION 3.25)
project(namp-host LANGUAGES C CXX)

# NAMp Rations is the pedalboard Kasen hosts. Upstream paints with Cairo and
# embeds an X11 window. This host forces the Haiku SDK layout (Contents/
# x86_64-haiku) and the BView plug view in haiku/platform. The Cairo canvas
# stays; the view blits that surface.

if(NOT NAMP_DIR)
	message(FATAL_ERROR "NAMP_DIR is not set")
endif()
if(NOT VST3_SDK_DIR)
	message(FATAL_ERROR "VST3_SDK_DIR is not set")
endif()
if(NOT KANSO_SRC OR NOT KANSO_BUILD)
	message(FATAL_ERROR "KANSO_SRC and KANSO_BUILD are required")
endif()
if(NOT EXISTS "${NAMP_DIR}/products/rations/CMakeLists.txt")
	message(FATAL_ERROR "NAMP_DIR is not a NAMp-rations checkout")
endif()
if(NOT EXISTS "${VST3_SDK_DIR}/public.sdk/source/vst/hosting/module_haiku.cpp")
	message(FATAL_ERROR "VST3_SDK_DIR is not VST3-renku")
endif()

set(_plugview "${NAMP_DIR}/core/platform/plugview.h")
file(READ "${_plugview}" _plugview_text)
if(NOT _plugview_text MATCHES "HaikuCairoPlugView")
	execute_process(
		COMMAND patch -p1 --forward
			--input=${CMAKE_CURRENT_SOURCE_DIR}/../patches/haiku-plugview.patch
		WORKING_DIRECTORY "${NAMP_DIR}"
		RESULT_VARIABLE _namp_patch)
	if(NOT _namp_patch EQUAL 0)
		message(FATAL_ERROR "NAMp Haiku patch failed (${_namp_patch})")
	endif()
endif()

set(HAIKU ON CACHE BOOL "Kasen loads Contents/x86_64-haiku" FORCE)
set(SMTG_CREATE_MODULE_INFO OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VSTGUI_SUPPORT OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VST3_HOSTING_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_ENABLE_VST3_PLUGIN_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SMTG_RUN_VST_VALIDATOR OFF CACHE BOOL "" FORCE)
set(SMTG_CREATE_PLUGIN_LINK OFF CACHE BOOL "" FORCE)
set(VST3_SDK_DIR "${VST3_SDK_DIR}" CACHE PATH "" FORCE)
set(NAMP_HAIKU_VIEW_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../haiku")

include_directories(BEFORE
	${KANSO_SRC}/libs/include
	${KANSO_SRC}/libs/include/flat
	${KANSO_SRC}/kits/support
	${KANSO_SRC}/kits/app
	${KANSO_SRC}/kits/interface
	${KANSO_SRC}/kits/storage
	${KANSO_SRC}/kits/locale
	${KANSO_SRC}/kits/shared
	${KANSO_SRC}/kits/translation
	${KANSO_SRC}/kits/tracker
	${KANSO_SRC}/kits/media
	${KANSO_SRC}/libs/libkanso
)
add_compile_options(-Wno-multichar -fPIC)
# __linux__ is also defined on this host, and fplatform.h tests it before
# __HAIKU__, so SMTG_OS_HAIKU stays 0. NAMP_HAIKU_VIEW is the switch plugview.h
# uses to pick the BView canvas.
add_compile_definitions(__HAIKU__ NAMP_HAIKU_VIEW)

function(namp_import name path kind)
	if(NOT EXISTS "${path}")
		message(FATAL_ERROR "NAMp: missing ${kind} library ${path}")
	endif()
	if(NOT TARGET ${name})
		add_library(${name} ${kind} IMPORTED GLOBAL)
		set_target_properties(${name} PROPERTIES IMPORTED_LOCATION "${path}")
	endif()
endfunction()
namp_import(be ${KANSO_BUILD}/kanso-lib/libbe.so SHARED)

add_subdirectory("${NAMP_DIR}" namp)
