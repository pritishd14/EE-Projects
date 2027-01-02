#include <Servo.h>

// -------- SENSOR PINS --------

const int IR_PIN = 2;
const int RAIN_PIN = A0;

// -------- SERVO PINS --------

const int PLATFORM_PIN = 9;
const int FLIPPER_PIN = 10;

// -------- SENSOR SETTINGS --------

const int IR_DETECTED = LOW;

// Minimum moisture reading difference (adjust after testing)
const int WET_CHANGE = 5;

// -------- PLATFORM ANGLES --------

const int DRY_ANGLE = 0;
const int WET_ANGLE = 180;

// -------- FLIPPER ANGLES --------

const int FLIPPER_CLOSED = 160;
const int FLIPPER_OPEN = 43;

// -------- MOVEMENT SETTINGS --------

const int MOVE_TIME = 1200;
const int SETTLE_TIME = 700;
const int DROP_TIME = 1200;

// -------- SERVO OBJECTS --------

Servo platform;
Servo flipper;

int currentPlatform = DRY_ANGLE;
int currentFlipper = FLIPPER_CLOSED;

// -------- BASELINE READING --------

int dryBaseline = 0;


// -------- SMOOTH SERVO MOVEMENT --------

void smoothMove(Servo &motor, int startAngle,
                int endAngle, int duration) {

  const int steps = 100;

  for (int i = 0; i <= steps; i++) {

    float t = (float)i / steps;

    float progress = 3 * t * t - 2 * t * t * t;

    int angle = startAngle +
                (endAngle - startAngle) * progress;

    motor.write(angle);

    delay(duration / steps);
  }

  motor.write(endAngle);
}


// -------- READ MOISTURE SENSOR --------

int readMoisture() {

  long total = 0;

  for (int i = 0; i < 10; i++) {

    total += analogRead(RAIN_PIN);

    delay(20);
  }

  return total / 10;
}


// -------- SETUP --------

void setup() {

  Serial.begin(9600);

  pinMode(IR_PIN, INPUT);

  platform.attach(PLATFORM_PIN);
  flipper.attach(FLIPPER_PIN);

  platform.write(DRY_ANGLE);
  flipper.write(FLIPPER_CLOSED);

  delay(1000);

  // Record initial reading with empty, dry sensor

  Serial.println("Keep sensor empty and dry...");
  delay(2000);

  dryBaseline = readMoisture();

  Serial.print("Initial Baseline: ");
  Serial.println(dryBaseline);

  Serial.println("Waste Segregation System Ready");
}


// -------- MAIN PROGRAM --------

void loop() {

  // Check for waste detection

  if (digitalRead(IR_PIN) == IR_DETECTED) {

    delay(150);

    if (digitalRead(IR_PIN) == IR_DETECTED) {

      Serial.println("Waste Detected");

      // Wait for waste to touch the rain sensor

      delay(500);

      // Take fresh reading after waste is added

      int moisture = readMoisture();

      Serial.print("Initial Baseline: ");
      Serial.println(dryBaseline);

      Serial.print("Current Moisture: ");
      Serial.println(moisture);

      // Compare current reading with baseline

      int difference = dryBaseline - moisture;

      Serial.print("Moisture Difference: ");
      Serial.println(difference);

      int targetAngle;

      bool wet = (difference >= WET_CHANGE);

      // Classify waste

      if (wet) {

        Serial.println("WET WASTE");

        targetAngle = WET_ANGLE;

      } else {

        Serial.println("DRY WASTE");

        targetAngle = DRY_ANGLE;
      }

      // Rotate platform first

      smoothMove(
        platform,
        currentPlatform,
        targetAngle,
        MOVE_TIME
      );

      currentPlatform = targetAngle;

      // Wait for platform to settle

      delay(SETTLE_TIME);

      // Open flipper

      smoothMove(
        flipper,
        currentFlipper,
        FLIPPER_OPEN,
        MOVE_TIME
      );

      currentFlipper = FLIPPER_OPEN;

      // Allow waste to fall

      delay(DROP_TIME);

      // Close flipper

      smoothMove(
        flipper,
        currentFlipper,
        FLIPPER_CLOSED,
        MOVE_TIME
      );

      currentFlipper = FLIPPER_CLOSED;

      Serial.println("Process Complete");

      // Wait until current waste leaves IR sensor

      while (digitalRead(IR_PIN) == IR_DETECTED) {

        delay(50);
      }

      delay(300);

      Serial.println("Ready For Next Waste");
    }
  }
}
