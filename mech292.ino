#include <Servo.h> // Include the Servo library

/*
 * Wired Remote Control Car Code
 * - Controls 2 DC motors (Left/Right) via L293D H-Bridge
 * - Uses two potentiometers (A0, A1) to simulate a Joystick
 * - Added a servo motor (gate) controlled by a pushbutton
 */

// --- 1. Pin Definitions ---

// Joystick (Potentiometers) Pins
const int JOY_X_PIN = A1;
// Joystick X-axis (Left/Right)
const int JOY_Y_PIN = A0;
// Joystick Y-axis (Up/Down)
const int JOY_BTN_PIN = 2;  // Pushbutton for the gate

// L293D (H-Bridge) Motor A (Left Motors)
const int ENA_PIN = 5;  // Pin 1 (Enable 1,2)
const int IN1_PIN = 7;  // Pin 2 (Input 1)
const int IN2_PIN = 8;  // Pin 7 (Input 2)

// L293D (H-Bridge) Motor B (Right Motors)
const int ENB_PIN = 6;  // Pin 9 (Enable 3,4)
const int IN3_PIN = 9;  // Pin 10 (Input 3)
const int IN4_PIN = 10; // Pin 15 (Input 4)

// Servo Motor (Gate)
Servo gateServo; // Create a servo object
const int SERVO_PIN = 11; // Signal pin for the servo
const int GATE_CLOSED_ANGLE = 0;   // Angle when the gate is closed (adjust as needed)
const int GATE_OPEN_ANGLE = 180; // Angle when the gate is open (adjust as needed)

// --- 2. Control Parameters ---
const int JOY_CENTER = 512; // Center value of the joystick
const int JOY_DEADZONE = 50;  // Prevents "drifting" when joystick is centered

// --- 3. State Variables ---
bool isGateOpen = false; // Tracks the gate's state (false=closed, true=open)
int lastButtonState = HIGH; // Tracks the button state for debouncing
unsigned long lastDebounceTime = 0; // Timer for debouncing
const long debounceDelay = 50; // Debounce delay in milliseconds

void setup() {
  // --- 4. Initialize Pin Modes ---

  // L293D motor control pins
  pinMode(ENA_PIN, OUTPUT);
  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);
  pinMode(ENB_PIN, OUTPUT);
  pinMode(IN3_PIN, OUTPUT);
  pinMode(IN4_PIN, OUTPUT);

  // Button pin (using internal pull-up)
  // INPUT_PULLUP means:
  // - Reads HIGH when not pressed
  // - Reads LOW when pressed (connected to GND)
  pinMode(JOY_BTN_PIN, INPUT_PULLUP);

  // Servo motor initialization
  gateServo.attach(SERVO_PIN); // Attach the servo object to its pin
  gateServo.write(GATE_CLOSED_ANGLE); // Ensure the gate is closed on startup

  // Stop motors on startup
  stopMotors();

  // Start Serial Monitor for debugging
  Serial.begin(9600);
  Serial.println("RC Car with Servo Gate... Initialized.");
}

void loop() {
  // --- 5. Drive Control (Unchanged) ---
  
  // Read joystick (potentiometer) values
  int joyX = analogRead(JOY_X_PIN);
  int joyY = analogRead(JOY_Y_PIN);

  // Convert joystick values to speed values (-255 to 255)
  // Y-axis: 0 (bottom) -> -255 (reverse), 1023 (top) -> 255 (forward)
  int moveSpeed = map(joyY, 0, 1023, -255, 255);
  
  // X-axis: 0 (left) -> -255 (turn left), 1023 (right) -> 255 (turn right)
  int turnSpeed = map(joyX, 0, 1023, -255, 255);

  // Apply deadzone
  if (abs(moveSpeed) < JOY_DEADZONE) moveSpeed = 0;
  if (abs(turnSpeed) < JOY_DEADZONE) turnSpeed = 0;

  // Mix signals for arcade drive
  int leftMotorSpeed = moveSpeed - turnSpeed;
  int rightMotorSpeed = moveSpeed + turnSpeed;

  // Constrain speeds to the valid PWM range (-255 to 255)
  leftMotorSpeed = constrain(leftMotorSpeed, -255, 255);
  rightMotorSpeed = constrain(rightMotorSpeed, -255, 255);

  // Print debug info (visible in Tinkercad's "Serial Monitor")
  // Serial.print("Left: "); Serial.print(leftMotorSpeed);
  // Serial.print("\t Right: "); Serial.println(rightMotorSpeed);

  // Control the motors
  controlMotorA(leftMotorSpeed);
  controlMotorB(rightMotorSpeed);

  // --- 6. (NEW) Gate Control ---
  checkGateButton();

  // Short delay for stability
  delay(20);
}

// --- NEW FUNCTION: Check the gate button ---
void checkGateButton() {
  // Read the current state of the button
  int currentButtonState = digitalRead(JOY_BTN_PIN);

  // Check if the button was just pressed (state changed from HIGH to LOW)
  if (currentButtonState == LOW && lastButtonState == HIGH) {
    
    // Check if enough time has passed since the last press (debounce)
    if ((millis() - lastDebounceTime) > debounceDelay) {
      
      // Button press is confirmed! Toggle the gate.
      if (isGateOpen == false) {
        // If gate is closed, open it
        gateServo.write(GATE_OPEN_ANGLE);
        isGateOpen = true; // Update state
        Serial.println("Gate OPENED!");
      } else {
        // If gate is open, close it
        gateServo.write(GATE_CLOSED_ANGLE);
        isGateOpen = false; // Update state
        Serial.println("Gate CLOSED!");
      }
      
      lastDebounceTime = millis(); // Record the time of this press
    }
  }

  // Save the current button state for the next loop
  lastButtonState = currentButtonState;
}


// --- Motor Control Functions (Unchanged) ---

/**
 * @brief Controls the Left Motor (Motor A)
 * @param speed -255 (full reverse) to 255 (full forward)
 */
void controlMotorA(int speed) {
  if (speed > 0) { // Forward
    digitalWrite(IN1_PIN, HIGH);
    digitalWrite(IN2_PIN, LOW);
    analogWrite(ENA_PIN, speed);
  } else if (speed < 0) { // Reverse
    digitalWrite(IN1_PIN, LOW);
    digitalWrite(IN2_PIN, HIGH);
    analogWrite(ENA_PIN, abs(speed)); // Use absolute value for speed
  } else { // Stop
    digitalWrite(IN1_PIN, LOW);
    digitalWrite(IN2_PIN, LOW);
    analogWrite(ENA_PIN, 0);
  }
}

/**
 * @brief Controls the Right Motor (Motor B)
 * @param speed -255 (full reverse) to 255 (full forward)
 */
void controlMotorB(int speed) {
  if (speed > 0) { // Forward
    digitalWrite(IN3_PIN, HIGH);
    digitalWrite(IN4_PIN, LOW);
    analogWrite(ENB_PIN, speed);
  } else if (speed < 0) { // Reverse
    digitalWrite(IN3_PIN, LOW);
    digitalWrite(IN4_PIN, HIGH);
    analogWrite(ENB_PIN, abs(speed));
  } else { // Stop
    digitalWrite(IN3_PIN, LOW);
    digitalWrite(IN4_PIN, LOW);
    analogWrite(ENB_PIN, 0);
  }
}

/**
 * @brief Stops both motors
 */
void stopMotors() {
  controlMotorA(0);
  controlMotorB(0);
}