// Test simplu: senzor HC-SR04 + RTC DS3231 (un singur fisier, fara biblioteci externe)
// HC-SR04: TRIG = D3, ECHO = D2, VCC = 5V, GND
// DS3231 : SDA = A4, SCL = A5, VCC = 5V, GND
// Serial Monitor: 9600 baud. Trimite 's' ca sa setezi ceasul la ora compilarii.

#include <Wire.h>

const uint8_t TRIG = 3;
const uint8_t ECHO = 2;
const uint8_t DS3231_ADDR = 0x68;

uint8_t bcd2dec(uint8_t v) { return (v >> 4) * 10 + (v & 0x0F); }
uint8_t dec2bcd(uint8_t v) { return ((v / 10) << 4) | (v % 10); }

// distanta in cm, -1 daca nu primeste ecou (nimic in fata sau cablu gresit)
float distantaCm() {
  digitalWrite(TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG, LOW);
  unsigned long us = pulseIn(ECHO, HIGH, 30000UL);  // max ~5 m
  if (us == 0) return -1;
  return us / 58.0;
}

// citeste ceasul; false daca DS3231 nu raspunde pe I2C
bool citesteCeas(uint8_t &h, uint8_t &m, uint8_t &s,
                 uint8_t &zi, uint8_t &luna, uint16_t &an, bool &oprit) {
  Wire.beginTransmission(DS3231_ADDR);
  Wire.write(0x00);
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom(DS3231_ADDR, (uint8_t)7) != 7) return false;
  s    = bcd2dec(Wire.read() & 0x7F);
  m    = bcd2dec(Wire.read());
  h    = bcd2dec(Wire.read() & 0x3F);
  Wire.read();                                   // ziua saptamanii (nefolosita)
  zi   = bcd2dec(Wire.read());
  luna = bcd2dec(Wire.read() & 0x1F);
  an   = 2000 + bcd2dec(Wire.read());

  Wire.beginTransmission(DS3231_ADDR);           // bitul OSF = ceasul s-a oprit, ora nesigura
  Wire.write(0x0F);
  Wire.endTransmission();
  Wire.requestFrom(DS3231_ADDR, (uint8_t)1);
  oprit = Wire.read() & 0x80;
  return true;
}

// seteaza ceasul la ora la care a fost compilat programul
void seteazaCeas() {
  char luniTxt[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
  char lunaNume[4] = {0};
  int zi, an, h, m, s;
  sscanf(__DATE__, "%3s %d %d", lunaNume, &zi, &an);
  sscanf(__TIME__, "%d:%d:%d", &h, &m, &s);
  int luna = (strstr(luniTxt, lunaNume) - luniTxt) / 3 + 1;

  Wire.beginTransmission(DS3231_ADDR);
  Wire.write(0x00);
  Wire.write(dec2bcd(s));
  Wire.write(dec2bcd(m));
  Wire.write(dec2bcd(h));
  Wire.write(1);                                 // ziua saptamanii (nefolosita)
  Wire.write(dec2bcd(zi));
  Wire.write(dec2bcd(luna));
  Wire.write(dec2bcd(an - 2000));
  Wire.endTransmission();

  Wire.beginTransmission(DS3231_ADDR);           // sterge bitul OSF
  Wire.write(0x0F);
  Wire.write(0x00);
  Wire.endTransmission();
  Serial.println(F(">> Ceas setat la ora compilarii."));
}

void p2(uint8_t v) { if (v < 10) Serial.print('0'); Serial.print(v); }

void setup() {
  Serial.begin(9600);
  pinMode(TRIG, OUTPUT);
  pinMode(ECHO, INPUT);
  Wire.begin();
  Serial.println(F("Test HC-SR04 + DS3231  (trimite 's' ca sa setezi ceasul)"));
}

void loop() {
  if (Serial.available() && Serial.read() == 's') seteazaCeas();

  uint8_t h, m, s, zi, luna; uint16_t an; bool oprit;
  Serial.print(F("RTC: "));
  if (citesteCeas(h, m, s, zi, luna, an, oprit)) {
    p2(zi); Serial.print('.'); p2(luna); Serial.print('.'); Serial.print(an);
    Serial.print(' ');
    p2(h); Serial.print(':'); p2(m); Serial.print(':'); p2(s);
    if (oprit) Serial.print(F("  (ora nesetata! trimite 's')"));
  } else {
    Serial.print(F("NU RASPUNDE (verifica SDA=A4, SCL=A5, VCC, GND)"));
  }

  Serial.print(F("   |   Distanta: "));
  float d = distantaCm();
  if (d < 0) Serial.println(F("fara ecou (nimic in fata sau TRIG/ECHO gresite)"));
  else { Serial.print(d, 1); Serial.println(F(" cm")); }

  delay(500);
}
