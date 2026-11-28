#!/bin/sh
printf 'Unexpected SDCC invocation\n' >> "$SDCC_SENTINEL_LOG"
exit 97