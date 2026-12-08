# Development notes

The project progressed from basic USB input reports to a closed-loop force-feedback wheel. The initial prototype registered steering axes and buttons. Later work added USB PID effect reports, integrated the encoder and pedal sensors, and moved from open-loop motor tests to timer-driven field-oriented current control.

## Steering and pedal axes

On 26 March 2025 I tried the HID Simulation Controls usage page for the clutch. The host did not expose the clutch as expected in that prototype. I considered reporting four Generic Desktop axes and assigning them in the simulator, where steering, accelerator, brake, and clutch can be mapped explicitly.

## Integration milestones

| Stage | What I tested |
| --- | --- |
| USB input | Enumerating the board as HID and reporting axes and buttons |
| Motor bring-up | Reading the encoder, talking to the DRV8301 over SPI, and driving the motor |
| Force feedback | Receiving PID reports and converting the combined effect into a motor-current target |
| Integrated prototype | Combining the wheel, three pedals, and shifter and exercising the system in a simulator |

[System design](design.md) · [Bench results](validation.md)
