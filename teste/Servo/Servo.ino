#include <Servo.h>

Servo s;

void setup() {
  Serial.begin(9600);
  s.attach(9);          // semnal servo pe D9
  s.write(90);          // pornește la mijloc
  delay(1000);
}

void loop() {
  Serial.println("0 grade");
  s.write(0);
  delay(1500);

  Serial.println("90 grade");
  s.write(90);
  delay(1500);

  Serial.println("180 grade");
  s.write(180);
  delay(1500);

  Serial.println("90 grade");
  s.write(90);
  delay(1500);
}