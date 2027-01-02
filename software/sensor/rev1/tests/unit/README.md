# Unit tests

Unity tests exercise the actual portable C source. Python unittest tests
exercise parser and deadline logic with controlled clocks and transports.
Cover nominal, boundary, rejected-input and relevant state transitions. Tests
must be deterministic and must not require SDCC or attached target equipment.