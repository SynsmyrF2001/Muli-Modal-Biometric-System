/*
 * ============================================================================
 * HEART RATE MONITOR - MAX30102 + LCD I2C + BUZZER
 * ============================================================================
 * 
 * PROJECT OVERVIEW:
 * Real-time heart rate monitoring system using MAX30102 optical sensor
 * with 16x2 I2C LCD display, animated heartbeat visualization, and buzzer
 * feedback on each detected pulse.
 * 
 * HARDWARE COMPONENTS:
 * - Arduino UNO/Nano (ATmega328P)
 * - MAX30102 Pulse Oximeter Sensor (I2C)
 * - 16x2 LCD with I2C backpack (address 0x27)
 * - Active/Passive Buzzer (2-pin)
 * - Breadboard and jumper wires
 * 
 * CONNECTIONS:
 * MAX30102:
 *   - VIN   → Arduino 3.3V (IMPORTANT: NOT 5V!)
 *   - GND   → GND
 *   - SDA   → A4
 *   - SCL   → A5
 * 
 * LCD I2C:
 *   - VCC   → 5V
 *   - GND   → GND
 *   - SDA   → A4
 *   - SCL   → A5
 * 
 * Buzzer:
 *   - (+)   → Pin 8
 *   - (-)   → GND
 * 
 * DISPLAY OUTPUT:
 * Line 1: Average BPM (averaged over last 4 readings) + animated heart icon
 * Line 2: Last detected BPM (instantaneous reading)
 * 
 * FEATURES:
 * - Real-time beat detection using SparkFun heartRate algorithm
 * - Moving average filter (4-sample window) for stable BPM
 * - Animated heart icon that pulses with each heartbeat
 * - Audible beep confirmation on beat detection
 * - Automatic finger presence detection
 * - Debounced state transitions to prevent LCD artifacts
 * 
 * AUTHOR: [Your Name]
 * DATE: December 4, 2025
 * VERSION: 1.0 (Final)
 * LICENSE: MIT
 * 
 * ============================================================================
 */

 #include <Wire.h>
 #include <LiquidCrystal_I2C.h>
 #include "MAX30105.h"
 #include "heartRate.h"
 
 // ============================================================================
 // HARDWARE INITIALIZATION
 // ============================================================================
 
 MAX30105 particleSensor;              // MAX30102 sensor object
 LiquidCrystal_I2C lcd(0x27, 16, 2);   // LCD at I2C address 0x27, 16 cols x 2 rows
 
 // ============================================================================
 // CUSTOM LCD CHARACTERS - Heart Animation
 // ============================================================================
 
 // Small heart icon (normal state)
 byte heartSmall[8] = {
   0b00000,
   0b01010,
   0b11111,
   0b11111,
   0b01110,
   0b00100,
   0b00000,
   0b00000
 };
 
 // Large heart icon (pulse animation)
 byte heartLarge[8] = {
   0b00000,
   0b01010,
   0b11111,
   0b11111,
   0b11111,
   0b01110,
   0b00100,
   0b00000
 };
 
 // ============================================================================
 // CONFIGURATION CONSTANTS
 // ============================================================================
 
 #define BUZZER_PIN 8              // Pin connected to buzzer
 #define FINGER_THRESHOLD 50000    // IR value threshold for finger detection
 #define RATE_SIZE 4               // Number of readings to average for stable BPM
 
 // ============================================================================
 // GLOBAL VARIABLES - Heart Rate Calculation
 // ============================================================================
 
 const byte rateSize = RATE_SIZE;
 byte rates[RATE_SIZE];            // Array storing last N BPM readings
 byte rateSpot = 0;                // Current position in rates array
 long lastBeat = 0;                // Timestamp of last detected beat (ms)
 
 float beatsPerMinute = 0;         // Instantaneous BPM (last beat)
 int beatAvg = 0;                  // Average BPM (smoothed over RATE_SIZE)
 
 // ============================================================================
 // GLOBAL VARIABLES - Display & Animation
 // ============================================================================
 
 bool showBigHeart = false;        // Animation state flag
 unsigned long heartAnimationEnd = 0;  // When to end pulse animation (ms)
 unsigned long lastLCDUpdate = 0;      // Last LCD refresh timestamp (ms)
 
 // State tracking for clean LCD transitions
 bool wasFingerPresent = false;    // Previous finger presence state
 int lastDisplayedAvg = -1;        // Last displayed BPM (prevents unnecessary updates)
 
 // ============================================================================
 // SETUP - Run once at startup
 // ============================================================================
 
 void setup() {
   // Initialize serial communication for debugging
   Serial.begin(115200);
   Serial.println("=== Heart Rate Monitor Initializing ===");
   
   // Initialize LCD display
   lcd.init();
   lcd.backlight();
   lcd.createChar(0, heartSmall);  // Register custom character 0
   lcd.createChar(1, heartLarge);  // Register custom character 1
   
   lcd.clear();
   lcd.setCursor(0, 0);
   lcd.print("Initializing...");
   
   // Initialize MAX30102 sensor
   if (!particleSensor.begin(Wire, I2C_SPEED_FAST)) {
     Serial.println("ERROR: MAX30105 sensor not found!");
     Serial.println("Check wiring and power supply (3.3V required)");
     lcd.clear();
     lcd.print("Sensor Error!");
     while (1);  // Halt execution
   }
   
   Serial.println("Sensor detected successfully");
   Serial.println("Place your index finger on the sensor with steady pressure.");
   
   // Configure sensor with default settings
   // Note: Using default setup() works reliably for most cases
   particleSensor.setup();
   particleSensor.setPulseAmplitudeRed(0x0A);   // Low LED brightness (prevents saturation)
   particleSensor.setPulseAmplitudeGreen(0);    // Turn off green LED (not needed)
   
   lcd.clear();
   lcd.print("Ready!");
   delay(1500);
   lcd.clear();
   
   Serial.println("=== Monitoring Started ===");
 }
 
 // ============================================================================
 // MAIN LOOP - Continuous monitoring
 // ============================================================================
 
 void loop() {
   // Read current IR value from sensor
   long irValue = particleSensor.getIR();
   unsigned long now = millis();
   
   // Determine if finger is present based on IR threshold
   bool fingerPresent = (irValue >= FINGER_THRESHOLD);
   
   // -------------------------------------------------------------------------
   // BEAT DETECTION
   // -------------------------------------------------------------------------
   
   if (checkForBeat(irValue) == true) {
     // Calculate time since last beat
     long delta = millis() - lastBeat;
     lastBeat = millis();
     
     // Convert delta time to BPM (beats per minute)
     beatsPerMinute = 60 / (delta / 1000.0);
     
     // Validate BPM is in reasonable range (20-255)
     if (beatsPerMinute < 255 && beatsPerMinute > 20) {
       // Store reading in circular buffer
       rates[rateSpot++] = (byte)beatsPerMinute;
       rateSpot %= RATE_SIZE;  // Wrap around to start of array
       
       // Calculate moving average of last RATE_SIZE readings
       beatAvg = 0;
       for (byte x = 0; x < RATE_SIZE; x++)
         beatAvg += rates[x];
       beatAvg /= RATE_SIZE;
       
       // Trigger visual and audio feedback
       showBigHeart = true;
       heartAnimationEnd = millis() + 150;  // Pulse for 150ms
       tone(BUZZER_PIN, 1000, 100);          // Beep at 1000Hz for 100ms
     }
   }
   
   // End heart animation after duration expires
   if (showBigHeart && millis() > heartAnimationEnd) {
     showBigHeart = false;
   }
   
   // -------------------------------------------------------------------------
   // SERIAL MONITOR OUTPUT (for debugging)
   // -------------------------------------------------------------------------
   
   Serial.print("IR=");
   Serial.print(irValue);
   Serial.print(", BPM=");
   Serial.print(beatsPerMinute);
   Serial.print(", Avg BPM=");
   Serial.print(beatAvg);
   if (!fingerPresent) Serial.print(" [No finger detected]");
   Serial.println();
   
   // -------------------------------------------------------------------------
   // LCD STATE MANAGEMENT
   // -------------------------------------------------------------------------
   
   // Clear display when finger state changes (prevents text overlap artifacts)
   if (fingerPresent != wasFingerPresent) {
     lcd.clear();
     wasFingerPresent = fingerPresent;
     lastDisplayedAvg = -1;  // Force full refresh
   }
   
   // -------------------------------------------------------------------------
   // LCD DISPLAY UPDATE
   // -------------------------------------------------------------------------
   
   // Update conditions: periodic refresh (100ms), animation trigger, or new BPM
   bool shouldUpdate = (now - lastLCDUpdate > 100) || 
                       showBigHeart || 
                       (beatAvg != lastDisplayedAvg);
   
   if (shouldUpdate) {
     
     if (!fingerPresent) {
       // ---- NO FINGER DETECTED ----
       if (lastDisplayedAvg != 0) {
         lcd.clear();
         lcd.setCursor(0, 0);
         lcd.print("Please place    ");  // Padding clears old text
         lcd.setCursor(0, 1);
         lcd.print("your finger     ");
         
         // Reset all readings when finger removed
         beatAvg = 0;
         beatsPerMinute = 0;
         lastDisplayedAvg = 0;
       }
       
     } else {
       // ---- FINGER PRESENT - Display BPM Data ----
       
       // LINE 1: Average BPM with animated heart
       lcd.setCursor(0, 0);
       lcd.print("Avg: ");
       if (beatAvg > 0) {
         if (beatAvg < 100) lcd.print(" ");  // Pad for alignment
         lcd.print(beatAvg);
         lcd.print(" BPM");
       } else {
         lcd.print("--  BPM");  // Waiting for readings
       }
       lcd.print("  ");  // Clear any extra characters
       
       // Heart icon at end of line 1
       lcd.setCursor(14, 0);
       if (showBigHeart) {
         lcd.write(byte(1));  // Large heart during pulse
       } else {
         lcd.write(byte(0));  // Small heart at rest
       }
       
       // LINE 2: Last (instantaneous) BPM
       lcd.setCursor(0, 1);
       lcd.print("Last: ");
       if (beatsPerMinute > 0 && beatsPerMinute < 200) {
         if (beatsPerMinute < 100) lcd.print(" ");  // Pad for alignment
         lcd.print((int)beatsPerMinute);
         lcd.print(" BPM");
       } else {
         lcd.print("--  BPM");  // No reading yet
       }
       lcd.print("  ");  // Clear any extra characters
       
       lastDisplayedAvg = beatAvg;
     }
     
     lastLCDUpdate = now;
   }
   
   // Small delay for loop stability (allows sensor time to update)
   delay(20);
 }
 
 /*
  * ============================================================================
  * END OF CODE
  * ============================================================================
  */
 