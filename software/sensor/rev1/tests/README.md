# Verification layers

Unit tests isolate a portable module or pure runner behavior. Integration tests
combine real components with host-only substitutes at the hardware boundary.
Both run on x64 without serial/USB access. Validation runs on an actual target
and requires explicitly selected equipment and compatible test firmware.

Use stable UT/IT/SVT IDs and map them to SWR IDs in the traceability document.
Every host test must be registered in tests/CMakeLists.txt with exactly one of the
`unit` or `integration` labels and a timeout of at most 30 s; IT-003-discovery fails
otherwise, and for an unregistered test_*.c/.py file.
Generated logs belong in run-specific directories under `build/evidence/`.
Record command, environment, result and evidence path; an unexecuted check is
NOT RUN, never PASS. Simulated UART results are host IT, not hardware SVT.