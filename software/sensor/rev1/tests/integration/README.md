# Host integration tests

Exercise the controller/counter/output interface with a recording fake, and
the UART runner/parser/reporting path with a simulated transport. Register
these separately from unit tests. Controlled failures must be invoked by a
parent check in a disposable test setup, not left failing in default discovery.