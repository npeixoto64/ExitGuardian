# Verification layers

Unit tests isolate a portable module or pure runner behavior. Integration tests
combine real components with host-only substitutes at the hardware boundary.
Both run on x64 without serial/USB access. Validation runs on an actual target
and requires explicitly selected equipment and compatible test firmware.

Use stable UT/IT/SVT IDs and map them to SWR IDs in the traceability document.
Generated logs belong in run-specific directories under `build/evidence/`.
Record command, environment, result and evidence path; an unexecuted check is
NOT RUN, never PASS. Simulated UART results are host IT, not hardware SVT.