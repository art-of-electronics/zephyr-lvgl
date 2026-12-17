# WIO Terminal D51R demo

## Gallery

| AUTO - Containment Chamber | JOYSTICK - Fusion Morph Ball |
|:---:|:---:|
| ![Metroid](doc/img/wio_auto.webp) | ![Fusion Morph Ball](doc/img/wio_joystick.webp) |
| **GRAVITY - Gravity Morph Ball** | **SPRING BALL - Varia Morph Ball** |
| ![Gravity Morph Ball](doc/img/wio_gravity.webp) | ![Varia Morph Ball](doc/img/wio_spring.webp) |

## USB Bootloader and Flashing

This application implements automatic bootloader activation using
the USB CDC ACM 1200 baud mechanism with the Zephyr USB Device
Stack NEXT.

During a transition between application and bootloader modes,
Linux may assign a different serial device name
(e.g. `/dev/ttyACM0` or `/dev/ttyACM1`).

To ensure reliable flashing, a persistent device alias
(`/dev/ttyACM_wio_terminal`) is provided through a custom udev rule.

### Apply udev Rules

From the `wio_demo` application directory, execute:

```bash
sudo cp doc/99-wio-terminal.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules
sudo udevadm trigger --subsystem-match=tty
```

Reconnect the Wio Terminal and verify the device alias:

```bash
ls -l /dev/ttyACM_wio_terminal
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
- The automatic 1200 baud bootloader activation has been validated with the Seeed Wio Terminal bootloader v3.15.0-4-gaa4429b. 
  Older bootloader versions may require an update.

  ---

## License

See the repository's main license for details.

*Metroid*, *Morph Ball* and *Samus Aran* are trademarks and intellectual property of Nintendo. This is an unofficial, non-commercial technical demonstration and is not affiliated with or endorsed by Nintendo.
