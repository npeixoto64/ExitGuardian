find_package(Python3 REQUIRED COMPONENTS Interpreter)

add_library(unity STATIC ../third_party/unity/src/unity.c)
target_include_directories(unity PUBLIC ../third_party/unity/src)

function(add_host_c_test target source test_id suite)
	add_executable(${target} ${source} ${ARGN})
	target_link_libraries(${target} PRIVATE application unity)
	target_include_directories(${target} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/support")
	target_compile_options(${target} PRIVATE -Wall -Wextra -Werror -pedantic)
	add_test(NAME ${test_id} COMMAND ${target})
	set_tests_properties(${test_id} PROPERTIES LABELS "${suite}" TIMEOUT 10)
endfunction()

function(add_host_python_test test_id suite script)
	add_test(NAME ${test_id} COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/${script}" ${ARGN})
	set_tests_properties(${test_id} PROPERTIES
		LABELS "${suite}" TIMEOUT 20
		ENVIRONMENT "PYTHONPATH=${PROJECT_SOURCE_DIR};PYTHONDONTWRITEBYTECODE=1")
endfunction()

add_host_c_test(counter_tests unit/test_counter.c UT-001 unit support/fake_output.c)
add_host_c_test(controller_tests integration/test_controller.c IT-004 integration support/fake_output.c)
add_host_python_test(UT-002 unit unit/test_protocol.py)
add_host_python_test(UT-003 unit unit/test_deadline.py)
add_host_python_test(IT-005 integration integration/test_runner.py CompositionTests)
add_host_python_test(IT-006 integration integration/test_runner.py TransportFailureTests)
add_host_python_test(IT-007 integration integration/test_runner.py PrerequisiteTests)
add_host_python_test(IT-008 integration integration/test_runner.py EvidenceTests)
add_host_python_test(IT-003-discovery integration integration/test_discovery.py "${PROJECT_BINARY_DIR}")
add_host_c_test(validation_tests unit/test_validation.c UT-004 unit support/fake_output.c)
add_host_c_test(validation_service_tests integration/test_validation_service.c IT-010 integration
	support/fake_output.c ../src/app/validation_service.c)
add_executable(stm8l_baud_tests unit/test_stm8l_baud.c
	../src/platform/stm8/stm8l_baud.c)
target_include_directories(stm8l_baud_tests PRIVATE ../src/platform/stm8)
target_link_libraries(stm8l_baud_tests PRIVATE unity)
target_compile_options(stm8l_baud_tests PRIVATE -Wall -Wextra -Werror -pedantic)
add_test(NAME UT-005 COMMAND stm8l_baud_tests)
set_tests_properties(UT-005 PROPERTIES LABELS unit TIMEOUT 10)