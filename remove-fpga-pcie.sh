#!/usr/bin/env bash
set -euo pipefail

# Stop the Xillybus application and let transfers finish before running this.
endpoint=/sys/bus/pci/devices/0000:2b:00.0
port=/sys/bus/pci/devices/0000:00:03.1

if [[ ! -d $endpoint ]]; then
    echo 'FPGA endpoint 0000:2b:00.0 is already absent.'
    exit 0
fi

if [[ ! $port/0000:2b:00.0 -ef $endpoint ||
      $(<"$endpoint/vendor") != 0x1172 || $(<"$endpoint/device") != 0xebeb ]]; then
    echo 'Expected Altera FPGA 1172:ebeb behind port 0000:00:03.1.' >&2
    exit 1
fi

printf '1\n' | sudo tee "$endpoint/remove" >/dev/null
if [[ -d $endpoint ]]; then
    echo 'FPGA endpoint 0000:2b:00.0 is still present.' >&2
    exit 1
fi
echo 'Removed FPGA endpoint 0000:2b:00.0.'
