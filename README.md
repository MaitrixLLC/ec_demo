# Arria 10 error-correcting arithmetic demo

The SC22 demo loads operands into the Arria 10 over PCIe, starts an
accumulation run, and shows the results, PLL status, and arithmetic errors in
an OpenGL window.

## Requirements

| Item | Requirement |
| --- | --- |
| Host PC | Ubuntu 24.04 or later, a graphical desktop with OpenGL support, and a PCIe slot that accepts an ×8 card and provides at least eight lanes. |
| FPGA development board | Altera Arria 10 GX development kit **DK-DEV-10AX115S-A**. The board's ×8 edge connector is **J22**. Install the PC's 12 V auxiliary power connection at **J4** as described in the board guide. [DigiKey listing](https://www.digikey.com/en/products/detail/altera/DK-DEV-10AX115S-A/5404248) · [Altera board overview](https://docs.altera.com/r/docs/683526/current/arria-10-gx-fpga-development-kit-user-guide/board-overview) |
| FMC breakout | Xilinx **HW-FMC-105-DEBUG** (XM105). Its underside **J17** mates with the FPGA board's FMC port. The clock input used here is the breakout's **J9 SMA jack**. [Xilinx UG537, clock connections](https://docs.amd.com/api/khub/documents/sOrhMRMI~J_O_QXUJ4Gxqw/content#page=27) |
| Clock source | Function generator, coax, and an SMC adapter assembly with a mating SMA plug at the XM105 end. Match the generator end of the assembly to your instrument. |
| FPGA image and programmer | The included Arria 10 EC/Xillybus bitstream, [`module_tests.sof`](module_tests.sof), plus Quartus Prime Programmer and a JTAG download cable. The board also provides an onboard FPGA Download Cable II interface at **J3**, which connects over micro-USB. [FPGA project](https://github.com/MaitrixLLC/ec_demo_rtl) · [Demo register reference](Arria-10%20Demo%20Register%20Reference.docx) |

## Wire and configure the hardware

![Connection drawing showing the generator clock path through XM105 J9 and FMC G2, plus the PC's PCIe, JTAG, and auxiliary power connections to the Arria 10 board](docs/hardware-setup.svg)

1. With the PC off and the generator output disabled, seat the Arria 10
   board in the PCIe slot and connect the PC's 12 V auxiliary feed to **J4**.
   For the in-PC setup, leave the board's standalone DC input **J13** unused.
   [Altera PCIe and power instructions](https://docs.altera.com/r/docs/683526/current/arria-10-gx-fpga-development-kit-user-guide/pci-express)
2. Seat the XM105 in the FMC port selected by the demo bitstream's pin
   assignments. Connect the generator through the SMC adapter and coax to
   **J9 on the XM105**. J9 routes the positive clock input
   `CLK1_M2C_P` to FMC pin **G2**. Leave the companion **J10** jack
   unconnected for this single-ended setup.
   [Xilinx UG537, Table 1-14](https://docs.amd.com/api/khub/documents/sOrhMRMI~J_O_QXUJ4Gxqw/content#page=27)
3. Power the system and [program the Arria 10 over JTAG](#program-the-fpga-over-jtag)
   if the demo image is not already loaded.
4. Set the generator's frequency, amplitude, offset, and load setting for the
   demo's clock input and the FPGA image's input standard, then enable its output.
   Check for **PLL LOCKED** when the GUI is running. The generator supplies
   the demo PLL reference through FMC. The PC supplies the PCIe link separately.

### Program the FPGA over JTAG

1. With the board powered on, connect a JTAG download cable. To use the
   onboard FPGA Download Cable II, connect the programming PC to the FPGA
   board's micro-USB port **J3**.
2. Open **Quartus Prime Programmer**. In **Hardware Setup**, select the
   download cable, then set the mode to **JTAG**.
3. Click **Auto Detect** and select the Arria 10 device in the JTAG chain.
   Click **Change File** and choose [`module_tests.sof`](module_tests.sof)
   from the root of this repository.
4. Check **Program/Configure** for the FPGA and click **Start**. Wait for
   progress to reach **100%**, then check that Linux sees the PCIe endpoint.
   If needed, follow [After reprogramming the FPGA](#after-reprogramming-the-fpga).

The `.sof` configures the FPGA's volatile memory. Reload it after a power cycle
if the board boots a different image from flash. [Altera FPGA configuration guide](https://docs.altera.com/r/docs/683526/current/arria-10-gx-fpga-development-kit-user-guide/configuring-the-fpga-using-programmer)

## Compile on Ubuntu

From a terminal:

```bash
sudo apt update
sudo apt install git build-essential libglut-dev libglu1-mesa-dev libgl-dev pciutils
git clone https://github.com/MaitrixLLC/ec_demo.git
cd ec_demo
make
```

In an existing checkout, run `make` from the repository root. To rebuild from
scratch, run `make clean && make`. The executable is `./ec_demo`.

## Run the demo

1. Verify the programmed FPGA is visible and bound to `xillybus_pcie`.
   On the demo system the FPGA reports PCI ID `1172:ebeb`.

   ```bash
   lspci -Dnnk -d 1172:ebeb
   ls -l /dev/xillybus_{mem_16,mem_32,read_data_32,read_ecdigs_32}
   ```

   If the endpoint is present without a bound driver, try
   `sudo modprobe xillybus_pcie` and check again. If the nodes exist but
   your account cannot open them, use your lab's Xillybus udev rule. For
   temporary access on a single-user demo PC, grant ownership of just these
   nodes to the account running the demo. The kernel may recreate them after
   reboot or PCIe recovery. [Xillybus Linux host guide](https://www.xillybus.com/htmldoc/xillybus_getting_started_linux/)

   ```bash
   sudo chown "$USER" /dev/xillybus_{mem_16,mem_32,read_data_32,read_ecdigs_32}
   ```

2. From the Ubuntu graphical session, launch the program as your regular user.

   ```bash
   ./ec_demo
   ```

   The terminal confirms that all four Xillybus device files opened.
   The GUI starts in **Continuous** mode with PRNG injection off.

| Key | Action |
| --- | --- |
| **S** | Toggle between continuous and single-step mode. |
| **Space** or **Enter** | Run one step while in single-step mode. |
| **C** | Clear the corrected, uncorrectable, done-bit timeout, and register-read counters. |
| **I** | Toggle PRNG error injection for the next run. |
| **[** / **]** | Remove / add a mask bit. Fewer set bits make injection more frequent. With injection enabled, `0xFF` requires all eight comparison bits to match and `0x00` makes every lane match every cycle. |
| **Esc** | Quit. |

### After reprogramming the FPGA

If the FPGA drops off the PCIe bus, quit the demo before removing or rescanning
the PCIe endpoint. The bundled recovery scripts use the original demo PC's
endpoint `0000:2b:00.0` and upstream port `0000:00:03.1`. On another host,
verify the FPGA branch with `lspci -Dnnk` and `lspci -Dtv` and adapt the
scripts to that topology before using them.

```bash
./remove-fpga-pcie.sh
# Reprogram via JTAG, if needed, then restore enumeration.
./restore-fpga-pcie.sh
```

Verify that `xillybus_pcie` and the four device nodes have returned before
launching the GUI again. If the FPGA still does not enumerate, reboot the PC
with the demo image configured.
