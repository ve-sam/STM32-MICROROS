# STM32-MICROROS

STM32CubeIDE project for the **STM32G070KBT6** microcontroller,
configured for FreeRTOS (CMSIS-RTOS v2) and USART1 serial communication
as the foundation for micro-ROS integration.

## Hardware

-   **MCU:** STM32G070KBT6 (STM32G0 series, Cortex-M0+)
-   **Programmer/debugger:** ST-Link V2
-   **Debug/programming interface:** SWD
-   **Serial interface:** USART1
    -   PA9 --- USART1_TX
    -   PA10 --- USART1_RX

## Software and configuration

-   STM32CubeIDE project
-   STM32CubeMX configuration: `microROS_STM32.ioc`
-   STM32Cube firmware package: STM32Cube FW_G0 V1.6.3
-   FreeRTOS configured with CMSIS-RTOS v2
-   FreeRTOS tasks configured in the `.ioc` file:
    -   `defaultTask` --- stack allocation 128
    -   `microROSTask` --- stack allocation 1028
-   Configured FreeRTOS total heap: 8192 bytes
-   System clock configured at 16 MHz
-   GNU Arm toolchain / Makefile build configuration

## Repository contents

The repository includes the STM32CubeIDE project metadata, CubeMX `.ioc`
configuration, startup assembly, linker script(s), Makefile, and ST-Link
debug launch configuration.

The application source, generated HAL files, and micro-ROS client
implementation should be included in their respective project folders
when committed.

## Build and flash

1.  Install STM32CubeIDE and the STM32CubeG0 firmware package.

2.  Clone this repository:

    ``` bash
    git clone https://github.com/ve-sam/STM32-MICROROS.git
    ```

3.  Import the project into STM32CubeIDE using **File → Import →
    Existing Projects into Workspace**.

4.  Open `microROS_STM32.ioc` in STM32CubeMX/STM32CubeIDE if you need to
    inspect or regenerate the configuration.

5.  Build the project.

6.  Connect the ST-Link V2 to the board using SWDIO, SWCLK, GND, and the
    target reference voltage as appropriate for your board.

7.  Select the ST-Link debug configuration and program/debug the STM32.

## micro-ROS status

The project configuration identifies a FreeRTOS task named
`microROSTask` and configures USART1 on PA9/PA10. These settings provide
part of the intended micro-ROS-on-STM32 setup.

**Note:** The uploaded project configuration files alone do not verify
that the micro-ROS client is fully built, flashed, or communicating with
a micro-ROS Agent. Add the client source/library, transport
implementation, Agent settings, and test results as those stages are
completed.

## License

Add a license file before distributing this project. Check the licenses
and notices for STM32Cube firmware and any third-party micro-ROS
components included in the repository.
