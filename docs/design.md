# System design

The wheel reports controls to the racing simulator over USB. In the other direction, the simulator uploads force effects through USB Physical Interface Device reports. Firmware evaluates those effects locally and turns the result into motor current.

```mermaid
flowchart TD
    simulator["PC racing simulator"]
    usb["USB HID / PID interface"]
    effects["Force-effect engine"]
    foc["STM32F405 current control<br/>20 kHz"]
    stage["ODESC v4.2 / DRV8301<br/>three-phase PWM"]
    motor["Direct-drive BLDC motor"]
    controls["Hall-effect pedals and H-pattern shifter"]

    simulator -->|Force-effect reports| usb
    usb -->|Effect parameters| effects
    effects -->|Torque request| foc
    foc -->|PWM| stage
    stage --> motor
    stage -->|Phase-current measurements| foc
    motor -->|Magnetic encoder| foc
    foc -->|Steering position| usb
    controls -->|Pedal and gear inputs| usb
    usb -->|Input reports| simulator
```

## Current control

[MotorControl.c](../firmware/UserExtensions/Src/MotorControl.c) samples two motor phases through injected ADC conversions and uses the magnetic encoder to determine electrical angle. The Clarke and Park transforms express the measured current in the rotor frame. PI controllers regulate the d- and q-axis currents. The inverse transform and PWM update then drive the motor through the DRV8301 gate driver.

The [timer interrupt handler](../firmware/Core/Src/stm32f4xx_it.c) calls the motor-control loop, while [the foreground loop](../firmware/Core/Src/main.c) reads the controls and sends USB reports. The timer, PWM, and ADC trigger definitions are in [DirectDriveWheel.ioc](../firmware/DirectDriveWheel.ioc).

## USB effects and control inputs

[The USB HID interface](../firmware/USB_DEVICE/App/usbd_custom_hid_if.c) defines the report descriptor and dispatches incoming reports. [ForceFeedback.c](../firmware/UserExtensions/Src/ForceFeedback.c) stores effect parameters, applies gain, and evaluates forces from wheel position and motion. The foreground loop collects input from the [wheel sensor](../firmware/UserExtensions/Src/Wheel.c), [pedals](../firmware/UserExtensions/Src/Pedals.c), and [gear shifter](../firmware/UserExtensions/Src/Shifter.c).

## Mechanical assembly

- **Wheel.** The rim mounts directly to the motor. The shaft was machined to accommodate the magnet for the encoder.
- **Pedals.** The accelerator, brake, and clutch use Hall-effect sensors, with mechanical parts designed in CAD and 3D-printed.
- **Shifter.** An H gate guides the lever. Firmware reads the gear sensors and reports the selection in the USB input report.

<img src="images/motor-shaft-machining.jpeg" width="720" alt="Motor shaft being drilled on a lathe to make space for the encoder magnet">

[Wheel CAD](images/wheel-cad.png) · [Pedal assembly CAD](images/pedal-assembly-cad.png) · [Shifter CAD](images/shifter-cad.png)

[Bench validation](validation.md) · [Build guide](build.md)
