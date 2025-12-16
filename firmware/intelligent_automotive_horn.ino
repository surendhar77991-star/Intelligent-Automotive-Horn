
#include <Arduino.h>
#define TRIG_PIN 9
#define ECHO_PIN 10
#define LED_PIN 2
#define BUZZER_LEFT 3
#define BUZZER_RIGHT 4

#define AMBIENT_PIN A0
#define ANGLE_PIN A1
#define GPS_LAT_PIN A2
#define GPS_LON_PIN A3

// No-honking zone boundaries (example)
const float noHornLatMin = 12.9700, noHornLatMax = 12.9730;
const float noHornLonMin = 77.5930, noHornLonMax = 77.5960;

void setup() {
  Serial.begin(9600);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_LEFT, OUTPUT);
  pinMode(BUZZER_RIGHT, OUTPUT);
}

float getDistanceCM() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  float distance = (duration * 0.0343) / 2;
  return distance;
}

void loop() {
  // Simulate inputs
  float ambientSPL = map(analogRead(AMBIENT_PIN), 0, 1023, 40, 100); // dB
  float vehicleAngle = map(analogRead(ANGLE_PIN), 0, 1023, -90, 90); // Degrees
  float gpsLat = map(analogRead(GPS_LAT_PIN), 0, 1023, 129700, 129750) / 10000.0;
  float gpsLon = map(analogRead(GPS_LON_PIN), 0, 1023, 775930, 775960) / 10000.0;
  float distance = getDistanceCM();

  // No-honking zone logic
  bool noHornZone = (gpsLat >= noHornLatMin && gpsLat <= noHornLatMax && gpsLon >= noHornLonMin && gpsLon <= noHornLonMax);

  // Horn volume logic (psychoacoustic)
  int hornVolume = 0;
  if (noHornZone) hornVolume = 80; // Lower volume in zone
  else if (ambientSPL < 60) hornVolume = 120; // Lower ambient, lower horn
  else if (ambientSPL > 85) hornVolume = 255; // High ambient, max horn
  else hornVolume = map(ambientSPL, 60, 85, 120, 255);

  // Directional horn logic
  int leftHorn = 0, rightHorn = 0;
  if (vehicleAngle < -30) { leftHorn = hornVolume; rightHorn = 0; }
  else if (vehicleAngle > 30) { leftHorn = 0; rightHorn = hornVolume; }
  else { leftHorn = hornVolume; rightHorn = hornVolume; }

  // Output
  analogWrite(BUZZER_LEFT, leftHorn);
  analogWrite(BUZZER_RIGHT, rightHorn);
  digitalWrite(LED_PIN, (distance > 0 && distance < 30) ? HIGH : LOW);

  // Serial output
  Serial.print("Distance: "); Serial.print(distance); Serial.print(" cm | ");
  Serial.print("Ambient: "); Serial.print(ambientSPL); Serial.print(" dB | ");
  Serial.print("Angle: "); Serial.print(vehicleAngle); Serial.print("° | ");
  Serial.print("GPS: "); Serial.print(gpsLat, 4); Serial.print(", "); Serial.print(gpsLon, 4);
  Serial.print(" | Zone: "); Serial.print(noHornZone ? "No-Horn" : "Allowed");
  Serial.print(" | Horn Vol: "); Serial.print(hornVolume);
  Serial.print(" | Horn Dir: ");
  if (vehicleAngle < -30) Serial.println("Left");
  else if (vehicleAngle > 30) Serial.println("Right");
  else Serial.println("Front");

  delay(500);
}