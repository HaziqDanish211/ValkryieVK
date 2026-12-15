#!/usr/bin/env bash
# Wrapper; see scripts/package_drivers.py for options.
exec python3 "$(dirname "${BASH_SOURCE[0]}")/package_drivers.py" "$@"
