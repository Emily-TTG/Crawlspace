find_program(CRAWLSPACE_CARGO_PROGRAM cargo REQUIRED)

function(configure_iana _IPV4_MD5 _IPV6_MD5 _TEMPLATE _OUTPUT)
	message(STATUS "Generating IANA special address registry")

	set(_IPV4_URL "https://www.iana.org/assignments/iana-ipv4-special-registry/iana-ipv4-special-registry-1.csv")
	set(_IPV4_FILE "${CMAKE_CURRENT_BINARY_DIR}/ipv4.csv")
	file(
			DOWNLOAD ${_IPV4_URL} ${_IPV4_FILE}
			EXPECTED_HASH MD5=${_IPV4_MD5})

	set(_IPV6_URL "https://www.iana.org/assignments/iana-ipv6-special-registry/iana-ipv6-special-registry-1.csv")
	set(_IPV6_FILE "${CMAKE_CURRENT_BINARY_DIR}/ipv6.csv")
	file(
			DOWNLOAD ${_IPV6_URL} ${_IPV6_FILE}
			EXPECTED_HASH MD5=${_IPV6_MD5})

	execute_process(
			COMMAND ${CMAKE_COMMAND} -E env
			${CRAWLSPACE_CARGO_PROGRAM} run
			--release
			--manifest-path ${CMAKE_CURRENT_FUNCTION_LIST_DIR}/Cargo.toml
			--
			${_IPV4_FILE}
			${_IPV6_FILE}
			${_TEMPLATE}
			${_OUTPUT}
			WORKING_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}
			COMMAND_ECHO STDOUT
			ENVIRONMENT CARGO_TARGET_DIR=${CMAKE_CURRENT_BINARY_DIR}
			RESULT_VARIABLE _GENERATE_RESULT)

	if(NOT _GENERATE_RESULT EQUAL 0)
		message(
				FATAL_ERROR
				"IANA registry generation failed: ${_GENERATE_RESULT}")
	endif()
endfunction()
