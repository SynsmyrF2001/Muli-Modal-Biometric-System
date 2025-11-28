# Multi-Modal Biometric System

A comprehensive Arduino-based biometric monitoring system developed for Computer Architecture and Organization class. This project integrates multiple biometric sensors to measure heart rate, blood oxygen saturation (SpO2), and body temperature using the MAX30105 sensor module.

## Features

- **Heart Rate Monitoring**: Real-time heart rate detection using Peripheral Beat Amplitude (PBA) algorithm
- **Blood Oxygen Saturation (SpO2)**: Optical SpO2 detection using SPK algorithm
- **Temperature Sensing**: Precise body temperature measurement with ±1°C accuracy and 0.0625°C precision
- **LCD Display**: Visual feedback using I2C LCD display with custom heart character animation
- **Data Visualization**: Serial plotter support for real-time waveform visualization

## Hardware Requirements

### Components
- Arduino Uno (or compatible board)
- MAX30105 Pulse Oximeter and Heart-Rate Sensor
- LiquidCrystal_I2C Display (16x2)
- Jumper wires
- Breadboard (optional)

### Connections

| MAX30105 | Arduino |
|----------|---------|
| 5V       | 5V      |
| GND      | GND     |
| SDA      | A4 (SDA)|
| SCL      | A5 (SCL)|

| LCD I2C  | Arduino |
|----------|---------|
| VCC      | 5V      |
| GND      | GND     |
| SDA      | A4 (SDA)|
| SCL      | A5 (SCL)|

## Software Requirements

### Arduino Libraries
Install the following libraries via Arduino Library Manager:

1. **SparkFun MAX30105x Pulse and Proximity Sensor Library**
   - Library Manager: Search for "SparkFun MAX30105"
   - Or install from: https://github.com/sparkfun/MAX30105_Breakout

2. **LiquidCrystal_I2C**
   - Library Manager: Search for "LiquidCrystal_I2C"
   - Author: Frank de Brabander

3. **Wire** (Built-in Arduino library)

### Required Header Files
The project requires the following header files (typically included with the MAX30105 library):
- `heartRate.h` - Heart rate detection algorithm
- `spo2_algorithm.h` - SpO2 calculation algorithm

## Project Structure

```
Multi Modal Biometric System/
├── multimodal_biometric_system.ino    # Main integrated system
├── examples/
│   ├── heart_rate_detection.ino       # Heart rate only example
│   ├── blood_oxygen_detection.ino      # SpO2 detection example
│   ├── temperature_sensing.ino        # Temperature sensor example
│   └── data_plotter.ino               # Serial plotter visualization
├── README.md
└── .gitignore
```

## Usage

### Main System
1. Upload `multimodal_biometric_system.ino` to your Arduino
2. Connect the MAX30105 sensor and LCD display as per the wiring diagram
3. Place your finger on the sensor with steady pressure
4. The LCD will display:
   - Heart rate (BPM) with animated heart icon
   - Pulse detection status

### Individual Examples
Each example in the `examples/` folder demonstrates a specific functionality:
- **heart_rate_detection.ino**: Serial output of heart rate data
- **blood_oxygen_detection.ino**: Heart rate and SpO2 measurements via serial
- **temperature_sensing.ino**: Temperature readings in Celsius and Fahrenheit
- **data_plotter.ino**: Real-time waveform visualization in Arduino Serial Plotter

## Configuration

### LCD Address
If your LCD doesn't work, you may need to change the I2C address:
```cpp
LiquidCrystal_I2C lcd(0x27, 16, 2);  // Change 0x27 to 0x3F if needed
```

### Sensor Settings
Adjust sensor parameters in the `setup()` function:
- `ledBrightness`: LED intensity (0-255)
- `sampleAverage`: Number of samples to average
- `sampleRate`: Sampling rate (50-3200 Hz)
- `pulseWidth`: LED pulse width
- `adcRange`: ADC range

## Troubleshooting

### Sensor Not Detected
- Check I2C connections (SDA/SCL)
- Verify power supply (5V recommended)
- Ensure proper wiring connections

### No Finger Detection
- Ensure finger is placed firmly on sensor
- Use a rubber band for consistent pressure
- Check IR threshold value (default: 7000)

### LCD Not Displaying
- Verify I2C address (use I2C scanner if needed)
- Check power connections
- Ensure proper contrast settings

## Algorithm Details

### Heart Rate Detection
- Uses Peripheral Beat Amplitude (PBA) algorithm
- Calculates BPM from time between beats
- Averages readings for stability

### SpO2 Detection
- Implements SPK algorithm from Maxim Integrated
- Requires 100 samples (4 seconds) for initial calculation
- Updates every 1 second with 25 new samples

### Temperature Sensing
- Onboard temperature sensor with high precision
- Requires enabling DIETEMPRDY interrupt
- Readings in both Celsius and Fahrenheit

## Credits

This project is based on examples from:
- SparkFun Electronics MAX30105 Breakout examples
- Maxim Integrated MAXREFDES117 reference design

Original examples by Nathan Seidle @ SparkFun Electronics

## License

This project is developed for educational purposes as part of a Computer Architecture and Organization class assignment.

## Contributing

This is a class project, but suggestions and improvements are welcome!

## Author

Developed for Computer Architecture and Organization class project.

---

**Note**: For best results, attach the sensor to your finger using a rubber band or similar device to maintain consistent pressure. Human-applied pressure varies and can affect sensor readings.

