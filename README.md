# STM32-MICROROS

STM32CubeIDE firmware project for the **7Semi STM32G070KBT6**
development board. The project is intended to provide a microcontroller
platform for motor control and future micro-ROS communication with ROS 2
on a Jetson Orin Nano.

> **Status:** PB1 LED blinking was tested successfully in the earlier
> development work. The supplied CubeMX project configuration includes
> FreeRTOS (CMSIS-RTOS v2) and USART1. The motor-driver pin mapping
> below is taken from the firmware comment screenshot. End-to-end
> micro-ROS communication and motor operation are not claimed as
> verified by the configuration files supplied here.

## Hardware

  ----------------------------------------------------------------------
  Hardware               Role                   Notes
  ---------------------- ---------------------- ------------------------
  7Semi STM32G070KBT6    Main microcontroller   Project target in the
  development board                             CubeMX file is
                                                STM32G070KBTx, LQFP32

  ST-Link V2             Programming and        SWD interface
                         debugging              

  L298 motor-driver      Drives two DC motors   Firmware comment labels
  board                                         the motor-control
                                                section
                                                `L298D MOTOR CONTROL`;
                                                check the exact
                                                IC/module marking on
                                                your hardware

  CH340 USB-to-UART      USB serial interface   Intended for the
  adapter                                       STM32-to-Jetson serial
                                                link; confirm wiring
                                                before use

  Jetson Orin Nano       ROS 2 host             ROS 2 Humble on Ubuntu
                                                22.04, as used in the
                                                development setup

  DC motors and motor    Motor load and supply  Motor voltage/current
  power supply                                  requirements must match
                                                the motors and driver
                                                board

  Jumper wires and USB   Interconnections       Use appropriate 3.3 V
  cables                                        logic for STM32 signals
  ----------------------------------------------------------------------

## Motor-driver connections

The following pin assignments are transcribed from the firmware comment
screenshot supplied for this project.

  Motor-driver signal   STM32 pin             Purpose
  --------------------- --------------------- ---------------------------
  IN1                   PB2                   Motor A direction input 1
  IN2                   PB3                   Motor A direction input 2
  IN3                   PB4                   Motor B direction input 1
  IN4                   PB5                   Motor B direction input 2
  ENA                   Driver-board jumper   Motor A enable
  ENB                   Driver-board jumper   Motor B enable

### Wiring diagram

``` text
STM32G070KBT6                         L298 motor-driver board
---------------                       ----------------------
PB2  --------------------------------> IN1
PB3  --------------------------------> IN2
PB4  --------------------------------> IN3
PB5  --------------------------------> IN4

ENA jumper on driver board ----------> ENA held enabled
ENB jumper on driver board ----------> ENB held enabled

Motor A -----------------------------> OUT1 and OUT2
Motor B -----------------------------> OUT3 and OUT4

External motor supply (+) -----------> Motor supply input (+)
External motor supply (-) -----------> GND
STM32 GND ---------------------------> GND (shared ground)
```

**Important details**

-   The firmware comments specify that ENA and ENB use the motor-driver
    board's jumpers. They do not specify STM32 GPIO connections for
    these enable inputs.
-   With the enable jumpers installed, the corresponding driver channels
    are enabled continuously. The shown pin mapping therefore provides
    direction control through IN1--IN4; it does not show STM32 PWM speed
    control.
-   Connect the STM32 ground and motor-driver ground together. The motor
    supply negative must also connect to this common ground.
-   Power the motors from a separate supply that matches the motors and
    the exact driver board. Do not power motors from STM32 GPIO pins or
    the 3.3 V rail.
-   Do not connect the motor supply voltage to STM32 pins. Confirm the
    driver board's logic-input compatibility with 3.3 V before
    connecting it.
-   Motor outputs and supply-terminal labels can vary by board. Follow
    the labels printed on the actual module.

### Direction-control logic

For each motor, the two input pins determine the polarity applied to
that motor:

  Input 1   Input 2   Typical H-bridge behaviour
  --------- --------- ----------------------------------------------
  LOW       LOW       Stop / coast, depending on driver and wiring
  HIGH      LOW       Rotate in one direction
  LOW       HIGH      Rotate in the opposite direction
  HIGH      HIGH      Brake / stop state, depending on driver

The physical forward/reverse direction depends on motor wiring and
mounting. Confirm the behaviour with the wheels/motors safely lifted
before operating the robot on the ground.

## ST-Link V2 programming connection

``` text
ST-Link V2                         STM32G070KBT6 board
-----------                        -------------------
SWDIO       ----------------------> SWDIO
SWCLK       ----------------------> SWCLK
GND         ----------------------> GND
VTref       ----------------------> Target 3.3 V reference
NRST        ----------------------> NRST (optional)
```

Use the pin labels on the board and programmer. VTref is a
target-voltage reference; do not assume it is a power output. Power the
board according to its hardware documentation and avoid powering it from
two sources simultaneously.

## USART1 serial connection

The supplied `microROS_STM32.ioc` configuration assigns USART1 to PA9
and PA10.

``` text
STM32G070KBT6                    CH340 USB-to-UART adapter
---------------                  ------------------------
PA9  (USART1_TX) --------------> RXD
PA10 (USART1_RX) <-------------- TXD
GND              -------------- GND

CH340 USB ----------------------> Jetson Orin Nano USB port
```

UART TX and RX are crossed: STM32 TX connects to adapter RX, and STM32
RX connects to adapter TX. Use a common ground and verify that the
adapter's UART signal levels are 3.3 V compatible. The `.ioc` file
configures USART1 asynchronous mode but does not, by itself, establish
the final baud rate or prove that serial communication works.

## Intended micro-ROS architecture

``` text
STM32G070KBT6
  micro-ROS client firmware
        |
        | USART1 (PA9 TX / PA10 RX)
        |
CH340 USB-to-UART adapter
        |
        | USB
        |
Jetson Orin Nano
  micro-ROS Agent
        |
ROS 2 Humble
```

This is the intended architecture discussed for the project. It should
not be interpreted as confirmation of a successful end-to-end micro-ROS
connection.

## STM32CubeMX configuration

The supplied `microROS_STM32.ioc` file specifies:

-   **MCU:** STM32G070KBTx
-   **Package:** LQFP32
-   **System clock:** 16 MHz
-   **USART1:** Asynchronous mode
    -   PA9: USART1_TX
    -   PA10: USART1_RX
-   **RTOS:** FreeRTOS with CMSIS-RTOS v2
-   **Configured tasks:**
    -   `defaultTask` --- stack allocation 128
    -   `microROSTask` --- stack allocation 1028
-   **FreeRTOS total heap:** 8192 bytes

The supplied `.ioc` file does not list PB2--PB5 as configured GPIO
signals. Those motor-driver assignments are taken from the firmware
comment screenshot and should be checked against the actual source code
and CubeMX pin configuration before building or wiring.

## Development status

### Tested in earlier development

-   STM32CubeIDE project setup and embedded C development.
-   ST-Link V2 programming/debugging workflow.
-   GPIO output and LED blinking on PB1.

### Present in supplied configuration or project notes

-   FreeRTOS / CMSIS-RTOS v2 configuration.
-   USART1 assignment on PA9 and PA10.
-   Motor-driver input mapping from the supplied firmware comment: PB2,
    PB3, PB4 and PB5.
-   ENA and ENB assigned to driver-board jumpers in that comment.

### Not verified by the supplied files alone

-   Actual motor rotation and direction tests.
-   PWM speed control.
-   CH340-to-STM32 serial communication.
-   micro-ROS client-to-Agent communication and ROS 2 topic exchange.

## Build, flash and debug

1.  Install STM32CubeIDE and the STM32CubeG0 firmware package required
    by the project.

2.  Clone the repository:

    ``` bash
    git clone https://github.com/ve-sam/STM32-MICROROS.git
    ```

3.  In STM32CubeIDE, select **File → Import → Existing Projects into
    Workspace** and select the cloned project folder.

4.  Open `microROS_STM32.ioc` to inspect the CubeMX configuration.

5.  Build the project in STM32CubeIDE.

6.  Connect the ST-Link V2 using the SWD connections described above.

7.  Use the project's ST-Link debug configuration to program or debug
    the board.

## Repository files

-   `microROS_STM32.ioc` --- STM32CubeMX configuration
-   `.project`, `.cproject`, `.mxproject` --- STM32CubeIDE / CubeMX
    project metadata
-   `Makefile` --- build configuration
-   `startup_stm32g070xx.s` --- startup code and interrupt vector table
-   `STM32G070KBTX_FLASH.ld`, `STM32G070xx_FLASH.ld` --- linker scripts
-   `microROS_STM32 Debug.launch` --- debug launch configuration

## micro-ROS next steps

To document the system as operational, add and verify the micro-ROS
client source and required library, implement and test the serial
transport, confirm the matching Agent serial device and baud rate on the
Jetson, and demonstrate a ROS 2 topic or service exchange with the STM32
client.

## License

Add a license file before distributing this repository. Retain the
applicable STMicroelectronics and third-party notices for vendor or
micro-ROS code included in the project.
