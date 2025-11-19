const int hallPin = A0; //Analogic pin
const int threshold = 600;   //change this value to adjust sensitivity
void setup() {
  Serial.begin(115200);
}

void loop() {
  int val = analogRead(hallPin);

  int state = (val > threshold) ? 1 : 0;

  Serial.print("Hall: ");
  Serial.print(val);
  Serial.print(" -> ");
  Serial.println(state);

  delay(50);
}
