# WIO Terminal demo


## USB Bootloader and Flashing

This application implements automatic bootloader activation using
the USB CDC ACM 1200 baud mechanism with the Zephyr USB Device
Stack NEXT.

During a transition between application and bootloader modes,
Linux may assign a different serial device name
(e.g. `/dev/ttyACM0` or `/dev/ttyACM1`).

To ensure reliable flashing, a persistent device alias
(`/dev/wio_terminal`) is provided through a custom udev rule.

### Apply udev Rules

From the `wio_demo` application directory, execute:

```bash
sudo cp doc/99-wio-terminal.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules
sudo udevadm trigger --subsystem-match=tty
```

Reconnect the Wio Terminal and verify the device alias:

```bash
ls -l /dev/wio_terminal
```

### Build

Activate your existing environment and enter the workspace:

```bash
python3 -m venv ~/zephyrproject/.venv
source ~/zephyrproject/.venv/bin/activate
cd ~/zephyrproject
```

Compile the project:

```bash
west build -p always \
"$HOME/VSCodeProjects/zephyr-lvgl/applications/wio_demo" \
-b wio_terminal 
```

### First Flash

For the initial firmware upload, manually enter bootloader mode
by quickly sliding the power switch to the RESET position twice.

```bash
west flash -r bossac \
--bossac-port /dev/ttyACM_wio_terminal \
--delay 2
```

### Subsequent Flashing

Once the application is running, the bootloader can be activated
automatically using the same command:

```bash
west flash -r bossac \
--bossac-port /dev/ttyACM_wio_terminal \
--delay 2
```

No manual reset is required.

### Remove udev Rules

To remove the persistent device alias:

```bash
sudo rm /etc/udev/rules.d/99-wio-terminal.rules
sudo udevadm control --reload-rules
```

Reconnect the device to apply the changes.

### Limitations

- The provided udev rules are intended for Linux hosts.
- The Zephyr CDC ACM VID/PID is not unique to the Wio Terminal.
  Connecting multiple matching devices may cause alias conflicts.
- Virtual machine users must ensure that both application and
  bootloader USB devices are forwarded to the guest system.
- Older Wio Terminal bootloader versions may require an update.








First flash

```bash
west build -p always \
"$HOME/VSCodeProjects/zephyr-lvgl/applications/wio_demo" \
-b wio_terminal 

west flash -r bossac --bossac-port /dev/ttyACM0
```

Next flashing

```bash
west build -p always \
"$HOME/VSCodeProjects/zephyr-lvgl/applications/wio_demo" \
-b wio_terminal 

stty -F /dev/ttyACM0 1200

west flash -r bossac --bossac-port /dev/ttyACM1 --delay 2
```
