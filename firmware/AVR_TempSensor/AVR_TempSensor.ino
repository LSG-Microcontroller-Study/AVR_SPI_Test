#include <Arduino.h>
#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/atomic.h>

// LSG-TEMP-SPI-01: simulated temperature sensor, SPI mode 0.
// One register per CS-low transaction: address, then dummy 0x00.
// Master must pause >= 20 us between bytes.
constexpr uint8_t REG_ID=0x00, REG_STATUS=0x01, REG_TEMP_L=0x02,
                  REG_TEMP_H=0x03, REG_CONFIG=0x04;
volatile int16_t temperatureCentiC = 2050;
volatile uint8_t phase = 0;
volatile uint16_t latchedTemperature = 2050;

static uint8_t registerValue(uint8_t address) {
  switch (address) {
    case REG_ID: return 0xA7;
    case REG_STATUS: return 0x01;
    case REG_TEMP_L:
    case REG_TEMP_H: {
      // Snapshot both bytes at the start of each register transaction.
      uint16_t t = latchedTemperature;
      return address == REG_TEMP_L ? (uint8_t)t : (uint8_t)(t >> 8);
    }
    case REG_CONFIG: return 0x00;
    default: return 0xFF;
  }
}

// D10 = PB2 = PCINT2. Reset parser when SS goes high.
ISR(PCINT0_vect) {
  if (PINB & _BV(PB2)) {
    phase = 0;
    SPDR = 0xFF;
  }
}
ISR(SPI_STC_vect) {
  uint8_t received = SPDR;
  if (PINB & _BV(PB2)) {
    phase = 0;
    SPDR = 0xFF;
  } else if (phase == 0) {
    latchedTemperature = (uint16_t)temperatureCentiC;
    SPDR = registerValue(received);
    phase = 1;
  } else {
    SPDR = 0xFF;
  }
}
void setup() {
  pinMode(10, INPUT_PULLUP); // SS
  pinMode(11, INPUT);        // MOSI
  pinMode(12, OUTPUT);       // MISO
  pinMode(13, INPUT);        // SCK
  randomSeed(analogRead(A0)); // Leave A0 floating for an approximate seed.
  SPDR = 0xFF;
  SPCR = _BV(SPE) | _BV(SPIE); // SPI slave, mode 0, MSB first
  PCMSK0 |= _BV(PCINT2);
  PCICR |= _BV(PCIE0);
}
void loop() {
  static uint32_t previousMs = 0;
  uint32_t now = millis();
  if (now - previousMs >= 1000UL) {
    previousMs = now;
    int16_t current;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { current = temperatureCentiC; }
    current += (int16_t)random(-15, 16);
    current = constrain(current, (int16_t)1900, (int16_t)2200);
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { temperatureCentiC = current; }
  }
}
