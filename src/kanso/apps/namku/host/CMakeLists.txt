cmake_minimum_required(VERSION 3.25)
project(namku-host LANGUAGES C CXX)

# NAMku's own build turns the standalone app and the x86_64-haiku bundle
# layout on only when HAIKU is set. This host is Linux; the kits are Kanso's.
if(NOT NAMKU_DIR)
	message(FATAL_ERROR "NAMKU_DIR is not set")
endif()
if(NOT VST3_SDK_DIR)
	message(FATAL_ERROR "VST3_SDK_DIR is not set")
endif()
if(NOT KANSO_SRC OR NOT KANSO_BUILD)
	message(FATAL_ERROR "KANSO_SRC and KANSO_BUILD are required")
endif()

set(HAIKU ON CACHE BOOL "Build the RenkuOS NAMku targets" FORCE)
# moduleinfotool writes moduleinfo.json, then libbe's exit handler faults on
# this host. Kasen loads the bundle through GetPluginFactory, not that json.
set(SMTG_CREATE_MODULE_INFO OFF CACHE BOOL "" FORCE)

# Haiku's get_pthread_thread_id() is not in the Kanso kit. The same trampoline
# Kasen uses has to be in this VST3-renku checkout before jdbackend compiles.
set(_mk_backend
	"${VST3_SDK_DIR}/../haiku/jdbackend/backend/mediakit/mediakit_backend.cpp")
if(NOT EXISTS "${_mk_backend}")
	message(FATAL_ERROR "NAMku: missing ${_mk_backend}")
endif()
file(READ "${_mk_backend}" _mk_text)
if(NOT _mk_text MATCHES "mk_rt_start")
	execute_process(
		COMMAND patch -p1 --forward
			--input=${CMAKE_CURRENT_SOURCE_DIR}/../patches/jdbackend-gettid.patch
		WORKING_DIRECTORY "${VST3_SDK_DIR}/.."
		RESULT_VARIABLE _mk_patch)
	if(NOT _mk_patch EQUAL 0)
		message(FATAL_ERROR "NAMku: jdbackend gettid patch failed (${_mk_patch})")
	endif()
endif()

include_directories(BEFORE
	${KANSO_SRC}/libs/include
	${KANSO_SRC}/libs/include/flat
	${KANSO_SRC}/kits/support
	${KANSO_SRC}/kits/app
	${KANSO_SRC}/kits/interface
	${KANSO_SRC}/kits/storage
	${KANSO_SRC}/kits/locale
	${KANSO_SRC}/kits/textencoding
	${KANSO_SRC}/kits/shared
	${KANSO_SRC}/kits/translation
	${KANSO_SRC}/kits/tracker
	${KANSO_SRC}/kits/network
	${KANSO_SRC}/kits/media
	${KANSO_SRC}/libs/libkanso
)
add_compile_options(-Wno-multichar -fPIC)
add_compile_definitions(__HAIKU__)

function(namku_import name path kind)
	if(NOT EXISTS "${path}")
		message(FATAL_ERROR "NAMku: missing ${kind} library ${path}")
	endif()
	add_library(${name} ${kind} IMPORTED GLOBAL)
	set_target_properties(${name} PROPERTIES IMPORTED_LOCATION "${path}")
endfunction()
namku_import(be ${KANSO_BUILD}/kanso-lib/libbe.so SHARED)
namku_import(tracker ${KANSO_BUILD}/kanso-lib/libtracker.so SHARED)
namku_import(translation ${KANSO_BUILD}/kanso-lib/libtranslation.so SHARED)
namku_import(media ${KANSO_BUILD}/src/kanso/kits/media/libkanso_media.a STATIC)
namku_import(midi2 ${KANSO_BUILD}/src/kanso/kits/midi/libkanso_midi.a STATIC)

# Upstream `rc` / `xres` / `mimeset` are bare commands. kanso-rc is the
# resource compiler. xres cannot write an ELF, so the shim attaches
# .kanso.rsrc. mimeset is a no-op on the host.
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/toolshim")
file(CREATE_LINK "${KANSO_BUILD}/kanso-rc" "${CMAKE_BINARY_DIR}/toolshim/rc"
	SYMBOLIC COPY_ON_ERROR)
file(CREATE_LINK "${CMAKE_CURRENT_SOURCE_DIR}/tools/xres"
	"${CMAKE_BINARY_DIR}/toolshim/xres" SYMBOLIC COPY_ON_ERROR)
file(CREATE_LINK "${CMAKE_CURRENT_SOURCE_DIR}/tools/mimeset"
	"${CMAKE_BINARY_DIR}/toolshim/mimeset" SYMBOLIC COPY_ON_ERROR)

set(VST3_SDK_DIR "${VST3_SDK_DIR}" CACHE PATH "" FORCE)
add_subdirectory("${NAMKU_DIR}" namku)

if(TARGET moduleinfotool)
	target_link_libraries(moduleinfotool PRIVATE
		${KANSO_BUILD}/src/kanso/libs/libkanso/libkanso.so
		${KANSO_BUILD}/kanso-lib/libbe.so)
endif()

# jdbackend's public media/midi archives are emitted after the app's own
# libraries. These two have to follow them: gcc's --as-needed drops a shared
# library that nothing needs yet, and the undefined symbols appear only when
# those archives are pulled in.
find_library(NAMKU_ASOUND asound)
if(NOT NAMKU_ASOUND)
	message(FATAL_ERROR "NAMku: libasound not found")
endif()
if(TARGET jdbackend)
	target_link_libraries(jdbackend PUBLIC
		${KANSO_BUILD}/kanso-lib/libkanso_media_plugin.so
		${NAMKU_ASOUND}
		# After the media archive, so GetCatalog() is still available when
		# that archive is pulled in.
		${KANSO_BUILD}/src/kanso/kits/locale/libkanso_locale.a)
endif()

# The static Media Kit and MIDI kit do not carry their own closure. Kasen's
# module link is the set that actually resolves them on this host.
if(TARGET NAMkuApp)
	target_link_libraries(NAMkuApp PRIVATE
		${KANSO_BUILD}/kanso-lib/libkanso_media_plugin.so
		${NAMKU_ASOUND}
		${KANSO_BUILD}/src/kanso/kits/interface/libkanso_interface.a
		${KANSO_BUILD}/src/kanso/kits/shared/libkanso_shared.a
		# libtranslation.so already contains the text-encoding kit. Linking
		# libkanso_textencoding.a as well puts a second MIBenumArrayInitializer
		# in this executable. Both destructors delete the same array when the
		# plug-in (which also needs libtranslation.so) is unloaded on quit.
		${KANSO_BUILD}/kanso-lib/libtranslation.so
		${KANSO_BUILD}/src/kanso/libs/icon/libkanso_icon.a
		${KANSO_BUILD}/src/kanso/libs/agg/libkanso_agg.a
		${KANSO_BUILD}/src/kanso/kits/locale/libkanso_locale.a
		${KANSO_BUILD}/src/kanso/kits/app/libkanso_app.a
		${KANSO_BUILD}/src/kanso/kits/storage/libkanso_storage.a
		${KANSO_BUILD}/src/kanso/kits/support/libkanso_support.a
		icui18n icuuc icudata
		${KANSO_BUILD}/src/kanso/libs/libkanso/libkanso.so)
endif()
