# Validation

These captures show tests from the thesis prototype. The timing measurement and the host trace describe different parts of the system.

## Motor-control timing

The oscilloscope reported **20.00116 kHz** on the control-loop timing signal during the captured run. At that rate, the period is about **50 µs**. The persistence display shows repeated cycles from that session.

<img src="images/control-loop-scope.png" width="850" alt="Oscilloscope persistence capture with the frequency measurement reading 20.00116 kHz">

## Host-side force feedback

The RFRWheelTest capture shows the host recognizing `STM32 Custom Human interface`. The test display lists constant-force and spring effects alongside a wheel position and speed trace.

<img src="images/wheelcheck-trace.png" width="760" alt="RFRWheelTest showing the USB interface, listed force effects and traces of wheel position and speed">

## Simulator test

The thesis prototype was exercised in Assetto Corsa with steering, pedal, and shifter inputs. This test sits alongside the bench and host captures as evidence that the components were exercised together.

[System design](design.md) · [Build guide](build.md)
