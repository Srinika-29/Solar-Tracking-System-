#include <Servo.h>

// ==========================================
//          SUNTRACK 360 V2.0
//   INTELLIGENT SOLAR TRACKING SYSTEM
// ==========================================

// PIN CONFIGURATION

#define LDR_LEFT A0
#define LDR_RIGHT A1
#define ACS_PIN A2
#define SERVO_PIN 4

// ==========================================
// SERVO CONFIGURATION
// ==========================================

Servo solarServo;

int servoPosition = 90;

const int MIN_ANGLE = 0;
const int MAX_ANGLE = 180;

// Faster tracking settings
const int MOVEMENT_STEP = 4;

const int NORMAL_THRESHOLD = 50;

int trackingThreshold = NORMAL_THRESHOLD;

const unsigned long CHECK_INTERVAL = 100;
const unsigned long CONFIRM_TIME = 300;

unsigned long lastCheck = 0;
unsigned long differenceStart = 0;

bool differenceDetected = false;

// ==========================================
// ACS712 CONFIGURATION
// ==========================================

// Select sensitivity according to your sensor:
//
// ACS712 5A  = 0.185
// ACS712 20A = 0.100
// ACS712 30A = 0.066

const float SENSITIVITY = 0.185;

// Zero-current voltage
float zeroVoltage = 2.5;

// Current protection threshold
const float HIGH_CURRENT_LIMIT = 0.80;

float motorCurrent = 0;

unsigned long pauseUntil = 0;

// ==========================================
// CURRENT MEASUREMENT
// ==========================================

float readCurrent()
{
  long total = 0;

  for (int i = 0; i < 100; i++)
  {
    total += analogRead(ACS_PIN);
    delayMicroseconds(200);
  }

  float average = total / 100.0;

  float voltage = average * (5.0 / 1023.0);

  float current =
    abs(voltage - zeroVoltage) / SENSITIVITY;

  return current;
}

// ==========================================
// SETUP
// ==========================================

void setup()
{
  Serial.begin(9600);

  solarServo.attach(SERVO_PIN);

  solarServo.write(servoPosition);

  delay(1000);

  Serial.println("==============================");
  Serial.println("       SUNTRACK 360");
  Serial.println(" INTELLIGENT TRACKING SYSTEM");
  Serial.println("==============================");

  Serial.println("Calibrating ACS712...");

  // IMPORTANT:
  // Keep current flowing through ACS712 at zero
  // during this calibration.
  // Disconnect servo power from ACS712 IP terminals.

  long total = 0;

  for (int i = 0; i < 500; i++)
  {
    total += analogRead(ACS_PIN);
    delay(2);
  }

  zeroVoltage =
    (total / 500.0) * (5.0 / 1023.0);

  Serial.print("ACS712 Zero Voltage: ");
  Serial.println(zeroVoltage, 3);

  Serial.println("CALIBRATION COMPLETE");
  Serial.println("SUNTRACK 360 READY");
}

// ==========================================
// MAIN PROGRAM
// ==========================================

void loop()
{
  // ----------------------------------------
  // 1. READ LDR SENSORS
  // ----------------------------------------

  int leftLight = analogRead(LDR_LEFT);
  int rightLight = analogRead(LDR_RIGHT);

  int difference = abs(leftLight - rightLight);

  // ----------------------------------------
  // 2. READ MOTOR CURRENT
  // ----------------------------------------

  motorCurrent = readCurrent();

  // ----------------------------------------
  // 3. CURRENT-BASED PROTECTION
  // ----------------------------------------

  if (motorCurrent > HIGH_CURRENT_LIMIT)
  {
    pauseUntil = millis() + 1000;

    Serial.println("WARNING: HIGH MOTOR CURRENT");
    Serial.println("TRACKING TEMPORARILY PAUSED");
  }

  // ----------------------------------------
  // 4. INTELLIGENT SOLAR TRACKING
  // ----------------------------------------

  if (difference > trackingThreshold)
  {
    if (!differenceDetected)
    {
      differenceDetected = true;
      differenceStart = millis();
    }

    // Confirm persistent sunlight difference

    if (millis() - differenceStart >= CONFIRM_TIME)
    {
      if (millis() - lastCheck >= CHECK_INTERVAL)
      {
        lastCheck = millis();

        // Check whether movement is allowed

        if (millis() >= pauseUntil)
        {
          if (leftLight > rightLight)
          {
            servoPosition -= MOVEMENT_STEP;
          }
          else
          {
            servoPosition += MOVEMENT_STEP;
          }

          servoPosition = constrain(
            servoPosition,
            MIN_ANGLE,
            MAX_ANGLE
          );

          solarServo.write(servoPosition);

          Serial.println("TRACKING: ADJUSTING");

        }
        else
        {
          Serial.println("OPTIMISATION: MOVEMENT PAUSED");
        }
      }
    }
  }
  else
  {
    differenceDetected = false;

    Serial.println("TRACKING: BALANCED");
  }

  // ----------------------------------------
  // 5. SERIAL MONITOR OUTPUT
  // ----------------------------------------

  Serial.println("------------------------------");

  Serial.print("LEFT LDR: ");
  Serial.println(leftLight);

  Serial.print("RIGHT LDR: ");
  Serial.println(rightLight);

  Serial.print("LIGHT DIFFERENCE: ");
  Serial.println(difference);

  Serial.print("SERVO ANGLE: ");
  Serial.println(servoPosition);

  Serial.print("MOTOR CURRENT: ");
  Serial.print(motorCurrent, 3);
  Serial.println(" A");

  Serial.print("TRACKING THRESHOLD: ");
  Serial.println(trackingThreshold);

  if (difference <= trackingThreshold)
  {
    Serial.println("STATUS: OPTIMAL LIGHT BALANCE");
  }

  Serial.println("------------------------------");

  delay(20);
}
