cmake_minimum_required(VERSION 3.29...4.4)
#[[

# Only one version can be specified per top level project.
# The first call to find_package() with a version sets it for all others sub projects.
#
# To set the library version used for all sub projects add the following in the top level CMakeLists.txt file.

find_package(SfEspeakNgData 1.52.0 CONFIG REQUIRED)

]]

# Pin the version once when nothing is cached yet.
if ("${SF_ESPEAK_NG_VERSION}" STREQUAL "")
	# Get the tags list from GitHub.
	execute_process(
		COMMAND git ls-remote --tags "https://github.com/espeak-ng/espeak-ng.git"
		OUTPUT_VARIABLE _tag_output
		RESULT_VARIABLE _git_result
	)
	if (NOT _git_result EQUAL 0)
		message(FATAL_ERROR "Retrieve GitHub tags failed: espeak-ng/espeak-ng.git")
	endif ()
	# Extract tag names (remove hashes and refs/tags/)
	string(REGEX MATCHALL "[^\n]+" _tag_lines "${_tag_output}")
	set(_available_tags "")
	foreach (_line IN LISTS _tag_lines)
		string(REGEX REPLACE "^[^\t]*\trefs/tags/" "" _tag "${_line}")
		if (_tag MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$")
			list(APPEND _available_tags "${_tag}")
		endif ()
	endforeach ()
	list(SORT _available_tags COMPARE NATURAL ORDER ASCENDING)
	message(STATUS "GitHub versions (espeak-ng/espeak-ng): ${_available_tags}")
	# When an unversioned call is made get the latest.
	if ("${PACKAGE_FIND_VERSION}" STREQUAL "")
		# Get the last tag which is after sorting the latest version.
		list(POP_BACK _available_tags _version)
		if (NOT _version)
			message(FATAL_ERROR "Project '${PACKAGE_FIND_NAME}' latest version is not available on GitHub.")
		endif ()
	else ()
		if (PACKAGE_FIND_VERSION IN_LIST _available_tags)
			set(_version "${PACKAGE_FIND_VERSION}")
		else ()
			message(FATAL_ERROR "Version ${PACKAGE_FIND_VERSION} not found on GitHub.")
		endif ()
	endif ()
	# Write the pinned version.
	set(SF_ESPEAK_NG_VERSION "${_version}" CACHE INTERNAL "Version of the framework from GitHub.")
elseif (NOT "${PACKAGE_FIND_VERSION}" STREQUAL "")
	message(STATUS "Project '${PACKAGE_FIND_NAME}' packages using earlier set version ${SF_ESPEAK_NG_VERSION}")
endif ()

# When a version is cached use it to set the package version from there.
if (NOT "${SF_ESPEAK_NG_VERSION}" STREQUAL "")
	set(PACKAGE_VERSION "${SF_ESPEAK_NG_VERSION}")
endif ()

# Define the compatibility logic.
if ("${PACKAGE_VERSION}" VERSION_EQUAL "${PACKAGE_FIND_VERSION}")
	set(PACKAGE_VERSION_COMPATIBLE TRUE)
	set(PACKAGE_VERSION_EXACT TRUE)
elseif ("${PACKAGE_VERSION}" VERSION_GREATER "${PACKAGE_FIND_VERSION}")
	set(PACKAGE_VERSION_COMPATIBLE TRUE)
else ()
	set(PACKAGE_VERSION_COMPATIBLE FALSE)
endif ()
# Optionally, provide detailed information about the version match

if (PACKAGE_VERSION_COMPATIBLE)
	message(STATUS "Project '${PROJECT_NAME}' using '${PACKAGE_FIND_NAME}' version '${PACKAGE_VERSION}'")
else ()
	set(PACKAGE_VERSION_UNSUITABLE TRUE)
	message(WARNING "Project '${PROJECT_NAME}' package '${PACKAGE_FIND_NAME}' version '${PACKAGE_VERSION}' is incompatible with the requested version '${PACKAGE_FIND_VERSION}'")
endif ()
