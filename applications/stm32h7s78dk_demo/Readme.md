# STM32H7S78-DK — Morph Ball Demo

## Build

### Environment

Create and activate the Python virtual environment:

```bash
python3 -m venv ~/zephyrproject/.venv
source ~/zephyrproject/.venv/bin/activate
cd ~/zephyrproject
```

The environment must contain an initialized Zephyr workspace with the required dependencies.

### Compile

```bash
west build -p always \
--sysbuild \
-b stm32h7s78_dk/stm32h7s7xx/ext_flash_app \
"$HOME/VSCodeProjects/zephyr-lvgl/applications/stm32h7s78dk_demo"
```

### Flash

First flash

```bash
west flash
```

Subsequent flash

```bash
west flash --domain stm32h7s78dk_demo
```

The application uses the board's onboard ST-LINK debugger.

---
