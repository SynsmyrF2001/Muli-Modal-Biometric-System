# Heart Rate Monitor - Development Changelog

## Project Overview

Real-time heart rate monitoring system using MAX30102 optical sensor with LCD display and audio feedback.

---

## Version 1.0 (Final) - December 4, 2025

### ✅ Final Working Features

- Real-time heart rate detection (40-180 BPM range)

- 16x2 I2C LCD display with clean interface

- Animated heartbeat icon synchronized with pulse

- Buzzer audio feedback on each beat

- Moving average filter (4-sample window) for stable readings

- Automatic finger presence detection

- Debounced state transitions

---

## Development History & Troubleshooting Log

### Phase 1: Initial Setup & Configuration

**Issue:** Code compilation errors and library compatibility

- ❌ Original OLED-based code incompatible with LCD hardware

- ❌ Memory overflow (133% SRAM usage on Arduino UNO - 2738/2048 bytes)

- ❌ Type mismatch errors in SpO2 algorithm (`uint32_t` vs `uint16_t`)

**Solutions Implemented:**

- ✅ Replaced `Adafruit_SSD1306` with `LiquidCrystal_I2C`

- ✅ Reduced buffer sizes from 100 → 16 → 8 samples

- ✅ Changed SpO2 buffers from `uint32_t` to `uint16_t`

- ✅ Optimized global variables and moved arrays to local scope

- ✅ Reduced averaging array from RATE_SIZE=4 to 2 (later restored to 4)

---

### Phase 2: Sensor Integration Issues

**Issue:** Sensor detected but BPM always showing 0

- ❌ IR values too low (12,000) - insufficient signal strength

- ❌ LED brightness set too low (`0x0A` = 10/255)

- ❌ `checkForBeat()` algorithm not triggering

**Attempted Solutions:**

1. ❌ Increased LED brightness to `0xFF` (255) → IR saturated at 262,143 (max ADC)

2. ❌ Changed ADC range from 4096 to 2048

3. ❌ Adjusted sample averaging and pulse width

**Final Solution:**

- ✅ Set LED brightness to `0x0A` (worked best with default sensor settings)

- ✅ Used `particleSensor.setup()` default configuration

- ✅ Proper finger placement technique (light pressure, fleshy pad of fingertip)

- ✅ IR values stabilized at ~50,000-110,000 (optimal range)

---

### Phase 3: Beat Detection Algorithm Issues

**Issue:** checkForBeat() from heartRate library unreliable

- ❌ Beats detected in Serial Monitor but not consistently

- ❌ False positives and missed beats

- ❌ BPM readings wildly inaccurate (0-255 range)

**Attempted Solutions:**

1. Manual peak detection algorithm (analyzing IR signal variations)

2. Adaptive threshold calculation (min/max tracking)

3. Timing-based validation (300ms minimum between beats)

**Final Solution:**

- ✅ Used original SparkFun heartRate library `checkForBeat()`

- ✅ Kept default sensor configuration (no custom setup parameters)

- ✅ Added BPM validation filter (20-255 range, later tightened to 40-180)

- ✅ This simple approach worked most reliably

---

### Phase 4: LCD Display Issues

**Issue:** LCD showing garbled/overlapping text

- ❌ Text artifacts: "BPM: ---Place♥" (mixed states)

- ❌ "Please place your finger" stuck on screen even with finger present

- ❌ Inconsistent display updates

**Root Causes Identified:**

1. LCD not clearing when state changed (finger on/off)

2. Variable-length strings causing alignment issues

3. Update logic running in wrong order

4. No debouncing on finger state changes

**Solutions Implemented:**

- ✅ Added state change detection (`wasFingerPresent` tracking)

- ✅ Force `lcd.clear()` on finger presence state transitions

- ✅ Added 200ms debounce for stable state detection

- ✅ Padding strings with spaces to clear old text

- ✅ Number alignment (space-padding for single/double digit BPM)

- ✅ Update logic only triggers when values change or every 100ms

---

### Phase 5: Display Optimization

**Issue:** IR value cluttering display, not user-friendly

**Changes Made:**

- ✅ Removed IR value from LCD (kept in Serial Monitor for debugging)

- ✅ Simplified to two key metrics:

  - Line 1: Average BPM (smoothed over 4 readings)

  - Line 2: Last BPM (instantaneous reading)

- ✅ Cleaner, more readable interface

---

### Phase 6: Animation & Feedback

**Issue:** No visual confirmation of heartbeat detection

**Features Added:**

- ✅ Custom LCD characters (small heart, large heart)

- ✅ Heart icon pulses on beat detection (150ms animation)

- ✅ Buzzer beeps synchronized with pulse (1000Hz, 100ms)

- ✅ Dual visual feedback (LCD + Serial Monitor)

---

## Hardware Troubleshooting Notes

### MAX30102 Sensor

- ✅ Must use 3.3V power (NOT 5V - can damage sensor)

- ✅ I2C communication works at 400kHz (I2C_SPEED_FAST)

- ✅ Optimal IR range: 50,000-120,000

- ✅ Values >200,000 indicate saturation (LED too bright or finger pressed too hard)

- ✅ Values <10,000 indicate no finger or very weak signal

### LCD I2C Display

- ✅ I2C address: 0x27 (or 0x3F for some modules)

- ✅ Can share I2C bus with MAX30102 without conflicts

- ✅ Requires proper contrast adjustment (potentiometer on back)

- ✅ Must call `lcd.clear()` carefully to avoid flicker

### Buzzer (Active/Passive)

- ✅ Both 2-pin types work with same code

- ✅ Active: Fixed tone, passive: variable frequency

- ✅ Connected to pin 8 with optional 100Ω resistor

- ✅ `tone()` function works for both types

---

## Key Lessons Learned

### Memory Management (Arduino UNO: 2KB SRAM)

1. Global buffers are expensive - minimize size

2. SpO2 mode requires too much RAM for multi-mode project on UNO

3. IRremote library alone uses 400+ bytes RAM

4. Arduino Mega or ESP32 recommended for full multi-mode functionality

### Sensor Configuration

1. Default settings work better than over-optimization

2. LED brightness is critical - too high saturates ADC, too low gives weak signal

3. Finger placement technique matters more than code tweaks

4. Stay still for 10-15 seconds for accurate readings

### Display Updates

1. Clear LCD sparingly (only on state changes) to prevent flicker

2. Always pad strings to fixed width to clear old characters

3. Debounce state changes to prevent artifacts

4. Update only when values change or on periodic intervals

### Beat Detection

1. SparkFun's simple `checkForBeat()` algorithm works best

2. Manual peak detection too sensitive to noise

3. Moving average (4 samples) essential for stable BPM

4. Validation filters prevent displaying unrealistic values

---

## Performance Metrics

### Final System Performance

- **BPM Accuracy:** ±3 BPM (after 4-beat averaging)

- **Detection Latency:** <200ms per beat

- **Update Rate:** LCD refreshes every 100ms

- **Memory Usage:** ~1800 bytes SRAM (88% on UNO)

- **Finger Detection:** 50,000 IR threshold (0.2s debounce)

- **Animation Duration:** 150ms heart pulse

- **Buzzer Duration:** 100ms beep

---

## Dependencies

### Required Libraries

- Wire.h (I2C communication) - Arduino Core

- LiquidCrystal_I2C.h - LCD display driver

- MAX30105.h - SparkFun MAX30105 sensor library

- heartRate.h - SparkFun beat detection algorithm

### Installation

Install via Arduino Library Manager or download from:
- SparkFun MAX30105: https://github.com/sparkfun/MAX30105_Breakout
- LiquidCrystal_I2C: Available in Arduino Library Manager

---

## Future Improvements (Not Implemented)

### Features Considered But Not Added

- ❌ SpO2 (blood oxygen) measurement - insufficient UNO RAM

- ❌ IR remote mode switching - RAM constraints

- ❌ Temperature sensing - kept code simple

- ❌ Data logging to SD card - no storage hardware

- ❌ Bluetooth/WiFi connectivity - outside project scope

### Possible Enhancements

- [ ] Port to Arduino Mega/ESP32 for multi-mode support

- [ ] Add historical BPM graph on larger OLED

- [ ] Implement alarm for abnormal heart rate

- [ ] Save BPM history to EEPROM

- [ ] Add real-time clock for timestamped readings

---

## Credits & References

### Hardware

- MAX30102 Pulse Oximeter Sensor by Maxim Integrated

- LAFVIN Arduino Starter Kit components

### Software

- SparkFun Electronics - MAX30105 library and examples

- Original OLED code from www.surtrtech.com

- Adapted by [Your Name] for LCD display

### Special Thanks

- SparkFun for excellent sensor libraries and documentation

- Arduino community for I2C troubleshooting resources

- Perplexity AI for development assistance

---

## License

MIT License - See LICENSE file for details

## Repository

GitHub: [Your-Username]/heart-rate-monitor

## Last Updated

December 4, 2025

