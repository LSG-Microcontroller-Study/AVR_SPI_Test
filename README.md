# AVR_SPI_Test

Arduino UNO (ATmega328P) emulates an SPI temperature sensor for an STM32F103RB master.

- [Sensor datasheet](docs/SPI_SENSOR_DATASHEET.md)
- [Arduino firmware](firmware/AVR_TempSensor/AVR_TempSensor.ino)

Simulated temperature: 19.00–22.00 °C, initially 20.50 °C, random steps of up to 0.15 °C every second.

Build and upload using Arduino CLI (change COM port if necessary):

```powershell
arduino-cli compile --fqbn arduino:avr:uno firmware/AVR_TempSensor
arduino-cli upload -p COM6 --fqbn arduino:avr:uno firmware/AVR_TempSensor
```

SPI: mode 0, MSB first, active-low CS; see datasheet for transaction and 5 V / 3.3 V precautions.
