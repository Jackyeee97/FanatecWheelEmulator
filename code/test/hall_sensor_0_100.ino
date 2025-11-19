const int clutchPin = A0; //Analogic pin

// calibration: insert the values you read here
int clutchRawMin = 300;  // resting value 
int clutchRawMax = 700;  // full travel value

// clamp function
int clampInt(int v, int mn, int mx) {
  if (v < mn) return mn;
  if (v > mx) return mx;
  return v;
}

void setup() {
  Serial.begin(115200);
}

void loop() {
  int raw = analogRead(clutchPin);

  // clamp within min/max
  raw = clampInt(raw, clutchRawMin, clutchRawMax);

  // map to 0–100
  long num = (long)(raw - clutchRawMin) * 100L;
  int percent = (int)(num / (clutchRawMax - clutchRawMin));

  Serial.print("Frizione raw=");
  Serial.print(raw);
  Serial.print("   ->   ");
  Serial.print(percent);
  Serial.println("%");

  delay(50);
}
