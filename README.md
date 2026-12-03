# Power Window Anti-Pinch Controller

STM32F407 firmware for an automotive power window with one-touch operation and
anti-pinch protection. A DC gear motor with a Hall encoder drives the window
regulator through a BTS7960 H-bridge. The controller detects an obstacle from
the motor current, the glass speed and stall, then brakes and reverses the glass
before the clamping force builds up. The approach follows FMVSS 118 / ECE R21.

![MCU](https://img.shields.io/badge/MCU-STM32F407VG-03234B) ![HAL](https://img.shields.io/badge/STM32-HAL-blue) ![Build](https://img.shields.io/badge/build-CMake%20%7C%20Keil%20%7C%20CMSIS--Toolbox-informational) ![License](https://img.shields.io/badge/license-MIT-green)

## Features

- **One-touch and manual modes.** A short press (under 400 ms) runs the glass to the end
  stop. A long press moves it only while the button is held. Any press during an
  automatic move stops the glass.
- **Anti-pinch while closing.** Three independent criteria, each confirmed over 30 ms:
  - The motor current rises above the learned running current by a set margin.
  - The glass speed falls below a fraction of the learned speed.
  - The encoder shows no edges for 150 ms while the motor is driven (stall).

  On detection the motor is braked and reversed to at least 200 mm opening.
- **Jam while opening.** The motor is braked and stopped without reversing, because
  reversing would close the window. A DTC is stored.
- **Adaptive references.** The running current and speed are learned continuously, so
  the thresholds follow seal ageing, temperature and supply voltage.
- **Inrush blanking.** Detection is suppressed during the soft-start ramp and for 150 ms after it.
- **End-stop handling.**
  - A stall in the top seal zone means the window is closed.
  - A stall at the bottom means it is fully open.
  - Both re-reference the position.
- **Normalization.** Until the position is learned, one-touch up is locked and closing is
  hold-to-run only. Holding UP for 1 s against the top stop, or opening fully, learns the reference.
- **Hardware protection.**
  - A hard over-current limit.
  - Detection of the BTS7960 fault signal (its IS pin saturates).
  - A maximum continuous run time of 8 s.
- **Sensor diagnostics with graceful degradation.**
  - Encoder: a stuck phase A or B is detected. The x4 counter dithers, so edge activity is
    high but net travel is near zero. A missing encoder signal is detected when the motor
    draws current but the encoder shows no edges.
  - Current sensor: the zero offset is checked for plausibility and ADC timeouts are detected.
  - With a failed encoder the window falls back to hold-to-run with current-only detection.
- **Diagnostic trouble codes** with occurrence counters, reported over SEGGER RTT
  together with a 10 Hz telemetry line.

## Architecture

The firmware uses a layered, AUTOSAR-inspired structure. Each layer depends only on the layers below it.

```mermaid
flowchart TB
    subgraph APP[Application]
        WC[window_ctrl<br/>state machine, anti-pinch]
    end
    subgraph SRV[Services]
        OS[os_if<br/>1/10/100 ms scheduler]
        DG[diag<br/>DTC store, RTT report]
    end
    subgraph ECUAB[ECU abstraction]
        MI[motor_if<br/>run, stop, brake]
        HI[hall_if<br/>position, speed]
        CI[current_if<br/>filter, zero cal, faults]
    end
    subgraph MCAL[Microcontroller abstraction]
        MO[motor<br/>TIM2 PWM, ramp]
        EN[encoder<br/>TIM5 x4, plausibility]
        AD[adc<br/>ADC1 IN10]
        BT[button<br/>debounce]
        DO[dio<br/>LEDs]
    end
    WC --> MI & HI & CI & DG & BT & DO
    OS --> WC
    MI --> MO
    HI --> EN
    CI --> AD
```

### Window state machine

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> MANUAL_UP: UP pressed
    IDLE --> MANUAL_DOWN: DOWN pressed
    MANUAL_UP --> AUTO_UP: released < 400 ms (normalized)
    MANUAL_DOWN --> AUTO_DOWN: released < 400 ms
    MANUAL_UP --> IDLE: released
    MANUAL_DOWN --> IDLE: released
    MANUAL_UP --> PINCH_REVERSE: obstacle
    AUTO_UP --> PINCH_REVERSE: obstacle / over-current
    MANUAL_UP --> NORMALIZE: stall, not normalized
    NORMALIZE --> BLOCKED: UP held 1 s (position learned)
    AUTO_UP --> BLOCKED: top stop / any button
    AUTO_DOWN --> BLOCKED: bottom stop / jam / any button
    PINCH_REVERSE --> BLOCKED: reversal complete
    BLOCKED --> IDLE: all buttons released
```

### Scheduling

| Task | Period | Work |
|---|---|---|
| TIM3 interrupt | 5 ms | Button debouncing |
| `task_1ms` | 1 ms | Encoder sampling and plausibility, current sampling and filter |
| `task_10ms` | 10 ms | Kinematics, window state machine, motor ramp |
| `task_100ms` | 100 ms | DTC reporting, telemetry |

The scheduler records each task's worst-case execution time with the DWT cycle counter and counts missed activations.

## Hardware

| Function | Part | STM32F407 pin |
|---|---|---|
| MCU board | STM32F4DISCOVERY (STM32F407VGT6, 168 MHz) | |
| H-bridge | BTS7960 (43 A) | RPWM: PA5 (TIM2_CH1, up), LPWM: PB3 (TIM2_CH2, down), 10 kHz |
| Current sense | BTS7960 R_IS/L_IS into 1 kΩ | PC0 (ADC1_IN10) |
| Motor | GA25-370 12 V gear motor, 1:45, 11 PPR Hall encoder | A: PA0, B: PA1 (TIM5 encoder mode) |
| Buttons | Window up / down, active low | PB9 / PC15 |
| LEDs | Moving up / moving down or fault | PD13 / PD15 |
| Debug | J-Link / ST-Link, SEGGER RTT | SWD |

![GA25-370 encoder motor](docs/images/ga25_370_encoder.png)

Measured mechanics: 99 encoder counts per mm of glass travel and 400 mm of total travel.
All thresholds are in [`app_config.h`](firmware/STM32CubeMX/STM32F407VGTx/STM32CubeMX/app/app_config.h).

## Repository layout

```
power-window-anti-pinch/
├── firmware/
│   ├── CMakeLists.txt               GCC build (CI)
│   ├── cmake/                       toolchain file, linker script
│   ├── CubeMX.csolution.yml         CMSIS-Toolbox solution (Arm Compiler 6, VS Code)
│   ├── CubeMX.cproject.yml
│   └── STM32CubeMX/STM32F407VGTx/STM32CubeMX/
│       ├── STM32CubeMX.ioc          CubeMX configuration
│       ├── Src/, Inc/               CubeMX-generated startup code and main.c
│       ├── app/                     window_ctrl, app_config.h
│       ├── bsw/
│       │   ├── mcal/                adc, button, dio, encoder, motor
│       │   ├── ecuab/               current_if, hall_if, motor_if
│       │   └── services/            diag, os_if
│       ├── External_Lib/SEGGER_RTT/
│       ├── Drivers/                 STM32F4 HAL, CMSIS
│       └── MDK-ARM/                 Keil µVision project
└── docs/images/
```

## Build

**GCC and CMake** (Arm GNU Toolchain, CMake 3.22 or later, Ninja):

```bash
cmake -S firmware -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build        # build/power_window_anti_pinch.{elf,hex,bin}
```

**Keil MDK.** Open `firmware/STM32CubeMX/STM32F407VGTx/STM32CubeMX/MDK-ARM/STM32CubeMX.uvprojx`.

**VS Code with Keil Studio / CMSIS-Toolbox.** Open `firmware/CubeMX.csolution.yml`.

Flash with J-Link or ST-Link, then open J-Link RTT Viewer. Example output (values are illustrative):

```
AUTO_UP pos=212.4 mm spd=63 mm/s cur=1480 mA ref=1460 cal=1 dtc=0x000
DTC PINCH SET (count 1)
REVERSE pos=208.9 mm spd=-12 mm/s cur=3920 mA ref=1460 cal=1 dtc=0x080
```

## Calibration

1. After power-up, hold **UP** until the glass reaches the top stop. Keep holding for 1 s to
   normalize. One-touch up is enabled from then on.
2. Run a few full cycles so the current and speed references settle.
3. Adjust `PINCH_CUR_DELTA_MA`, `PINCH_SPEED_RATIO` and `STALL_TIME_MS` with a pinch force
   gauge (100 N limit, 10 N/mm test rods per FMVSS 118). Then verify reversal across the whole
   4–200 mm opening range.

## License

MIT, see [LICENSE](LICENSE). STM32 HAL/CMSIS and SEGGER RTT keep their own licenses.
