<h1 align="center">Direct-Drive Force Feedback Steering Wheel</h1>

<p align="center"><strong>20 kHz motor control · USB force feedback · STM32F405</strong></p>

<p align="center">
  <img src="docs/images/wheel-cad.png" width="600" alt="CAD rendering of the custom steering wheel, direct-drive motor and controller mount">
</p>

<p align="center">
  <a href="#bench-results">Bench results</a> ·
  <a href="#how-it-works">System overview</a> ·
  <a href="docs/build.md">Build the firmware</a>
</p>

For my Computer Engineering bachelor’s thesis, I designed and built a racing simulator controller that turns in-game force effects into steering torque. A direct-drive brushless motor powers the wheel, and the same USB device reports steering, three Hall-effect pedals, and an H-pattern shifter to the PC.

## How it works

| USB force feedback | Real-time motor control | Mechanical design |
| --- | --- | --- |
| A custom USB HID/PID interface receives effects such as constant force, spring, and damper, and sends the wheel and pedal positions and gear selection back to the PC. | An interrupt-driven field-oriented control loop uses encoder position and phase-current feedback to drive the ODESC v4.2 power stage. | I designed the wheel assembly, pedals, and shifter in CAD, 3D-printed parts, and adapted the motor shaft for the magnetic encoder. |

The simulator sends force effects over USB. The effect engine combines them into a torque request. The STM32 converts this request into a current target and updates the motor PWM, then uses the encoder and measured current to close the loop. The [system design notes](docs/design.md) connect each part of that path to its implementation.

## Bench results

**The scope capture reads 20.001 kHz**, or roughly one motor-control cycle every 50 µs. The thesis prototype was also tested in Assetto Corsa with the wheel, pedals, and shifter connected.

<img src="docs/images/control-loop-scope.png" width="760" alt="Oscilloscope capture of the motor-control loop measuring approximately 20.001 kHz">

The [validation notes](docs/validation.md) include the scope capture and a host-side WheelCheck trace showing the detected USB device and active force effects.

## Pedals and shifter

| Hall-effect pedal assembly | H-pattern shifter |
| :---: | :---: |
| <img src="docs/images/pedal-assembly-cad.png" width="340" alt="CAD model of the three-pedal assembly"> | <img src="docs/images/shifter-cad.png" width="215" alt="CAD model of the H-pattern shifter with reverse gear"> |
| Accelerator, brake, and clutch | Six forward gears and reverse |

## Explore the repository

- [Build the firmware](docs/build.md) in STM32CubeIDE.
- [Read the system design](docs/design.md) for the control loop, USB reports, and physical inputs.
- [See the validation captures](docs/validation.md) from the bench and host tests.
- [Read the development notes](docs/development.md) to see how the USB and motor-control design evolved.
- [Browse the application source](firmware/UserExtensions/Src), starting with [MotorControl.c](firmware/UserExtensions/Src/MotorControl.c) and [ForceFeedback.c](firmware/UserExtensions/Src/ForceFeedback.c).

## Contributing

Issues and pull requests are welcome. To contribute a change, fork the repository, follow the [build guide](docs/build.md), and open a pull request against `main`. Describe what you changed and which checks you ran. For hardware changes, include the board and peripherals you used for testing.

## License

The original project code is provided under the [MIT license](LICENSE). Bundled STM32 drivers and USB middleware carry their own [license notices](docs/references.md#bundled-software).

**Marco-Ionuț Gălățanu** · 2025 bachelor’s thesis · Gheorghe Asachi Technical University of Iași
