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
add_host_c_test(sensor_platform_tests integration/test_sensor_platform.c IT-013-contracts integration
	support/fake_output.c support/fake_sensor.c)
add_host_c_test(identity_tests unit/test_identity.c UT-009 unit
	support/fake_output.c support/fake_sensor.c)
target_link_libraries(identity_tests PRIVATE sensor_core)
add_host_python_test(UT-009-oracle unit unit/test_identity_oracle.py "$<TARGET_FILE:identity_tests>")
add_host_c_test(packet_tests unit/test_packet.c UT-010 unit support/fake_output.c)
target_link_libraries(packet_tests PRIVATE sensor_core)
add_host_c_test(battery_tests unit/test_battery.c UT-011 unit support/fake_output.c)
target_link_libraries(battery_tests PRIVATE sensor_core)
add_host_c_test(debug_battery_tests unit/test_debug_battery.c UT-011-debug unit
	support/fake_output.c ../src/platform/debug/sensor_battery.c)
target_link_libraries(debug_battery_tests PRIVATE sensor_core)
add_host_c_test(input_tests unit/test_inputs.c UT-006 unit support/fake_output.c)
target_link_libraries(input_tests PRIVATE sensor_core)
add_host_c_test(button_tests unit/test_button.c UT-007 unit support/fake_output.c)
target_link_libraries(button_tests PRIVATE sensor_core)
add_host_c_test(sensor_tests unit/test_sensor.c UT-008 unit
	support/fake_output.c support/fake_sensor.c)
target_link_libraries(sensor_tests PRIVATE sensor_core)
add_host_c_test(radio_tests unit/test_radio.c UT-012 unit
	support/fake_output.c support/fake_sensor.c)
target_link_libraries(radio_tests PRIVATE sensor_core)
add_host_c_test(sensor_battery_sequence_tests integration/test_sensor_battery_sequence.c
	IT-013-battery-sequence integration support/fake_output.c support/fake_sensor.c)
target_link_libraries(sensor_battery_sequence_tests PRIVATE sensor_core)
add_host_c_test(sensor_radio_recovery_tests integration/test_sensor_radio_recovery.c
	IT-013-radio-recovery integration support/fake_output.c support/fake_sensor.c)
target_link_libraries(sensor_radio_recovery_tests PRIVATE sensor_core)
add_host_c_test(sensor_app_tests integration/test_sensor_app.c
IT-013-sleep-composition integration support/fake_output.c support/fake_sensor.c)
target_link_libraries(sensor_app_tests PRIVATE sensor_core)
add_host_c_test(validation_log_tests unit/test_validation_log.c UT-013 unit
support/fake_output.c ../src/app/validation_log.c)
add_host_c_test(validation_log_sequence_tests integration/test_validation_log.c IT-016 integration
support/fake_output.c support/fake_sensor.c ../src/app/validation_log.c ../src/app/validation_service.c)
target_link_libraries(validation_log_sequence_tests PRIVATE sensor_core)
add_host_c_test(sensor_events_tests integration/test_sensor_events.c IT-013-events integration
support/fake_output.c support/fake_sensor.c support/fake_cc1101.c ../src/app/validation_log.c)
target_link_libraries(sensor_events_tests PRIVATE sensor_core)
add_host_python_test(UT-002-log unit integration/test_observation.py LogParserTests)
add_host_python_test(IT-005-observation integration integration/test_observation.py CompositionTests)
add_host_python_test(IT-006-observation integration integration/test_observation.py TransportFailureTests)
add_host_python_test(IT-007-observation integration integration/test_observation.py PrerequisiteTests)
add_host_python_test(IT-008-observation integration integration/test_observation.py EvidenceTests)
add_host_python_test(IT-015-observation integration integration/test_observation.py ProfileTests)
