# Wiring Guide

## 1. Flex sensor voltage divider (repeat for all 5 fingers)

```
3V3 ──┬── Flex sensor ──┬── 10kΩ ── GND
                        │
                        └── ESP32 ADC pin (GPIO 36 / 39 / 34 / 35 / 32)
```
Bending increases the flex sensor's resistance, so the voltage at the node rises. Calibration handles the direction automatically.

| Finger | ADC pin |
|--------|---------|
| Thumb | GPIO36 |
| Index | GPIO39 |
| Middle | GPIO34 |
| Ring | GPIO35 |
| Pinky | GPIO32 |

## 2. I2C devices (MPU6050 + OLED)

| Module pin | ESP32 |
|-----------|-------|
| VCC | 3V3 |
| GND | GND |
| SDA | GPIO21 |
| SCL | GPIO22 |

Addresses: MPU6050 = 0x68, OLED = 0x3C. Both share the same two wires.

## 3. DFPlayer Mini

| DFPlayer pin | Connects to |
|--------------|-------------|
| VCC | 5 V (battery) |
| GND | GND |
| RX | GPIO17 through a 1 kΩ resistor |
| TX | GPIO16 |
| DAC_L (or DAC_R) | Amplifier audio input |
| GND (next to DAC) | Amplifier audio GND |

Use the **DAC_L/DAC_R** outputs into the amplifier board, not SPK1/SPK2, because the amplifier drives the 3 W speaker.

## 4. Amplifier and speaker

| Amplifier | Connects to |
|-----------|-------------|
| VCC | 5 V |
| GND | GND |
| IN | DFPlayer DAC_L |
| OUT+ / OUT- | 3 W speaker |

## 5. Power

```
5V rechargeable battery
   ├── ESP32 VIN
   ├── DFPlayer VCC
   └── Amplifier VCC
All GND joined together (battery, ESP32, DFPlayer, amplifier, sensors)
```
Recommended: a 1000 µF electrolytic capacitor across 5 V and GND close to the amplifier/DFPlayer to reduce noise and brownouts.

## 6. Mounting tips
- Put each flex sensor along the back of a finger, with the fingertip end loosely held so it can slide.
- Mount the MPU6050 flat on the back of the hand. Its X axis should point along the fingers, which is what the Mode A / Mode B tilt detection expects.
- Add strain relief to wires at the flex sensor pins, because they break easily.

Add your own photos and circuit diagram to `docs/images/`.
