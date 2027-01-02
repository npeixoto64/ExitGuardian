# Shared test support

Keep link-time C platform fakes, Python transports/clocks, and deliberate
failure fixtures here. State resets between tests. Helpers must never open a
real serial port or flash the target. Failure fixtures are not normal CTest
cases: parent checks assert their nonzero exit status.

window_sensor_link.c is a target-only resource fixture, excluded from default
builds. It deliberately pulls entire required driver objects into the linker
map; never flash or execute its image. tools/check_sensor_resources.py retains
both-profile evidence without target access.

window_sensor_platform_probe.c only resolves lifecycle platform calls for
resource estimation. Its RAM-backed stubs do not implement peripheral or sleep
behavior and are never linked into the firmware target. Resource totals do
not establish complete-image fit or physical functionality.