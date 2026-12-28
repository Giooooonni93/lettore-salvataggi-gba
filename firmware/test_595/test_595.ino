// Collaudo dei due 74HC595, SENZA cartuccia nello slot.
// Ogni secondo una sola linea di indirizzo e' alta (3,3 V): AD0, poi AD1 ... fino ad AD15.
// Si controlla con il tester (o un LED con resistenza da 1 kohm verso GND)
// sui pin 6...21 dell'adattatore: la linea alta deve "scorrere" nell'ordine giusto.

const uint8_t PIN_SER = D2, PIN_SRCLK = D3, PIN_RCLK = D4;

void setAddress(uint16_t a) {
  for (int8_t i = 15; i >= 0; i--) {
    digitalWrite(PIN_SER, (a >> i) & 1);
    delayMicroseconds(1);
    digitalWrite(PIN_SRCLK, HIGH);
    delayMicroseconds(1);
    digitalWrite(PIN_SRCLK, LOW);
  }
  digitalWrite(PIN_RCLK, HIGH);
  delayMicroseconds(1);
  digitalWrite(PIN_RCLK, LOW);
}

void setup() {
  pinMode(PIN_SER, OUTPUT);
  pinMode(PIN_SRCLK, OUTPUT); digitalWrite(PIN_SRCLK, LOW);
  pinMode(PIN_RCLK, OUTPUT);  digitalWrite(PIN_RCLK, LOW);
  Serial.begin(115200);
}

void loop() {
  for (uint8_t i = 0; i < 16; i++) {
    setAddress(1u << i);
    Serial.print("Alta solo AD");
    Serial.print(i);
    Serial.print(" -> pin ");
    Serial.println(i + 6);   // pin dell'adattatore da misurare
    delay(1000);
  }
}
