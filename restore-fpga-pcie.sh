#!/usr/bin/env bash
set -euo pipefail

port=/sys/bus/pci/devices/0000:00:03.1
endpoint=$port/0000:2b:00.0
rescan=$port/pci_bus/0000:2b/rescan
nodes=(
    /dev/xillybus_mem_16
    /dev/xillybus_mem_32
    /dev/xillybus_read_data_32
    /dev/xillybus_read_ecdigs_32
)

if [[ ! -f $rescan || ! -f $port/reset_subordinate ]]; then
    echo 'Expected FPGA bus 0000:2b and reset control behind port 0000:00:03.1.' >&2
    exit 1
fi

if [[ ! -d $endpoint ]]; then
    printf '1\n' | sudo tee "$port/reset_subordinate" >/dev/null
fi

for ((attempt = 1; attempt <= 10; attempt++)); do
    if [[ ! -d $endpoint ]]; then
        printf '1\n' | sudo tee "$rescan" >/dev/null
    fi

    if [[ -d $endpoint ]]; then
        if [[ $(<"$endpoint/vendor") != 0x1172 || $(<"$endpoint/device") != 0xebeb ]]; then
            echo 'Unexpected device at 0000:2b:00.0. Expected Altera FPGA 1172:ebeb.' >&2
            exit 1
        fi

        if [[ $endpoint/driver -ef /sys/bus/pci/drivers/xillybus_pcie &&
              -c ${nodes[0]} && -c ${nodes[1]} && -c ${nodes[2]} && -c ${nodes[3]} ]]; then
            lspci -Dnnk -s 0000:2b:00.0
            ls -l "${nodes[@]}"
            exit 0
        fi
    fi
    sleep 1
done

echo 'Timed out waiting for the FPGA, xillybus_pcie driver, and Xillybus device nodes.' >&2
lspci -Dnnk -s 0000:2b:00.0 >&2
exit 1
