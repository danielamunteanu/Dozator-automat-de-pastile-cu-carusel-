const int BUZZER = 11;

void setup() {
  Serial.begin(9600);
  pinMode(BUZZER, OUTPUT);
}

void loop() {
  // 1) buzzer ACTIV: suna la HIGH
  Serial.println("Activ: HIGH 1s");
  digitalWrite(BUZZER, HIGH);
  delay(1000);
  digitalWrite(BUZZER, LOW);
  delay(1000);

  // 2) buzzer PASIV: are nevoie de frecventa (tone)
  Serial.println("Pasiv: tone 1000 Hz 1s");
  tone(BUZZER, 1000);
  delay(1000);
  noTone(BUZZER);
  delay(2000);
}