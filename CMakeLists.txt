# Required first entry checking the cmake version.
cmake_minimum_required(VERSION 3.29...4.4)

if (NOT CMAKE_RUNTIME_OUTPUT_DIRECTORY)
	set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin/local")
endif ()
if (NOT CMAKE_LIBRARY_OUTPUT_DIRECTORY)
	set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/lib")
endif ()

# Make it so our own packages are found and also the ones in the sub-module library.
list(APPEND CMAKE_PREFIX_PATH "${CMAKE_CURRENT_LIST_DIR}/cmake")

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")

# Set the global project name.
project("qt-tts-piper"
	VERSION "0.2.1"
	DESCRIPTION "Piper1GPL Text to Speech Qt6 Plugin"
	HOMEPAGE_URL "https://github.com/scanframe-org/qt-tts-piper"
	LANGUAGES C CXX
)

# Use faster linker for Windows maybe?
if (WIN32)
	# Adding option '-mwindows' as a linker flag will remove the console.
	set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fuse-ld=bfd")
	# Prevent error when configuring for cross compile for Windows in Linux.
	if (CMAKE_HOST_SYSTEM_NAME STREQUAL "Linux")
		# Make some cmake files happy so they do report "Not found".
		set(Vulkan_INCLUDE_DIR "/tmp")
	endif ()
	# Needed to be able to set debug breaks using MSVC
	set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG} -D_DEBUG")
	# When using the release runtime library, the QT_NO_DEBUG must be defined
	# to prevent the "Cannot mix debug and release libraries" error when loading plugins.
	if (CMAKE_MSVC_RUNTIME_LIBRARY MATCHES "DLL$|Static$")
		add_compile_definitions(QT_NO_DEBUG)
	endif ()
endif ()

# Add the message log context for debug builds so %{function}, %{file} and %{line} are available in the log.
# It can be specified by environment variable:
#   QT_MESSAGE_PATTERN="%{if-category}%{category}: %{endif}%{function}: %{message}"
# And not to forget by categorized log entry and rules:
#   QT_LOGGING_RULES=qt.tts.*=true
if (CMAKE_BUILD_TYPE STREQUAL "Debug")
	add_compile_definitions(QT_MESSAGELOGCONTEXT)
endif ()

# When QT is required for building.
if (SF_BUILD_QT)
	# Get the Qt version from the 'SF_QT_VERSION' environment variable if possible.
	Sf_ReadEnvironmentValue(_Version "SF_QT_VERSION")
	# When not use the ini-file.
	if (NOT _Version)
		# Get the Qt version from the 'build.ini' file or the ENVVAR 'SF_QT_VERSION' or finally the passed default.
		Sf_ReadIniValue(_Version "${CMAKE_CURRENT_LIST_DIR}/build.ini" "config" "qt-ver")
	endif ()
	# Install/fetch the Qt Libraries.
	find_package(SfQtLibrary "${_Version}" CONFIG REQUIRED)
endif ()

# Set the C++ standard to 20 even when Qt6 framework is build using C++17.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_C_STANDARD 17)

# Pin the version for the package other then the default.
find_package(SfPiperLib "1.9.2" CONFIG)

if (SF_BUILD_TESTING)
	# Pin the version for the package other then the default.
	Sf_ReadIniValue(_Version "${CMAKE_CURRENT_LIST_DIR}/build.ini" "config" "catch2-ver" DEFAULT "3.12.0")
	find_package(SfCatch2 "${_Version}" CONFIG)
	# Prevents Catch2 from adding targets.
	set_property(GLOBAL PROPERTY CTEST_TARGETS_ADDED 1)
	# Enable the tests added with add_test.
	enable_testing()
	# Include CDash dashboard testing module and it sets the BUILD_TESTING to 'ON'.
	include(CTest)
endif ()

# Add Sub Projects in the right order of dependencies.
add_subdirectory(src)

# When this is the top level project.
if (PROJECT_IS_TOP_LEVEL)
	if (SF_BUILD_TESTING)
		Sf_PiperDownloadModels(DEFAULT)
	endif ()
	Sf_PiperInstallOnnxRuntime()
	# Common models directory for any build too reduce space.
	set(_models_dir "${CMAKE_CURRENT_LIST_DIR}/bin/models")
	set(_models_symlink "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/texttospeech/models")
	# Get the real path of the models directory since it is a symlink (development only to save space).
	if (NOT EXISTS "${_models_dir}")
		get_filename_component(_models_dir "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/texttospeech/models" REALPATH)
	elseif (NOT EXISTS "${_models_symlink}")
		# Create a symlink when developing.
		file(CREATE_LINK "${_models_dir}" "${_models_symlink}" SYMBOLIC)
	endif ()
	# Install the models files.
	install(DIRECTORY "${_models_dir}" DESTINATION "lib/texttospeech" COMPONENT "${SF_DEFAULT_COMPONENT_NAME}")
	if (NOT EXISTS "${_models_dir}/models.ini}")
		file(WRITE "${_models_dir}/models.ini}" [[
[en_US-ryan-medium.onnx]
gender_0=Male

[en_US-hfc_female-medium.onnx]
gender_0=Female

[en_US-hfc_male-medium.onnx]
gender_0=Male

[en_US-lessac-medium.onnx]
gender_0=Female

[en_US-ljspeech-medium.onnx]
gender_0=Female

[nl_NL-pim-medium.onnx]
gender_0=Male

[nl_NL-mls_5809-low.onnx]
gender_0=Female

[en_GB-cori-high.onnx]
gender_0=Female

[en_GB-cori-medium.onnx]
gender_0=Female
	]])
	endif ()
	unset(_models_dir)
	unset(_models_symlink)
	# Install the espeak-ng data files.
	install(DIRECTORY "${CMAKE_LIBRARY_OUTPUT_DIRECTORY}/texttospeech/espeak-ng-data"
		DESTINATION "lib/texttospeech" COMPONENT "${SF_DEFAULT_COMPONENT_NAME}")
	# Install the TTS plugin.
	install(TARGETS "sf-tts-piper"
		# Windows uses the runtime destination to install the plugin.
		# Linux uses the library destination to install the plugin.
		# The plugin is installed in the 'lib/texttospeech' directory.
		RUNTIME DESTINATION "lib/texttospeech" COMPONENT "${SF_DEFAULT_COMPONENT_NAME}"
		LIBRARY DESTINATION "lib/texttospeech" COMPONENT "${SF_DEFAULT_COMPONENT_NAME}"
	)
	# Install the documentation.
	install(DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/doc" DESTINATION "." COMPONENT "${SF_DEFAULT_COMPONENT_NAME}")
	# Add doxygen project when SfBase was found.
	find_package(SfBase 1.16.1 CONFIG QUIET)
	if (SfBase_FOUND)
		# Add doxygen project when SfDoxygen was found.
		find_package(SfDoxygen 1.16.1 CONFIG QUIET)
		if (SfDoxygen_FOUND)
			Sf_AddDoxygenDocument("document"
				THEME
				INCLUDE "*.md" "doc/*.md"
				LOGO "doc/logo.png"
				MAIN "doc/mainpage.md"
			)
		endif ()
		# Add package build config when not building coverage.
		if (CMAKE_BUILD_TYPE STREQUAL "Coverage")
			Sf_AddTestCoverageReport(DIRECTORIES "src" OUTPUT "${CMAKE_CURRENT_LIST_DIR}/bin/gcov")
		endif ()
	endif ()
endif ()