/*
  Author:
  Learning Intention: Students will use an ultrasonic sensor to control a servo motor

  Student Notes:
  1. Make sure you include flow chart of your logic
  2. Students should aim to implement different logic approaches to the problem

  3. Suggested Grove ports: Ultrasonic D2 (single signal pin), Servo D3
*/

/*
  Author:
  Learning Intention: Use an ultrasonic sensor to control a servo boom gate.

  Wiring:
  - Grove Ultrasonic Sensor signal: D2
  - Grove Servo signal: D3

  Flow chart:
  Start -> read distance -> vehicle near?
    Yes -> open gate
    No  -> close now (Version A) OR start/continue clear timer (Version B)

  Logic comparison:
  Version A: Opens below the threshold and closes immediately when clear.
             Simple, but the gate may close too soon as a car drives through.

  Version B: Uses gate states. It opens fully, stays open while a car is present,
             then waits for a clear delay before closing. This is safer and smoother.
*/

#include <Servo.h>

const byte ULTRASONIC_PIN = 2;
const byte SERVO_PIN = 3;

const int OPEN_ANGLE = 90;
const int CLOSED_ANGLE = 0;
const int VEHICLE_DISTANCE_CM = 20;
const unsigned long CLEAR_DELAY_MS = 3000;

// Change this to false to test Version A.
const bool USE_STATE_MACHINE = true;

Servo gateServo;

enum GateState {
  GATE_CLOSED,
  GATE_OPEN,
  GATE_WAITING_TO_CLOSE
};

GateState gateState = GATE_CLOSED;
unsigned long clearStartTime = 0;

long readDistanceCm() {
  pinMode(ULTRASONIC_PIN, OUTPUT);
  digitalWrite(ULTRASONIC_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(ULTRASONIC_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(ULTRASONIC_PIN, LOW);

  pinMode(ULTRASONIC_PIN, INPUT);
  unsigned long duration = pulseIn(ULTRASONIC_PIN, HIGH, 30000);

  if (duration == 0) {
    return -1; // No echo received.
  }

  return duration / 58; // Convert echo time to centimetres.
}

void openGate() {
  gateServo.write(OPEN_ANGLE);
}

void closeGate() {
  gateServo.write(CLOSED_ANGLE);
}

void runVersionA(bool vehiclePresent) {
  // Version A: close immediately when the vehicle is no longer detected.
  if (vehiclePresent) {
    openGate();
  } else {
    closeGate();
  }
}

void runVersionB(bool vehiclePresent) {
  // Version B: hold the gate open until the area has been clear for 3 seconds.
  switch (gateState) {
    case GATE_CLOSED:
      if (vehiclePresent) {
        openGate();
        gateState = GATE_OPEN;
      }
      break;

    case GATE_OPEN:
      if (!vehiclePresent) {
        clearStartTime = millis();
        gateState = GATE_WAITING_TO_CLOSE;
      }
      break;

    case GATE_WAITING_TO_CLOSE:
      if (vehiclePresent) {
        gateState = GATE_OPEN; // Another vehicle is still near the gate.
      } else if (millis() - clearStartTime >= CLEAR_DELAY_MS) {
        closeGate();
        gateState = GATE_CLOSED;
      }
      break;
  }
}

void setup() {
  Serial.begin(115200);

  gateServo.attach(SERVO_PIN);
  closeGate();

  Serial.println("Boom gate ready");
}

void loop() {
  long distanceCm = readDistanceCm();
  bool vehiclePresent =
      distanceCm > 0 && distanceCm <= VEHICLE_DISTANCE_CM;

  Serial.print("Distance: ");
  Serial.print(distanceCm);
  Serial.print(" cm | Vehicle present: ");
  Serial.println(vehiclePresent ? "YES" : "NO");

  if (USE_STATE_MACHINE) {
    runVersionB(vehiclePresent);
  } else {
    runVersionA(vehiclePresent);
  }

  delay(100);
}
