# 🚀 Motion-Sensing Starfighter

A motion-controlled starfighter project powered by the **STM32G474RE** microcontroller and **MPU6050** accelerometer/gyroscope sensor.

The embedded firmware reads real-time acceleration data, processes body movements, detects dynamic motion events, and transmits structured telemetry to a computer through UART.

The project is designed as the motion-sensing hardware interface for a starfighter game.

---

## 📌 Project Overview

Motion-Sensing Starfighter uses physical body movements as input signals.

The MPU6050 measures three-axis acceleration. The STM32 processes the sensor readings, applies calibration and filtering, detects shield activation events, and sends the processed data to a connected computer.

### Main Features

- Real-time three-axis acceleration sensing.
- Automatic startup calibration.
- Software low-pass filtering.
- Motion dead-zone processing.
- Dynamic motion detection for Energy Shield activation.
- UART communication with a PC.
- Runtime I2C speed configuration.
- Adjustable shield activation threshold.
- I2C bus recovery mechanism.
- Register-level MPU6050 communication.

---

## 🛠 Hardware Requirements

| Component | Description |
|---|---|
| STM32 NUCLEO-G474RE | Main microcontroller board |
| MPU6050 | Three-axis accelerometer and gyroscope |
| USB connection | Power, programming, and serial communication |
| Status LED | Indicates sensor calibration status |
| Connecting wires | Hardware connections |

### Hardware Connections

#### MPU6050 to STM32G474RE

| MPU6050 Pin | STM32 Pin | Function |
|---|---|---|
| VCC | 3.3V | Power supply |
| GND | GND | Ground |
| SCL | PB8 | I2C Clock |
| SDA | PB9 | I2C Data |

Use suitable I2C pull-up resistors if they are not already provided by the sensor module.

#### Additional GPIO Connections

| STM32 Pin | Function |
|---|---|
| PA0 | Timing measurement output |
| PA2 | USART2 TX |
| PA3 | USART2 RX |
| PA5 | Status LED |

---

## 💻 Development Environment

- **Microcontroller:** STM32G474RE
- **Development IDE:** STM32CubeIDE
- **Configuration Tool:** STM32CubeMX
- **Firmware Library:** STM32CubeG4 HAL
- **Programming Language:** C
- **Compiler:** GNU Arm Embedded Toolchain
- **Communication:** I2C and UART

The project configuration was generated using STM32CubeMX 6.18.1 and STM32CubeG4 firmware package V1.6.3.

---

## 📂 Project Structure

```text
Motion-Sensing-Starfighter/
│
├── .gitattributes
│
└── ENDproject/
    │
    ├── Core/
    │   ├── Inc/
    │   │   ├── main.h
    │   │   ├── gpio.h
    │   │   ├── i2c.h
    │   │   ├── tim.h
    │   │   ├── usart.h
    │   │   └── stm32g4xx_it.h
    │   │
    │   ├── Src/
    │   │   ├── main.c
    │   │   ├── gpio.c
    │   │   ├── i2c.c
    │   │   ├── tim.c
    │   │   ├── usart.c
    │   │   ├── stm32g4xx_it.c
    │   │   └── system_stm32g4xx.c
    │   │
    │   └── Startup/
    │
    ├── Drivers/
    │
    ├── Debug/
    │
    ├── ENDproject.ioc
    ├── STM32G474RETX_FLASH.ld
    └── STM32G474RETX_RAM.ld
```

### Important Source Files

| File | Responsibility |
|---|---|
| main.c | Main application, sensor processing, calibration, UART commands |
| i2c.c | MPU6050 communication and I2C bus recovery |
| i2c.h | I2C timing parameters and function declarations |
| usart.c | UART configuration |
| tim.c | TIM6 periodic interrupt configuration |
| gpio.c | GPIO initialization |
| stm32g4xx_it.c | Interrupt service routines |
| ENDproject.ioc | STM32CubeMX peripheral configuration |

---

## ⚙️ System Architecture

```text
          MPU6050 Sensor
                 |
                 | I2C1
                 |
          STM32G474RE
                 |
        +--------+--------+
        |        |        |
     Calibration Filter  Motion
        |        |      Detection
        |        |        |
        +--------+--------+
                 |
           UART USART2
                 |
                 v
             PC Client
                 |
                 v
          Starfighter Game
```

The STM32 handles sensor acquisition and motion processing. The PC application can consume the serial telemetry to control the starfighter game.

---

## 📡 Communication Configuration

### I2C

The project uses I2C1 to communicate with the MPU6050.

| Parameter | Setting |
|---|---|
| Peripheral | I2C1 |
| Address | 0x68 |
| SCL | PB8 |
| SDA | PB9 |
| Standard Speed | 100 kHz |
| Fast Speed | 400 kHz |
| Addressing Mode | 7-bit |

The firmware supports runtime I2C speed switching.

```c
#define I2C_TIMING_100K   0x40B285C2
#define I2C_TIMING_400K   0x40621236
```

The I2C peripheral timing values are configured for the project's 170 MHz peripheral clock.

### UART

USART2 is used for communication between the STM32 and the PC.

| Parameter | Setting |
|---|---|
| Peripheral | USART2 |
| Baud Rate | 115200 |
| Data Bits | 8 |
| Stop Bits | 1 |
| Parity | None |
| Mode | TX/RX |
| Flow Control | None |
| TX | PA2 |
| RX | PA3 |

---

## 🎮 Motion Processing

### 1. Sensor Initialization

At startup, the firmware reads the MPU6050 WHO_AM_I register.

```c
#define MPU6050_ADDR        0x68U
#define MPU_REG_WHO_AM_I    0x75U
```

The expected device identification value is:

```text
0x68
```

When the sensor is detected successfully, the firmware:

1. Wakes up the MPU6050.
2. Configures the digital low-pass filter.
3. Performs automatic zero calibration.
4. Starts the TIM6 sampling interrupt.
5. Enables UART reception interrupts.

If sensor identification fails, the status LED flashes as an error indication.

### 2. Automatic Calibration

The system collects 50 sensor samples with approximately 20 ms between samples.

The average readings become the baseline offsets.

```c
base_ax = (int32_t)(sum_x / valid);
base_ay = (int32_t)(sum_y / valid);
base_az = (int32_t)(sum_z / valid);
```

This helps remove the initial resting orientation and gravity-related offset from subsequent motion readings.

### 3. Acceleration Conversion

The MPU6050 is configured for ±2g acceleration range.

The conversion uses:

```c
int32_t mg_x = (rx * 1000) / 16384;
int32_t mg_y = (ry * 1000) / 16384;
int32_t mg_z = (rz * 1000) / 16384;
```

The resulting values are expressed in milligravity (mg).

### 4. Low-Pass Filtering

A first-order low-pass filter smooths sudden fluctuations.

```c
filt_ax = (filt_ax * 3 + mg_x) / 4;
filt_ay = (filt_ay * 3 + mg_y) / 4;
filt_az = (filt_az * 3 + mg_z) / 4;
```

The filter uses an alpha value of 0.25.

### 5. Dead-Zone Processing

Small movements are ignored to reduce unwanted game movement while standing still.

```c
int32_t out_x = (abs(filt_ax) < 40) ? 0 : filt_ax;
int32_t out_y = (abs(filt_ay) < 40) ? 0 : filt_ay;
int32_t out_z = (abs(filt_az) < 40) ? 0 : filt_az;
```

The dead-zone threshold is ±40 mg.

### 6. Energy Shield Detection

The firmware calculates the sum of the absolute acceleration values:

```c
int32_t dyn_peak =
    abs(mg_x) + abs(mg_y) + abs(mg_z);

uint8_t shield =
    (dyn_peak > shield_th_mg) ? 1 : 0;
```

The default threshold is:

```c
int32_t shield_th_mg = 800;
```

When the acceleration sum exceeds the configured threshold, the shield flag becomes 1.

The threshold can be changed through UART commands.

---

## ⏱ Sampling and Interrupt System

TIM6 generates a periodic interrupt every 10 ms.

```c
sample_flag = 1;
```

This produces a sampling frequency of:

```text
100 Hz
```

The main loop checks the sampling flag and performs sensor reading and UART transmission outside the interrupt callback.

This keeps the interrupt routine short and simple.

---

## 📨 UART Command Reference

The firmware supports commands sent from a PC serial terminal.

Each command should be terminated with a newline or Enter.

| Command | Description |
|---|---|
| `SPD:100` | Set I2C speed to 100 kHz |
| `SPD:400` | Set I2C speed to 400 kHz |
| `TH:800` | Set shield threshold to 800 mg |
| `DLPF:3` | Configure MPU6050 digital low-pass filter |
| `CAL` | Request a new zero calibration |
| `REG` | Read and report diagnostic register values |

### Command Examples

Change I2C speed:

```text
SPD:400
```

Change shield activation threshold:

```text
TH:1000
```

Request recalibration:

```text
CAL
```

Read diagnostic information:

```text
REG
```

The `REG` command returns a diagnostic response containing:

- WHO_AM_I
- I2C TIMINGR
- I2C CR2
- I2C ISR

The other configuration commands do not currently send a confirmation response.

---

## 📦 UART Data Packet Format

The firmware transmits sensor information using the `$STAR` packet identifier.

### Packet Structure

```text
$STAR,x,y,z,shield,nack_count,i2c_speed,raw_hex
```

Where:

| Field | Description |
|---|---|
| `$STAR` | Packet identifier |
| x | Filtered X-axis acceleration (mg) |
| y | Filtered Y-axis acceleration (mg) |
| z | Filtered Z-axis acceleration (mg) |
| shield | Energy Shield flag (0 or 1) |
| nack_count | Total I2C NACK/error counter |
| i2c_speed | Current I2C speed in kHz |
| raw_hex | Six raw sensor data bytes in hexadecimal |

The final six raw bytes are separated by spaces.

### Example Packet

```text
$STAR,25,-18,42,0,0,100,00 19 FF EE 00 2A
```

The packet ends with:

```text
\r\n
```

A PC application can parse this packet to obtain real-time motion information.

---

## 🔧 I2C Error Handling

The project includes a custom I2C bus recovery mechanism.

When an I2C transaction times out, the firmware:

1. Disables the I2C peripheral.
2. Temporarily changes PB8 into GPIO mode.
3. Generates nine SCL clock pulses.
4. Restores PB8 to its I2C alternate function.
5. Clears relevant I2C error flags.
6. Re-enables the I2C peripheral.

This mechanism attempts to release a sensor that is holding the I2C bus.

The firmware also tracks failed sensor reads using `nack_err_cnt`.

---

## 🚀 Getting Started

### 1. Clone the Repository

```bash
git clone https://github.com/b11413104-gif/Motion-Sensing-Starfighter.git
```

### 2. Open STM32CubeIDE

Open STM32CubeIDE and import the project from the repository.

Select the `ENDproject` directory as the project location.

### 3. Connect the Hardware

Connect the MPU6050 to the NUCLEO-G474RE according to the hardware connection table.

Check the power supply, common ground, and I2C pull-ups.

### 4. Build the Project

In STM32CubeIDE:

1. Select the `ENDproject` project.
2. Click **Project → Build Project**.
3. Check the Console for compilation errors.

### 5. Flash the Firmware

Connect the NUCLEO-G474RE through USB.

Select **Run → Debug** or **Run → Run** to program the microcontroller.

### 6. Open a Serial Terminal

Configure the serial terminal:

```text
Baud Rate: 115200
Data Bits: 8
Parity: None
Stop Bits: 1
Flow Control: None
```

Select the appropriate COM port.

After startup, the STM32 begins transmitting `$STAR` sensor packets when sensor reads succeed.

---

## 🧪 Testing and Debugging

Recommended tests:

| Test | Expected Result |
|---|---|
| Sensor connection | WHO_AM_I returns 0x68 |
| Startup calibration | Status LED indicates calibration completion |
| Stationary sensor | Acceleration output remains near zero |
| Sensor movement | X/Y/Z readings change |
| Shield threshold | Shield flag changes when threshold is exceeded |
| UART commands | Configuration changes are applied |
| I2C speed switching | Communication operates at the selected speed |
| I2C timeout | Bus recovery routine is invoked |

### Timing Measurement

PA0 is configured as a timing measurement output.

It is set HIGH during the sensor reading and UART transmission process and set LOW when the operation finishes.

An oscilloscope or logic analyzer can be connected to PA0 to measure the processing interval.

---

## 📁 Current Project Scope

This repository currently contains the STM32 firmware and its CubeIDE project configuration.

The PC-side game interface, graphical rendering, and complete game logic are not included in the current repository contents.

The `$STAR` serial protocol provides the interface for a separate PC application.

---

## 🔮 Future Improvements

- Develop the PC-side starfighter game interface.
- Add configurable motion sensitivity.
- Improve motion recognition and calibration.
- Add communication packet validation.
- Add UART command acknowledgements.
- Implement more robust sensor disconnection handling.
- Add additional game actions and movement modes.

---

## 👨‍💻 Author

**GitHub:** [b11413104-gif](https://github.com/b11413104-gif)

**Repository:** [Motion-Sensing-Starfighter](https://github.com/b11413104-gif/Motion-Sensing-Starfighter)

---

## 📄 License

The STM32-generated source files contain STMicroelectronics license notices.

Check the applicable STM32Cube firmware package license terms before redistributing or modifying third-party components.
