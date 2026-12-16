# LSG-TEMP-SPI-01 — Virtual temperature sensor datasheet

**Revision:** 0.1 (educational emulator; not a commercial part)

## Overview
Arduino UNO / ATmega328P behaves as an SPI slave. STM32F103RB acts as master.
The simulated temperature starts at 20.50 °C, changes once per second by a random step between -0.15 and +0.15 °C, and is clamped to 19.00–22.00 °C.

## Electrical interface
SPI mode 0 (CPOL=0, CPHA=0), MSB first, CS active low. Start testing at <=100 kHz. Leave >=20 microseconds between the address and dummy byte to allow AVR interrupt response. Timing is a conservative software test setting, not a measured guarantee.

| Signal | UNO pin |
|---|---|
| CS / SS | D10 |
| MOSI | D11 |
| MISO | D12 |
| SCK | D13 |
| GND | GND |

**Voltage warning:** UNO uses 5 V logic; STM32 uses 3.3 V. Translate the UNO MISO output to 3.3 V. Verify 3.3 V-to-UNO input-high compatibility, or use a suitable SPI-capable level translator. Common ground is mandatory. Generic BSS138 I2C shifters are not necessarily appropriate for push-pull SPI.

## Register map
| Address | Register | Value |
|---|---|---|
| 0x00 | WHO_AM_I | 0xA7 |
| 0x01 | STATUS | 0x01 (ready) |
| 0x02 | TEMP_L | temperature LSB |
| 0x03 | TEMP_H | temperature MSB |
| 0x04 | CONFIG | 0x00 |
| other | RESERVED | 0xFF |

All registers are read-only.

## SPI transaction
One register per CS assertion:
1. Assert CS low.
2. Send register address (ignore simultaneous MISO).
3. Wait >=20 us.
4. Send dummy 0x00 and read the returned register value on MISO.
5. Deassert CS high. Repeat for another register.

Example WHO_AM_I: MOSI 0x00, 0x00 => MISO ignored, 0xA7.

Temperature format: signed 16-bit two's complement, little-endian, 0.01 °C per LSB.
`raw = (int16_t)((TEMP_H << 8) | TEMP_L)`; `degreesC = raw / 100.0`.
Example 20.50 °C = 2050 = 0x0802, so TEMP_L=0x02 and TEMP_H=0x08.

**Important limitation:** TEMP_L and TEMP_H are read in separate CS transactions and may straddle a one-second update, producing an inconsistent combined value. For the first exercise, read them back-to-back and retry if desired. A future protocol revision should add an atomic two-byte burst read or explicit snapshot command.

This is a fictional learning protocol. No hardware verification has yet been performed.
