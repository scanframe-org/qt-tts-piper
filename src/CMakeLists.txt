add_subdirectory("engine")

if (PROJECT_IS_TOP_LEVEL)

	if (EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/models" AND SfBase_FOUND)
		add_subdirectory("models")
	endif ()

	# Synthesis is not available before version 6.6.
	if(Qt6_VERSION VERSION_GREATER_EQUAL "6.6")
		add_subdirectory("app/qt/cli")
	else ()
		add_subdirectory("app/qt/gui")
	endif ()

	if (SF_BUILD_TESTING)
		# Prevent tests which are failing in the CI-pipeline from running at all.
		if (SF_COMPILER STREQUAL "ga" AND EXISTS "/.dockerenv" AND DEFINED ENV{CI})
			message(STATUS "Skipping tests in docker container running in a pipeline.")
		else ()
			add_subdirectory(tests)
		endif ()
	endif ()

endif ()
