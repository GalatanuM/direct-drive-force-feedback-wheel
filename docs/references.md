# Technical references

| Topic | Official reference |
| --- | --- |
| STM32F405 | [STM32F4 documentation and RM0090 reference manual](https://www.st.com/en/microcontrollers-microprocessors/stm32-32-bit-arm-cortex-mcus/documentation.html) |
| Motor gate driver | [TI DRV8301 product page and datasheet](https://www.ti.com/product/DRV8301) |
| USB Human Interface Devices | [USB-IF HID specifications and usage tables](https://www.usb.org/hid) |
| USB force-feedback reports | [USB-IF Device Class Definition for Physical Interface Devices](https://www.usb.org/sites/default/files/pid1_01_0.pdf) |

## Bundled software

The [repository’s MIT license](../LICENSE) covers the original project code. The bundled firmware components include their own notices:

- [CMSIS](../firmware/Drivers/CMSIS/LICENSE.txt)
- [STM32F4 device headers](../firmware/Drivers/CMSIS/Device/ST/STM32F4xx/LICENSE.txt)
- [STM32F4 HAL drivers](../firmware/Drivers/STM32F4xx_HAL_Driver/LICENSE.txt)
- [STM32 USB Device middleware](../firmware/Middlewares/ST/STM32_USB_Device_Library/LICENSE.txt)
