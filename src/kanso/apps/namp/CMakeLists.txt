# NAMp Rations 0.8.0, the pedalboard that pairs with Kasen.
# Upstream is https://github.com/rations/NAMp-rations (Cairo/X11, JACK).
# Kasen embeds kPlatformTypeHaikuBView, so this port builds the rations
# plug-in as Contents/x86_64-haiku and blits the Cairo surface into a BView.
# The rack host is not packaged. Sources stay in the checkout.
#
# The store archive is not produced here. Build the plug-in with the
# namp_host target. Nothing is signed.

if(NOT NAMP_DIR)
	foreach(cand "$ENV{HOME}/kanso-audio/NAMp-rations" "$ENV{HOME}/NAMp-rations")
		if(EXISTS "${cand}/products/rations/src/rationsview.cpp")
			set(NAMP_DIR "${cand}")
			break()
		endif()
	endforeach()
endif()
set(NAMP_DIR "${NAMP_DIR}" CACHE PATH
	"rations/NAMp-rations checkout. Not copied into this repo.")
if(NOT EXISTS "${NAMP_DIR}/products/rations/src/rationsview.cpp")
	message(FATAL_ERROR
		"NAMp needs a checkout of https://github.com/rations/NAMp-rations . "
		"Set NAMP_DIR.")
endif()

if(NOT NAMP_VST3_DIR)
	foreach(cand "$ENV{HOME}/kanso-audio/VST3-renku/vst3sdk"
			"$ENV{HOME}/VST3-renku/vst3sdk")
		if(EXISTS "${cand}/public.sdk/source/vst/hosting/module_haiku.cpp")
			set(NAMP_VST3_DIR "${cand}")
			break()
		endif()
	endforeach()
endif()
set(NAMP_VST3_DIR "${NAMP_VST3_DIR}" CACHE PATH
	"VST3-renku vst3sdk directory. Shared with Kasen. Linked, not installed.")
if(NOT EXISTS "${NAMP_VST3_DIR}/public.sdk/source/vst/hosting/module_haiku.cpp")
	message(FATAL_ERROR
		"NAMp needs VST3-renku. Clone https://github.com/rations/VST3-renku "
		"and set NAMP_VST3_DIR.")
endif()

include(ExternalProject)
ExternalProject_Add(namp_host
	SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/host"
	BINARY_DIR "${CMAKE_BINARY_DIR}/ports/namp-host"
	CMAKE_GENERATOR "Unix Makefiles"
	CMAKE_ARGS
		-DCMAKE_BUILD_TYPE=Release
		-DNAMP_DIR=${NAMP_DIR}
		-DVST3_SDK_DIR=${NAMP_VST3_DIR}
		-DKANSO_SRC=${CMAKE_SOURCE_DIR}/src/kanso
		-DKANSO_BUILD=${CMAKE_BINARY_DIR}
	BUILD_COMMAND ${CMAKE_COMMAND} --build <BINARY_DIR> --target Rations
	INSTALL_COMMAND ""
	BUILD_BYPRODUCTS
		"<BINARY_DIR>/VST3/Release/NAMp-rations.vst3/Contents/x86_64-haiku/NAMp-rations.so"
)
set_target_properties(namp_host PROPERTIES EXCLUDE_FROM_ALL TRUE)
