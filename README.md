# STM32F407 Bare-Metal TFT Display Driver (ILI9341 / ST7789) — v2.3 with DMA

A register-level display driver and graphics projects for the **STM32F407VG** microcontroller driving a 240×320 SPI TFT module with an **ILI9341 or ST7789-type** controller — written from the reference manual and datasheet **without STM32 HAL**, using ST's CMSIS device header for register definitions. The driver is packaged as a reusable BSP static library (`libbsp_lcd.a`) consumed by multiple demo applications.

**New in v2.0:** pixel data is streamed to the panel by **DMA (DMA1 Stream 4 → SPI2 TX)** with a transfer-complete interrupt. The CPU only sets up each transfer and is free while the pixels are sent, so the slideshow runs as a **non-blocking super-loop** with animated slide transitions.

## 🎬 Demo

*Image slideshow with DMA slide transitions:*

<img src="Display/output_video/slide_show_dma.gif" width="240" alt="Sunset and night images changing on the TFT with wipe and slide transitions"/>

*VIBGYOR color-bar test pattern:*

<img src="Display/output_video/vibgyor_bar.gif" width="240" alt="VIBGYOR color bars on ILI9341"/>

## Highlights

- **No STM32 HAL** — peripherals are programmed directly through their registers, following the STM32F407 reference manual (RM0090). Register definitions come from ST's CMSIS device header (`common/stm32f407xx.h`); the bit and field helpers (`common/reg_util.h`) are hand-written.
- **DMA pixel streaming (v2.0)** — SPI2 TX is fed by DMA1 Stream 4 in 16-bit mode, straight from images in flash or from RAM buffers. Full frames (76,800 pixels) are larger than one DMA transfer allows (65,535 items), so the stream runs in **double-buffer mode** and sends each frame as two halves.
- **Interrupt-driven completion** — the DMA transfer-complete interrupt marks the end of a frame; the application polls a flag instead of busy-waiting on the SPI, and a minimal hand-written NVIC layer (`common/nvic.h`) enables the interrupt without the CMSIS core headers. Transfer errors are cleared and reported instead of hanging the application.
- **Reusable BSP architecture** — the ILI9341 driver (`bsp_lcd`) builds as a static library with a clean public API (`bsp_lcd.h`), keeping applications decoupled from panel and pin details. Command/register definitions live in `ili9341_reg.h`; DMA handling lives in `dma_lcd.c`.
- **Non-blocking super-loop** — a 1 ms SysTick time base (`systick.c`) controls how long each slide is shown and blinks the board LEDs, without delay loops.
- **Animated slide transitions** — four transitions (top→bottom, bottom→top, right→left, left→right), chosen at random using the STM32F407's **hardware true random number generator (TRNG)**.
- **Custom link-time configuration** — separate linker scripts for FLASH (`STM32F407VGTX_FLASH.ld`) and RAM execution (`STM32F407VGTX_RAM.ld`), plus the Cortex-M4 startup file with the vector table and reset handler.
- **Image rendering from C arrays** — the slideshow app renders full-frame **240×320** RGB565 images stored as `const` pixel arrays in flash (`image_sunset.c`, `image_night.c`), converted from PNG with `tools/png_to_rgb565.py`.

## Hardware

| Item | Details |
|---|---|
| MCU board | STM32F407 Discovery (STM32F407VGT6, Cortex-M4 @ 168 MHz) |
| Display | 2.8" SPI TFT module, 240×320, RGB565; ILI9341 or ST7789-type controller (`LCD_PANEL_ST7789` in `bsp_lcd.h`) |
| Interface | SPI2, up to 21 MHz (APB1 42 MHz / 2) — commands by polling, pixel data by DMA |
| DMA | DMA1 Stream 4, Channel 0 (SPI2_TX), memory → peripheral |
| Debug probe | On-board ST-LINK |

### Wiring

| ILI9341 pin | STM32 pin | Function |
|---|---|---|
| SCK | PB13 | SPI2 clock |
| SDI (MOSI) | PB15 | SPI2 data out (MCU → LCD) |
| SDO (MISO) | PC2 | SPI2 data in (LCD → MCU) |
| CSX | PD11 | Chip select |
| DCX | PD9 | Data/Command select |
| RESX | PD10 | Panel reset |

Pin assignments are defined in `bsp_lcd/Inc/bsp_lcd.h` (`LCD_*_PIN` / `LCD_*_PORT` macros).

## Repository structure

```
tools/png_to_rgb565.py       # PNG -> C array converter for slideshow images
Display/
├── common/                  # Shared bare-metal headers
│   ├── stm32f407xx.h        #   ST CMSIS device header (register definitions)
│   ├── reg_util.h           #   Register set/clear/read-modify-write helpers
│   └── nvic.h               #   Minimal NVIC enable/priority helpers (no CMSIS)
├── bsp_lcd/                 # ILI9341 driver — builds as static library
│   ├── Inc/bsp_lcd.h        #   Public driver API
│   ├── Inc/ili9341_reg.h    #   ILI9341 command & register definitions
│   ├── Inc/dma_lcd.h        #   DMA interface used by the driver
│   ├── Src/bsp_lcd.c        #   Init sequence, windowing, pixel/frame writes
│   └── Src/dma_lcd.c        #   DMA1 Stream 4 setup, transfer start, TC interrupt handler
├── 001_Vibgyor_bars/        # App: VIBGYOR color-bar test pattern
└── slide_show/              # App: image slideshow with DMA slide transitions
    ├── Inc/rng.h
    ├── Src/main.c           #   Super-loop, transition state machine
    ├── Src/rng.c            #   Hardware TRNG driver (random transition choice)
    ├── Src/systick.c        #   1 ms time base
    ├── Src/image_sunset.c   #   Image data as C array (240×320 RGB565)
    ├── Src/image_night.c    #   Image data as C array (240×320 RGB565)
    ├── Startup/startup_stm32f407vgtx.s
    ├── STM32F407VGTX_FLASH.ld
    └── STM32F407VGTX_RAM.ld
```

## How it works

1. **Clock & GPIO bring-up** — RCC and GPIO registers are programmed directly: 168 MHz system clock from the PLL, peripheral clocks enabled, alternate-function pins configured for SPI2. The PLL's Q output is set to 48 MHz for the TRNG.
2. **Panel initialization** — `bsp_lcd` sends the power-on sequence for the selected controller (sleep-out, pixel format, memory access control, display-on) as command/parameter transactions over polled 8-bit SPI.
3. **Drawing** — the driver exposes window-addressing primitives (column/page address set + memory write). For each image or strip, the CPU sets the window and sends the memory-write command; the pixel data that follows is handed to DMA.
4. **DMA transfer** — SPI2 switches to 16-bit frames, CSX goes low, and DMA1 Stream 4 streams RGB565 pixels from memory to `SPI2->DR`. The transfer-complete interrupt sets a `dma_done` flag; the driver then waits for the SPI to finish shifting out (BSY = 0), raises CSX and returns SPI2 to 8-bit mode for the next command.
5. **Slideshow** — images are converted offline from PNG to RGB565 C arrays. `main.c` runs a super-loop: whenever the previous transfer has finished, it starts the next step of the current transition, so the CPU is free while the pixels are sent. SysTick times how long a finished slide stays on screen.

### DMA configuration

| Setting | Value |
|---|---|
| Stream / channel | DMA1 Stream 4, Channel 0 (SPI2_TX) |
| Direction | Memory → peripheral (`SPI2->DR`) |
| Data size | 16-bit memory, 16-bit peripheral (one RGB565 pixel per item) |
| Addressing | Memory increment, fixed peripheral address |
| Mode | Double-buffer: each transfer is split into two halves (M0AR / M1AR) |
| Interrupts | Transfer complete (TCIE) and transfer error (TEIE) via NVIC, priority 5 |
| SPI | `TXDMAEN` set per transfer, cleared when the transfer is complete |

### Driver API (DMA path)

```c
/* Start drawing: sets the window, sends the GRAM command and starts the DMA.
 * Returns immediately; len is in pixels. */
void LCD_display_image(const uint8_t *buffer, uint32_t len_in_pixels, const lcd_context_t *context);

/* Non-blocking: true when the last DMA transfer has finished
 * (also raises CSX and restores 8-bit SPI for commands). */
bool LCD_dma_transfer_status_check(void);

/* Blocking: wait until the last DMA transfer has finished. */
void LCD_dma_wait(void);

/* True if a transfer was aborted by a DMA error since the last call. */
bool LCD_dma_error_check_and_clear(void);
```

Typical non-blocking use in the super-loop:

```c
for(;;)
{
    if(LCD_dma_transfer_status_check())     /* previous transfer done? */
    {
        /* start the next transition step (one LCD_display_image call) */
    }
    /* other work here runs while the DMA sends pixels */
}
```

### Slide transitions

| Transition | How it is drawn |
|---|---|
| Top → bottom | The window grows from the top of the screen; each step streams the bottom rows of the image straight from flash. |
| Bottom → top | The window grows upwards from the bottom of the screen, streaming the top rows of the image. |
| Right → left / left → right | The new image is uncovered in 4-pixel-wide strips, one every 10 ms. Each strip is copied to a RAM buffer and sent by DMA. Every pixel is written only once, so the transition does not flicker. |

### Throughput

At 21 MHz SPI, one full 240×320 RGB565 frame is 76,800 × 16 bits ≈ **58.5 ms** on the wire, a theoretical upper limit of about **17 frames per second**. In the polled v1 driver, the CPU was busy for that entire time; with DMA it is free during the transfer.

## Building & flashing

Projects are STM32CubeIDE projects (arm-none-eabi-gcc):

1. `git clone https://github.com/sivaUrs/STM32-TFT-Interfacing.git`
2. In STM32CubeIDE: **File → Import → Existing Projects into Workspace**, select the `Display/` folder.
3. Build `bsp_lcd` first (produces `libbsp_lcd.a`). The DMA path is enabled by the preprocessor symbol `SPI_LCD_TRANSFER_VIA_DMA=1`, which is defined in the `bsp_lcd` Debug configuration.
4. Build an application project (`slide_show` or `001_Vibgyor_bars`).
   - Tip: add `bsp_lcd` under **slide_show → Properties → Project References**, so building the app rebuilds the library first.
5. Flash via the Run/Debug configuration (`slide_show.launch` included) using the on-board ST-LINK.

## Notes and limitations

- **Transfer length:** each DMA transfer is split into two equal halves, so the pixel count must be **even and at least 2**.
- **Memory:** DMA1 can read flash and SRAM1/SRAM2, but **not CCM RAM (0x1000 0000)** — DMA buffers must not be placed there.
- **Frame buffer:** a full 240×320×2 frame (150 KB) does not fit in the 128 KB of contiguous SRAM. Images are streamed from flash, and the column transitions use small strip buffers instead.

## Changelog

### v2.3 — Correct controller setup
- **Root cause found:** the demo module behaves like an **ST7789**, not an ILI9341. Command `0xC0` is a power setting on the ILI9341 but `LCMCTRL` on the ST7789, where the value `0x1B` swaps rows and columns, inverts the colors and exchanges red and blue. This most likely became visible in v2.1 because the corrected start-up delays let the panel accept the command.
- `LCD_PANEL_ST7789` in `bsp_lcd.h` now skips the ILI9341-only commands. It replaces the v2.2 setting `LCD_PANEL_ILI9342`, which only compensated for the symptoms.
- New slideshow demo GIF recorded with this version.

### v2.2 — Flicker-free wipes
- **Horizontal transitions:** the new image is uncovered in narrow strips and each pixel is written once, which removes the flicker.
- New slideshow demo GIF.

### v2.1 — Fixes
- **Clock:** the APB prescalers were never applied because already-shifted CMSIS masks were shifted a second time. APB1 now runs at 42 MHz, APB2 at 84 MHz and SPI2 at the intended 21 MHz. Added `REG_SET_FIELD` for CMSIS masks.
- **DMA:** transfer errors are cleared and reported; previously one would have re-triggered the interrupt endlessly.
- **GPIO:** output speed is now set on the correct pins (CSX, DCX, RESX, SDO).
- **Panel start-up:** reset delays can no longer be removed by compiler optimization.
- **Slideshow:** delay loops replaced by a SysTick time base; transitions draw 8 rows or columns per step, and the last row is no longer skipped.
- New demo images and a PNG converter.

### v2.0 — DMA
- Pixel data streamed by DMA1 Stream 4 → SPI2 TX, with transfer-complete interrupt and double-buffer mode for full frames.
- Non-blocking driver API (`LCD_dma_transfer_status_check()`, `LCD_dma_wait()`) and a super-loop slideshow.
- Four animated slide transitions, chosen at random with the hardware TRNG.
- Images enlarged to the full 240×320 screen (white padding at the bottom).

### v1.0 — Polling
- Register-level ILI9341 driver over polled SPI2, packaged as `libbsp_lcd.a`.
- VIBGYOR color-bar demo and full-image slideshow.

## Roadmap

- [x] DMA-driven pixel streaming with transfer-complete interrupts
- [x] DMA transfer-error handling
- [ ] LVGL port (in progress)
- [ ] Load images from an SD card instead of flash arrays
- [ ] FreeRTOS port — render task + input task with queue-based frame requests
- [ ] Simple graphics primitives layer (lines, fonts)
- [ ] Low-power display sleep/wake

## Author

**Sivaprakash Natesan** — embedded software engineer (firmware, RTOS, embedded Linux)
[LinkedIn](https://www.linkedin.com/in/sivaprakash-natesan-43477323/) · [GitHub](https://github.com/sivaUrs)
