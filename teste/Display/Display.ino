const int CLK = 4;
const int DIO = 5;
const uint8_t SEG[10] = {0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F};

void bd() { delayMicroseconds(5); }

void startCond() {
  digitalWrite(CLK, HIGH); digitalWrite(DIO, HIGH); bd();
  digitalWrite(DIO, LOW); bd();
  digitalWrite(CLK, LOW); bd();
}

void stopCond() {
  digitalWrite(CLK, LOW); digitalWrite(DIO, LOW); bd();
  digitalWrite(CLK, HIGH); bd();
  digitalWrite(DIO, HIGH); bd();
}

void writeByte(uint8_t b) {
  for (int i = 0; i < 8; i++) {
    digitalWrite(CLK, LOW);
    digitalWrite(DIO, b & 1);
    bd();
    digitalWrite(CLK, HIGH); bd();
    b >>= 1;
  }
  // bit de confirmare (ACK)
  digitalWrite(CLK, LOW);
  pinMode(DIO, INPUT);
  bd();
  digitalWrite(CLK, HIGH); bd();
  digitalWrite(CLK, LOW);
  pinMode(DIO, OUTPUT);
}

void showRaw(uint8_t a, uint8_t b, uint8_t c, uint8_t d) {
  startCond(); writeByte(0x40); stopCond();          // auto-increment
  startCond(); writeByte(0xC0);                      // adresa 0
  writeByte(a); writeByte(b); writeByte(c); writeByte(d);
  stopCond();
  startCond(); writeByte(0x88 | 7); stopCond();      // display ON, luminozitate maxima
}

void showNumber(int n) {
  showRaw(SEG[(n / 1000) % 10], SEG[(n / 100) % 10], SEG[(n / 10) % 10], SEG[n % 10]);
}

void setup() {
  pinMode(CLK, OUTPUT);
  pinMode(DIO, OUTPUT);
}

void loop() {
  showRaw(0xFF, 0xFF, 0xFF, 0xFF);   // toate segmentele: 8.8.8.8.
  delay(1500);
  showNumber(1234);
  delay(1500);
  for (int n = 0; n <= 9999; n += 7) {   // numaratoare
    showNumber(n);
    delay(40);
  }
}