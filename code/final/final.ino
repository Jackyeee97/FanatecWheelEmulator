#include "pins_arduino.h"
#include <avr/pgmspace.h>

//#define HAS_TM1637_DISPLAY // comment out if you're not using a TM1637 4 digits 7 segment display
#ifdef HAS_TM1637_DISPLAY
  #include <TM1637Display.h>
  #define TM_CLKPIN 0
  #define TM_DIOPIN 1
  #define TM_BRIGHTNESS 5 // (0..7), sets the brightness of the display. 0=min, 7=max
  TM1637Display display = TM1637Display(TM_CLKPIN, TM_DIOPIN);
  uint8_t TM_data[] = { 0x00, 0x00, 0x00, 0x00 };
  const uint8_t TM_race[] = { 0x50, 0x77, 0x58, 0x79 };
  const uint8_t TM_crc[] = {0x39, 0x50, 0x39};
#endif

//#define DISPLAY_CRC8_MATCH_ON_SERIAL
//#define DISPLAY_CRC8_MISMATCH_ON_SERIAL
//#define DISPLAY_CRC8_MISMATCH_ON_ALPHANUMERIC
//#define DISPLAY_ALPHANUMERIC_DATA_WHEN_MISMATCH_ON_SERIAL

// Hall sensors per shifter (2 shifter)
#define HAS_HALL_SHIFTERS
#ifdef HAS_HALL_SHIFTERS
  #define HALL_SHIFTER_1_PIN A0  // Hall sensor 01 per shifter sinistro
  #define HALL_SHIFTER_2_PIN A1  // Hall sensor 02 per shifter destro
  #define HALL_THRESHOLD 512     // Soglia per rilevare l'attivazione
  int prevShifter1Val = 0;
  int prevShifter2Val = 0;
#endif

// Hall sensors per frizioni (0-100%)
#define HAS_HALL_CLUTCHES
#ifdef HAS_HALL_CLUTCHES
  #define HALL_CLUTCH_L_PIN A2   // Hall sensor frizione sinistra
  #define HALL_CLUTCH_R_PIN A3   // Hall sensor frizione destra
  int clutchLVal = 0;
  int clutchRVal = 0;
#endif

#define dataLength 33
#define CS_ISR 2 // connect SPI Cable Select pin to Arduino's D2 & D10
#define PRINTBIN(Num) for (uint32_t t = (1UL << (sizeof(Num) * 8) - 1); t; t >>= 1) Serial.write(Num& t ? '1' : '0');

// Matrice di bottoni 2x2
#define HAS_BUTTON_MATRIX
#ifdef HAS_BUTTON_MATRIX
  #define MATRIX_ROWS 2
  #define MATRIX_COLS 2
  uint8_t rowPins[MATRIX_ROWS] = {5, 6};    // Pin per le righe
  uint8_t colPins[MATRIX_COLS] = {7, 8};    // Pin per le colonne
  uint8_t buttonBits[MATRIX_ROWS][MATRIX_COLS] = {
    {1, 2},   // Riga 1: bottone bit 1 e 2
    {3, 4}    // Riga 2: bottone bit 3 e 4
  };
  bool buttonStates[MATRIX_ROWS][MATRIX_COLS] = {{false, false}, {false, false}};
#endif

uint8_t mosiBuf[dataLength]; // buffer for the incoming data on the mosi line
volatile unsigned long lastPrintMillis = 0;
int selectedButtonByte = 2;
uint8_t incByte, prevPrintedByte, prevAlphaDisp[3];
volatile uint8_t isrIndex = 0;
unsigned long delayMillis = 400;

// CRC lookup table with polynomial of 0x131
PROGMEM const unsigned char _crc8_table[256] = {
  0, 94, 188, 226, 97, 63, 221, 131, 194, 156, 126, 32, 163, 253, 31, 65,
  157, 195, 33, 127, 252, 162, 64, 30, 95, 1, 227, 189, 62, 96, 130, 220,
  35, 125, 159, 193, 66, 28, 254, 160, 225, 191, 93, 3, 128, 222, 60, 98,
  190, 224, 2, 92, 223, 129, 99, 61, 124, 34, 192, 158, 29, 67, 161, 255,
  70, 24, 250, 164, 39, 121, 155, 197, 132, 218, 56, 102, 229, 187, 89, 7,
  219, 133, 103, 57, 186, 228, 6, 88, 25, 71, 165, 251, 120, 38, 196, 154,
  101, 59, 217, 135, 4, 90, 184, 230, 167, 249, 27, 69, 198, 152, 122, 36,
  248, 166, 68, 26, 153, 199, 37, 123, 58, 100, 134, 216, 91, 5, 231, 185,
  140, 210, 48, 110, 237, 179, 81, 15, 78, 16, 242, 172, 47, 113, 147, 205,
  17, 79, 173, 243, 112, 46, 204, 146, 211, 141, 111, 49, 178, 236, 14, 80,
  175, 241, 19, 77, 206, 144, 114, 44, 109, 51, 209, 143, 12, 82, 176, 238,
  50, 108, 142, 208, 83, 13, 239, 177, 240, 174, 76, 18, 145, 207, 45, 115,
  202, 148, 118, 40, 171, 245, 23, 73, 8, 86, 180, 234, 105, 55, 213, 139,
  87, 9, 235, 181, 54, 104, 138, 212, 149, 203, 41, 119, 244, 170, 72, 22,
  233, 183, 85, 11, 136, 214, 52, 106, 43, 117, 151, 201, 74, 20, 246, 168,
  116, 42, 200, 150, 21, 75, 169, 247, 182, 232, 10, 84, 215, 137, 107, 53
};

// ClubSport Porsche 918 RSR packet
uint8_t returnData[dataLength] = {
  0xA5, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0xfc
};

// return CRC8 from buf
uint8_t crc8(const uint8_t* buf, uint8_t length) {
  uint8_t crc = 0xff;
  while (length) {
    crc = pgm_read_byte_near(_crc8_table + (*buf ^ crc));
    buf++;
    length--;
  }
  return crc;
}

void setup() {
  pinMode(MISO, OUTPUT);
  pinMode(SCK, INPUT);
  pinMode(MOSI, INPUT);
  pinMode(CS_ISR, INPUT);
  pinMode(SS, INPUT);

  #ifdef HAS_BUTTON_MATRIX
    // Configura i pin della matrice
    for (int i = 0; i < MATRIX_ROWS; i++) {
      pinMode(rowPins[i], OUTPUT);
      digitalWrite(rowPins[i], HIGH); // Inizialmente tutte le righe HIGH
    }
    for (int i = 0; i < MATRIX_COLS; i++) {
      pinMode(colPins[i], INPUT_PULLUP); // Colonne con pullup
    }
  #endif

  #ifdef HAS_HALL_SHIFTERS
    pinMode(HALL_SHIFTER_1_PIN, INPUT);
    pinMode(HALL_SHIFTER_2_PIN, INPUT);
  #endif

  #ifdef HAS_HALL_CLUTCHES
    pinMode(HALL_CLUTCH_L_PIN, INPUT);
    pinMode(HALL_CLUTCH_R_PIN, INPUT);
  #endif

  returnData[1] = 0x03; // ClubSport Porsche 918 RSR

  Serial.begin(250000);

  #ifdef HAS_TM1637_DISPLAY
    display.clear();
    display.setBrightness(TM_BRIGHTNESS);
    display.setSegments(TM_race);
    delay(1000);
    display.clear();
  #endif

  attachInterrupt(digitalPinToInterrupt(CS_ISR), cableselect, RISING);

  SPCR |= _BV(SPE);   // turn on SPI
  SPCR |= _BV(SPIE);  // turn on interrupts
  SPCR |= _BV(CPHA);  // SPI Mode 1

  Serial.print("SPCR byte (binary):");
  Serial.println(SPCR, BIN);
}

void cableselect() {
  SPCR &= ~_BV(SPIE);
  SPDR = returnData[0];
  isrIndex = 0;
  SPCR |= _BV(SPIE);
}

// SPI interrupt routine
ISR(SPI_STC_vect) {
  byte c = SPDR;
  mosiBuf[isrIndex] = c;
  isrIndex++;
  if (isrIndex >= dataLength) {
    isrIndex = 0;
  }
  SPDR = returnData[isrIndex];
}

void loop() {
  readSerial();
  readButtonMatrix();
  readHallShifters();
  readHallClutches();
  calcOutgoingCrc();
  printButtonByteToSerial();
  bool crc8Stat = checkIncomingCrc();
  refreshAlphanumericDisplays(crc8Stat);
}

void readButtonMatrix() {
  #ifdef HAS_BUTTON_MATRIX
    for (int row = 0; row < MATRIX_ROWS; row++) {
      // Attiva la riga corrente (LOW)
      digitalWrite(rowPins[row], LOW);
      delayMicroseconds(10); // Piccolo delay per stabilizzare
      
      // Leggi tutte le colonne
      for (int col = 0; col < MATRIX_COLS; col++) {
        bool currentState = !digitalRead(colPins[col]); // Inverte perché usa pullup
        
        // Se lo stato è cambiato
        if (currentState != buttonStates[row][col]) {
          buttonStates[row][col] = currentState;
          buttonBitChange(buttonBits[row][col], currentState);
          
          Serial.print("Button [");
          Serial.print(row);
          Serial.print("][");
          Serial.print(col);
          Serial.print("] = ");
          Serial.println(currentState ? "PRESSED" : "RELEASED");
        }
      }
      
      // Disattiva la riga (HIGH)
      digitalWrite(rowPins[row], HIGH);
    }
  #endif
}

void readHallShifters() {
  #ifdef HAS_HALL_SHIFTERS
    // Leggi shifter sinistro (paddle sinistro)
    int shifter1Read = analogRead(HALL_SHIFTER_1_PIN);
    int shifter1Val = (shifter1Read > HALL_THRESHOLD) ? 1 : 0;
    
    if (shifter1Val != prevShifter1Val) {
      buttonBitChange(12, shifter1Val); // Bit 12 = Left paddle
      Serial.print("Left Shifter: ");
      Serial.println(shifter1Val ? "ACTIVE" : "INACTIVE");
      prevShifter1Val = shifter1Val;
    }
    
    // Leggi shifter destro (paddle destro)
    int shifter2Read = analogRead(HALL_SHIFTER_2_PIN);
    int shifter2Val = (shifter2Read > HALL_THRESHOLD) ? 1 : 0;
    
    if (shifter2Val != prevShifter2Val) {
      buttonBitChange(9, shifter2Val); // Bit 9 = Right paddle
      Serial.print("Right Shifter: ");
      Serial.println(shifter2Val ? "ACTIVE" : "INACTIVE");
      prevShifter2Val = shifter2Val;
    }
  #endif
}

void readHallClutches() {
  #ifdef HAS_HALL_CLUTCHES
    // Leggi frizione sinistra (0-100%)
    clutchLVal = map(analogRead(HALL_CLUTCH_L_PIN), 0, 1023, 0, 100);
    
    // Leggi frizione destra (0-100%)
    clutchRVal = map(analogRead(HALL_CLUTCH_R_PIN), 0, 1023, 0, 100);
    
    // Stampa valori frizioni (ogni 500ms per non intasare il serial)
    static unsigned long lastClutchPrint = 0;
    if (millis() - lastClutchPrint > 500) {
      Serial.print("Clutch L: ");
      Serial.print(clutchLVal);
      Serial.print("% | Clutch R: ");
      Serial.print(clutchRVal);
      Serial.println("%");
      lastClutchPrint = millis();
    }
    
    // Puoi mappare i valori delle frizioni su byte specifici del returnData
    // se il protocollo Fanatec supporta input analogici per le frizioni
    // returnData[X] = clutchLVal; // esempio
    // returnData[Y] = clutchRVal; // esempio
  #endif
}

void buttonBitChange(uint8_t buttonBit, bool bitOn) {
  if (bitOn) {
    if (buttonBit < 23)
      returnData[2 + ((buttonBit - 1) / 8)] |= (1 << (((buttonBit - 1) % 8)));
    else
      returnData[7] |= (1 << (30 - buttonBit));
  } else {
    if (buttonBit < 23)
      returnData[2 + ((buttonBit - 1) / 8)] &= ~(1 << (((buttonBit - 1) % 8)));
    else
      returnData[7] &= ~(1 << (30 - buttonBit));
  }
}

void readSerial() {
  if (Serial.available() > 0) {
    incByte = Serial.read();
    Serial.println((char)incByte);
    
    if (incByte == 'i') printmosibuf();
    if (incByte == 'o') printmisobuf();
    if (incByte == 'd') refreshAlphanumericDisplays(true);
    
    if ((incByte >= 'A') && (incByte <= 'J')) {
      selectedButtonByte = (incByte - 'A' + 2);
      Serial.print("Selected button byte:");
      Serial.println(selectedButtonByte);
      PRINTBIN(returnData[selectedButtonByte]);
      Serial.print(" ");
      printHex(returnData[selectedButtonByte], 2);
      Serial.println();
    }
    
    if ((incByte >= '1') && (incByte <= '8')) {
      returnData[selectedButtonByte] ^= (1 << (incByte - '1'));
      printmisobuf();
    }
  }
}

void printHex(int num, int precision) {
  char tmp[16];
  char format[128];
  sprintf(format, "0x%%.%dX", precision);
  sprintf(tmp, format, num);
  Serial.print(tmp);
}

void refreshAlphanumericDisplays(bool crc8Stat) {
  bool displaychanged = false;
  for (int i = 2; i <= 4; i++) {
    if (mosiBuf[i] != prevAlphaDisp[i - 2]) {
      displaychanged = true;
      break;
    }
  }

  #ifdef DISPLAY_ALPHANUMERIC_DATA_WHEN_MISMATCH_ON_SERIAL
    if (displaychanged) {
  #else
    if (crc8Stat && displaychanged) {
  #endif
      for (int i = 2; i <= 4; i++) {
        uint8_t p = mosiBuf[i] & 0x7F;
        switch (p) {
          case 0x3f: Serial.print("0"); break;
          case 0x6: Serial.print("1"); break;
          case 0x5b: Serial.print("2"); break;
          case 0x4f: Serial.print("3"); break;
          case 0x66: Serial.print("4"); break;
          case 0x6d: Serial.print("S"); break;
          case 0x7d: Serial.print("6"); break;
          case 0x7: Serial.print("7"); break;
          case 0x7f: Serial.print("8"); break;
          case 0x6f: Serial.print("9"); break;
          case 0x39: Serial.print("C"); break;
          case 0x38: Serial.print("L"); break;
          case 0x8: Serial.print("_"); break;
          case 0x79: Serial.print("E"); break;
          case 0x54: Serial.print("n"); break;
          case 0x71: Serial.print("F"); break;
          case 0x76: Serial.print("H"); break;
          case 0x5c: Serial.print("o"); break;
          case 0x77: Serial.print("A"); break;
          case 0x7c: Serial.print("b"); break;
          case 0x5e: Serial.print("d"); break;
          case 0x50: Serial.print("r"); break;
          case 0x30: Serial.print("I"); break;
          case 0x73: Serial.print("P"); break;
          case 0x78: Serial.print("t"); break;
          case 0x40: Serial.print("-"); break;
          case 0x3e: Serial.print("u"); break;
          case 0x2A: Serial.print("*"); break;
          default: printHex(p, 2); break;
        }
        
        if (mosiBuf[i] & 0x80)
          Serial.print(". ");
        else
          Serial.print(" ");
          
        if (crc8Stat)
          prevAlphaDisp[i - 2] = mosiBuf[i];
      }
      
      if (!crc8Stat)
        Serial.println(" [crc8 mismatch]");
      else
        Serial.println();

      #ifdef HAS_TM1637_DISPLAY
        if (crc8Stat) {
          for (int i = 2; i <= 4; i++) {
            TM_data[i - 2] = mosiBuf[i];
          }
          display.setSegments(TM_data);
        }
      #endif
    }
}

void printButtonByteToSerial() {
  if (millis() > lastPrintMillis + delayMillis) {
    if (prevPrintedByte != returnData[selectedButtonByte]) {
      PRINTBIN(returnData[selectedButtonByte]);
      Serial.print(" ");
      printHex(returnData[selectedButtonByte], 2);
      Serial.println();
    }
    prevPrintedByte = returnData[selectedButtonByte];
    lastPrintMillis = millis();
  }
}

void printmosibuf() {
  Serial.print("MOSI:");
  for (int i = 0; i < dataLength; i++) {
    printHex(mosiBuf[i], 2);
    Serial.print(" ");
  }
  Serial.println();
}

void printmisobuf() {
  Serial.print("MISO:");
  for (int i = 0; i < dataLength; i++) {
    printHex(returnData[i], 2);
    Serial.print(" ");
  }
  Serial.println();
}

void calcOutgoingCrc() {
  returnData[dataLength - 1] = crc8(returnData, dataLength - 1);
}

bool checkIncomingCrc() {
  uint8_t crc = crc8(mosiBuf, dataLength - 1);
  
  if (crc != mosiBuf[dataLength - 1]) {
    #ifdef DISPLAY_CRC8_MISMATCH_ON_SERIAL
      Serial.println("_____________incoming data crc8 mismatch!________");
      printmosibuf();
    #endif
    #ifdef DISPLAY_CRC8_MISMATCH_ON_ALPHANUMERIC
      display.setSegments(TM_crc);
    #endif
    return false;
  } else {
    #ifdef DISPLAY_CRC8_MATCH_ON_SERIAL
      Serial.println("crc8 match!");
    #endif
    return true;
  }
}

/*
 * CONFIGURAZIONE HARDWARE:
 * 
 * SHIFTER (Hall Sensors):
 * - Shifter Sinistro: A0 (Hall sensor 01) -> Paddle sinistro (bit 12)
 * - Shifter Destro: A1 (Hall sensor 02) -> Paddle destro (bit 9)
 * 
 * FRIZIONI (Hall Sensors 0-100%):
 * - Frizione Sinistra: A2 -> Valore analogico 0-100%
 * - Frizione Destra: A3 -> Valore analogico 0-100%
 * 
 * MATRICE BOTTONI 2x2:
 * - Righe: Pin 5, 6
 * - Colonne: Pin 7, 8
 * - Mapping:
 *   [0][0] -> Bit 1
 *   [0][1] -> Bit 2
 *   [1][0] -> Bit 3
 *   [1][1] -> Bit 4
 * 
 * SPI:
 * - CS: Pin 2 e 10
 * - MOSI: Pin 11
 * - MISO: Pin 12
 * - SCK: Pin 13
 */
