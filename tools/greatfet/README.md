# GreatFET SWD recovery notes (Windows PowerShell)

Original working setup: Python GreatFET package, libusb-package and Zadig libusbK on parent composite device (disable ignore hubs/composite parents in Zadig if required). GreatFET firmware updated from v2025.0.0 to v2026.0.0 via `greatfet_firmware --autoflash`. Raw API lists archived. No native ARM SWD verb exposed; GPIO bit-banging was used. GreatFET API USB round trips are painfully slow, ~52–60 B/s. LPC4330 M0 loadable/native SWD optimization was proposed but not implemented.

```powershell
python -m pip install greatfet libusb-package
$env:Path += ";$env:APPDATA\Python\Python314\Scripts"
$env:Path += ";" + (python -c "import libusb_package; print(libusb_package.get_library_path().parent)")
greatfet info -A
```
Adjust Python314 path to actual Python version if required. Do not automatically reflash GreatFET if already working.

Motor SWD header: H1 3.3 V (leave disconnected), H2 GND (J1 pin1 direct), H3 SWDIO (J1_P3 through 1k), H4 SWCLK (J1_P4 through 1k), H5 reset through 10k (leave disconnected). Target independently powered; ribbon connected for normal boot; no optional pulls on protection board. Confirm target voltages and pin labels before wiring. Do not connect 5 V. Motor can move during debug, so keep mechanism safe.

Original scripts swd_probe.py, swd_memory.py and swd_dump.py are included. `swd_read_reconstructed.py` consolidates the recorded working algorithm and recovery changes. It has not been hardware tested in this reconstructed form. Use the original local scripts if still available, or inspect this one before running. Example from this directory:

```powershell
python swd_read_reconstructed.py --probe
python swd_read_reconstructed.py --output blind_readback.bin
```
Second command reads 64 KiB, saves `.partial` per 1 KiB; rerun to resume only if it is the SAME target and unchanged flash. Do not overwrite the preserved stock image. If ACK111 or WAIT appears near sleep, wake with physical STOP, reconnect, and retry. Never use another unit's partial. The reconstructed script refuses existing output files and checks partial block alignment; it does not establish target identity beyond expected chip IDs. Compare final SHA to the known stock dump only for the same unchanged unit (persistent state can legitimately differ). No target write/erase commands are provided.


## Original scripts recovered
The original local SWD scripts have now been added under tools/greatfet/. Prefer these over the reconstructed implementation.
