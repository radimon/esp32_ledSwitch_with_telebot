void setup() {
  Serial.begin(115200);
}

void loop() {
  int val = touchRead(4);
  Serial.println(val);
  delay(100);
}