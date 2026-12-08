# Build the firmware

The repository contains an STM32CubeIDE project for the **STM32F405RGTX**. The project configuration targets STM32CubeF4 **1.28.1** and records STM32CubeMX **6.14.0**. The headers, source files, and linker scripts needed to compile are in [firmware](../firmware).

## Compile in STM32CubeIDE

1. Open a workspace outside the repository.
2. Select **File → Import → General → Existing Projects into Workspace**.
3. Choose the [firmware directory](../firmware) as the root, select **DirectDriveWheel**, and finish the import.
4. Choose the **Debug** configuration and select **Project → Build Project**. The build outputs go under `firmware/Debug/`.

Import the existing project and build it directly. The USB descriptors and effect integration include project-specific changes, so back up local changes before regenerating source from the [CubeMX configuration](../firmware/DirectDriveWheel.ioc).

## Run on hardware

For an end-to-end run you need the ODESC v4.2 / DRV8301 motor stage, a compatible three-phase motor, the magnetic encoder, the matching pedal and gear sensors, and a compatible SWD programmer. Review the current limits, motor direction, and encoder alignment with the hardware on a bench before issuing force commands. Use the [system design](design.md) and CubeMX pin configuration to locate the relevant firmware.

The firmware starts the motor driver and control loop during initialization. Flashing to a connected system and verifying USB reports, sensor values, and motor behavior are separate from compiling the project.

[Validation notes](validation.md) · [Technical references](references.md)
