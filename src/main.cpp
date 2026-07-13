#include <Arduino.h>
#include <avr/sleep.h> // Built-in library to control the Arduino's sleep states

// Pin Configurations (Using const instead of regular int saves memory)
const int LED_PIN = 13;  
const int PIR_PIN = 2; // Change to an interrupt-capable pin (2 or 3 on most Arduino boards)
const int PIR2_PIN = 3; // Optional: Second PIR sensor for more coverage
const int TRANSISTOR_PIN = 9;
const int LDR_PIN = A0; // For daylight detection

// Timing Constants (in milliseconds)
const unsigned long LED_ON_DURATION = 30000;     // Keep LED (via Transistor) on for 30 seconds
const unsigned long SERIAL_REPORT_INTERVAL = 2000; // Print heartbeat every 2 seconds
const unsigned long ONBOARD_LED_ON_DURATION = 250; // Only Blink onboard LED for 0.25 second when motion is first detected

// Daylight Calibration Constant
// 0 = Pitch Black, 1023 = Blindingly Bright. 
// 500 is a standard starting threshold for a moderately lit room.
const int DAYLIGHT_THRESHOLD = 500;

// State Variables
int lastPirState = LOW;
int lastPir2State = LOW;
bool ledActive = false;
unsigned long ledStartTime = 0;
unsigned long lastReportTime = 0;
unsigned long onBoardLedStartTime = 0;

// Forward declarations
void wakeUpRoutine(); // Hardware Interrupt Service Routine (ISR)
void enterSleep();

void setup() {
  Serial.begin(9600); 
  Serial.println("=========================================");
  Serial.println("   Motion Detection System Initialized  ");
  Serial.println("=========================================");
  
  pinMode(LED_PIN, OUTPUT);
  pinMode(PIR_PIN, INPUT);
  pinMode(PIR2_PIN, INPUT);
  pinMode(TRANSISTOR_PIN, OUTPUT);
  pinMode(LDR_PIN, INPUT);
  
  // Trigger the wakeUpRoutine() function when the PIR_PIN goes HIGH (motion detected) before contiuning enterSleep() function. 
  attachInterrupt(digitalPinToInterrupt(PIR_PIN), wakeUpRoutine, RISING); 
  attachInterrupt(digitalPinToInterrupt(PIR2_PIN), wakeUpRoutine, RISING); 

  digitalWrite(LED_PIN, LOW);
  digitalWrite(TRANSISTOR_PIN, LOW);
}

void loop() {
  // Capture the current timestamp at the very start of the loop
  unsigned long currentMillis = millis();
  int currentPirState = digitalRead(PIR_PIN);
  int currentPir2State = digitalRead(PIR2_PIN);

  // Edge Detection (State Change Logic)
  // Only trigger actions when the sensor transitions from LOW to HIGH or HIGH to LOW
  if ((currentPirState != lastPirState) || (currentPir2State != lastPir2State)) {
    if (currentPirState == HIGH || currentPir2State == HIGH) {
      int currentLightLevel = analogRead(LDR_PIN);

      if (currentLightLevel < DAYLIGHT_THRESHOLD) {
        Serial.print("[EVENT] Motion Detected in the DARK (Light Level: ");
        Serial.print(currentLightLevel);
        Serial.println("). Activating output.");
        
        digitalWrite(LED_PIN, HIGH);
        digitalWrite(TRANSISTOR_PIN, HIGH);
        ledActive = true;
        ledStartTime = currentMillis; // Start/Reset the timer
        onBoardLedStartTime = currentMillis;
      } else {
        Serial.print("[EVENT] Motion Detected, but it is DAYLIGHT (Light Level: ");
        Serial.print(currentLightLevel);
        Serial.println("). Keeping output OFF.");
      }
    } else {
      Serial.println("[EVENT] Motion Stopped.");
    }
    // Update the last known state for the next iteration
    lastPirState = currentPirState;
    lastPir2State = currentPir2State;
  }

  // Retrigger Logic
  // If motion continues to be detected while the LED is already on, 
  // continuously extend the timeout window.
  if ((currentPirState == HIGH || currentPir2State == HIGH) && ledActive) {
    ledStartTime = currentMillis; 
  }

  // Asynchronous Timeout Check
  // Check if the LED is active AND if LED_ON_DURATION have passed since the last motion
  if (ledActive && (currentMillis - ledStartTime >= LED_ON_DURATION)) {
    digitalWrite(TRANSISTOR_PIN, LOW);
    ledActive = false;
    Serial.println("[SYSTEM] Timeout reached. Turning off output.");
  }

  if (currentMillis - onBoardLedStartTime >= ONBOARD_LED_ON_DURATION) {
    digitalWrite(LED_PIN, LOW);
  }

  // Non-Blocking Status Reporting
  // Instead of flooding the Serial Monitor every loop, report periodically
  if (currentMillis - lastReportTime >= SERIAL_REPORT_INTERVAL) {
    int ambientLight = analogRead(LDR_PIN);

    Serial.print("[HEARTBEAT] PIR: ");
    Serial.print(currentPirState == HIGH ? "ACTIVE" : "IDLE");
    Serial.print(" | LED/Transistor: ");
    Serial.print(ledActive ? "ON" : "OFF");
    Serial.print(" | Ambient Light: ");
    Serial.print(ambientLight);
    Serial.println(ambientLight < DAYLIGHT_THRESHOLD ? " (DARK)": " (BRIGHT)");
    
    lastReportTime = currentMillis;
  }

  // Go to sleep once the led has timed out and no motion is registered
  if (!ledActive && digitalRead(PIR_PIN) == LOW && digitalRead(PIR2_PIN) == LOW) {
    enterSleep();
  }
}

// Tiny function that triggers the exact millisecond the PIR pin goes HIGH
void wakeUpRoutine() {} // Does nothing, just a placeholder to satisfy the attachInterrupt() function.

// Function to handle the safe transition into and out of sleep
void enterSleep() {
  Serial.println("[SYSTEM] Entering Idle Sleep Mode...");
  Serial.flush(); // Forces data out of the serial buffer before the clock freezes
  
  set_sleep_mode(SLEEP_MODE_PWR_DOWN); // Set the sleep type
  sleep_enable(); // Enable the sleep safety bit
  sleep_cpu();    // Arduino freezes right here and sleeps...
  
  // --- WAKES UP HERE ONCE MOTION IS DETECTED ---
  sleep_disable(); // First order of business: turn off sleep mode safely
  Serial.println("[SYSTEM] Wake event triggered!");
}