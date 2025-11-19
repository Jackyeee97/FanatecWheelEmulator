
//definition of a 2x2 matrix button test
const int rows[2] = {5, 6};  // R0 = D5, R1 = D6
const int cols[2] = {7, 8};  // C0 = D7, C1 = D8

void setup() {
  Serial.begin(115200);

  // ROWS = OUTPUT and set them HIGH (inactive)
  for (int r = 0; r < 2; r++) {
    pinMode(rows[r], OUTPUT);
    digitalWrite(rows[r], HIGH);
  }

  // COLUMNS = INPUT_PULLUP
  for (int c = 0; c < 2; c++) {
    pinMode(cols[c], INPUT_PULLUP);
  }

  Serial.println("2x2 matrix test ready!");
}

void loop() {
  for (int r = 0; r < 2; r++) {

    // Activate only this row
    digitalWrite(rows[r], LOW);

    for (int c = 0; c < 2; c++) {
      int value = digitalRead(cols[c]); // LOW = pressed

      if (value == LOW) {
        int btn = r * 2 + c + 1;  // convert to button 1..4
        Serial.print("Button ");
        Serial.print(btn);
        Serial.println(" premuto!");
      }
    }

    // Deactivate the row, set it HIGH
    digitalWrite(rows[r], HIGH);
  }

  delay(50); // stable for test
}
