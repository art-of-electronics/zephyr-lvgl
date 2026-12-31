# STM32H7S78-DK Demo

**Zephyr RTOS × LVGL × STM32H7**

A graphical demonstration of **Zephyr RTOS 4.5.0** and **LVGL 9.6.0** running on the STM32H7S78-DK development board.

Inspired by the *Metroid* series, the application combines interactive animations, touchscreen input, a simple physics simulation, hardware-assisted rendering, and runtime performance monitoring.

> Why a containment chamber?
>
> — Because even Metroids need a real-time operating system. 😎

---

## Gallery

| Containment Chamber | Attack! :D | Morph Ball Demo |
|:---:|:---:|:---:|
| ![Metroid](doc/img/chamber.webp) | ![Metroid](doc/img/attack.webp) | ![Morph Ball](doc/img/morphball.webp) |

---

## Hardware

| Component | Description |
|---|---|
| Development board | STM32H7S78-DK |
| Microcontroller | STM32H7S7 series, Arm Cortex-M7 |
| Display | 800 × 480 TFT LCD |
| Touchscreen | Capacitive touch |
| Display controller | LTDC, RGB888 framebuffer (24 bpp) |
| Graphics acceleration | DMA2D with LVGL software renderer |
| External RAM | 32 MiB PSRAM |
| Backlight | LPTIM1 CH2 PWM, 1 kHz |
| Debugger | Onboard ST-LINK |

The application runs from external flash and is booted by MCUboot. LVGL display buffers are allocated in external PSRAM.

## Application

The containment chamber provides two interactive demonstration modes. Press the USER button to switch between them.

### Mode 1 — Metroid

- Autonomous flight with smooth steering and wall reflection.
- Animated breathing using independent horizontal and vertical image scaling.
- Touch-triggered escape from the touch position.
- **Phazon effect**: a blue, semi-transparent sprite with pulsating opacity and randomly generated electrical discharges.
- Automatic recovery to the normal appearance; another touch restarts the effect.

### Mode 2 — Morph Ball

- Randomized entry position and rolling direction.
- Gravity-driven drop followed by wall-to-wall rolling.
- Continuous rotation synchronized with horizontal displacement.
- Green energy glow using a precomputed alpha mask.
- Touch-controlled reversal of direction.

## Implementation

- Modular C implementation with separate animation, physics, display, backlight, input, and performance monitoring modules.
- Fixed-timestep Morph Ball physics and elapsed-time-based Metroid animation.
- USER button handling through the Zephyr input subsystem, with debouncing.
- LVGL image transformations, alpha blending, and procedural line rendering.
- Reusable lightning objects created during initialization and statically allocated point arrays.
- LPTIM-based PWM backlight control.

## Performance

The application displays FPS (frames per second) and APS (animation updates per second) on the LCD. Additional render, LVGL handler, and display flush-wait timings are reported over the logging console.

Representative measurements on the STM32H7S78-DK at 800 × 480, RGB888:

| Mode | FPS | APS |
|---|---:|---:|
| Metroid | ~60 | ~60 |
| Morph Ball with glow | ~60 | ~60 |
| Metroid with active Phazon effect | ~36–44 | ~36–44 |

The Phazon effect temporarily increases the rendering workload due to image recoloring, transparency, and electrical discharges. Normal performance is restored once the effect ends.

FPS measures LVGL refresh completion events rather than the physical LCD scanout rate. APS measures animation callbacks. Both values depend on the current rendering workload.

## Configuration

The following compile-time switches allow individual visual elements to be enabled or disabled:

| File | Macro | Description |
|---|---|---|
| `src/gui.c` | `SHOW_SIGNATURE` | Display the Zephyr RTOS × LVGL signature |
| `src/gui.c` | `SHOW_PERFORMANCE` | Enable performance monitoring and the on-screen counters |
| `src/gui.c` | `PRINT_PERFORMANCE` | Print performance statistics to the logging console (when monitoring is enabled) |
| `src/gui.c` | `GRADIENT_BG` | Enable the chamber background gradient |
| `src/metroid.c` | `SHOW_PHAZON_EFFECT` | Enable the Phazon effect |
| `src/morph_ball.c` | `SHOW_BALL_GLOW` | Enable the Morph Ball energy glow |

## Build

### Environment

An initialized Zephyr workspace with the required modules, toolchain, and Python dependencies is required.

Create the Python virtual environment if it does not already exist, then activate it:

```bash
python3 -m venv ~/zephyrproject/.venv
source ~/zephyrproject/.venv/bin/activate
cd ~/zephyrproject
```

### Compile

```bash
west build -p always \
--sysbuild \
-b stm32h7s78_dk/stm32h7s7xx/ext_flash_app \
"$HOME/VSCodeProjects/zephyr-lvgl/applications/stm32h7s78dk_demo"
```

### Flash

For the initial installation, flash both MCUboot and the application:

```bash
west flash
```

For subsequent application-only updates, provided the bootloader configuration has not changed:

```bash
west flash --domain stm32h7s78dk_demo
```

The application uses the board's onboard ST-LINK debugger.

### Known build warnings

Depending on the upstream revisions, the build may report a Kconfig warning for `MCUBOOT_UPDATE_FOOTER_SIZE` and an unused-variable warning in the LVGL DMA2D deinitialization function. These originate in the upstream components and do not require local source patches for this demo.

---

*Metroid, Morph Ball, and Phazon are references to Nintendo's Metroid series. This is an unofficial embedded graphics demonstration.*
