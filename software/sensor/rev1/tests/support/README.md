# Shared test support

Keep link-time C platform fakes, Python transports/clocks, and deliberate
failure fixtures here. State resets between tests. Helpers must never open a
real serial port or flash the target. Failure fixtures are not normal CTest
cases: parent checks assert their nonzero exit status.