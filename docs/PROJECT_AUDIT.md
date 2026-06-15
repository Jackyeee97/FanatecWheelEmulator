# Audit progetto CustomFanatecWheelEmulator

## 1. Panoramica del progetto

Il repository contiene sketch Arduino per emulare un volante Fanatec custom basato su Arduino Nano/ATmega328P. L'obiettivo dichiarato è replicare il protocollo di un volante ClubSport Porsche 918 RSR, comunicando con la base Fanatec via SPI e inviando stati di pulsanti/paddle dentro un pacchetto MISO da 33 byte con CRC8.

Lo stato attuale del progetto è coerente con un prototipo hardware/software:

- la cartella `code/test/` contiene sketch semplici per provare singoli componenti;
- `code/final/final.ino` integra protocollo Fanatec/SPI, matrice pulsanti, paddle Hall e lettura frizioni Hall;
- il `README.md` avvisa che solo il codice nella cartella `test/` è stato testato e verificato, mentre il resto è in sviluppo;
- non sono presenti file di progetto Arduino CLI, PlatformIO, test automatici o una distinta dipendenze formale.

## 2. Struttura del repository

| Percorso | Ruolo | Note audit |
| --- | --- | --- |
| `README.md` | Documentazione principale | Descrive hardware, pin, features, debug seriale e avvertenza sullo stato sperimentale del codice integrato. La sezione struttura cita cartelle non presenti nel repository attuale, come `arduino/` e `codice_completo/`. |
| `code/final/final.ino` | Sketch integrato principale | Contiene la logica Fanatec/SPI, CRC8, matrice 2x2, letture Hall per paddle e frizioni, debug seriale e supporto opzionale TM1637. È il file centrale da proteggere prima di refactor. |
| `code/test/hall_sensor_0_1.ino` | Test Hall digitale 0/1 | Legge A0, applica una soglia e stampa lo stato. Utile per tarare paddle o sensori con comportamento on/off. |
| `code/test/hall_sensor_0_100.ino` | Test Hall analogico percentuale | Legge A0, limita tra min/max calibrabili e converte a 0-100%. Utile per frizioni analogiche. |
| `code/test/matrix_button.ino` | Test matrice pulsanti 2x2 | Scansiona righe D5/D6 e colonne D7/D8 con pull-up interni. Utile per validare cablaggio pulsanti. |
| `pictures/*.jpg` | Foto hardware | Documentano componenti/meccanica/cablaggio, ma non sono usate dal codice. |

## 3. Architettura attuale

### 3.1 Flusso generale dello sketch integrato

`code/final/final.ino` usa una struttura monolitica:

1. definizioni di pin, feature flag e buffer globali;
2. tabella CRC8 in `PROGMEM`;
3. `returnData[33]`, cioè il pacchetto inviato alla base Fanatec;
4. `setup()` per configurare pin, seriale, interrupt SPI e feature opzionali;
5. interrupt `cableselect()` su CS e ISR `SPI_STC_vect` per lo scambio SPI;
6. `loop()` che legge input locali, ricalcola CRC, controlla il CRC in ingresso e aggiorna debug/display.

Questa architettura è semplice da seguire ma poco modulare: protocollo Fanatec, mapping input, debug seriale e hardware specifico sono nello stesso file.

### 3.2 Comunicazione con base Fanatec

La comunicazione è implementata come periferica SPI lato Arduino:

- `MISO` è configurato come output;
- `MOSI`, `SCK`, `CS_ISR` e `SS` sono input;
- `CS_ISR` è sul pin D2 e viene usato con `attachInterrupt(..., RISING)`;
- lo slave SPI viene abilitato con `SPCR |= _BV(SPE)`;
- l'interrupt SPI viene abilitato con `SPCR |= _BV(SPIE)`;
- viene impostato `CPHA`, quindi modalità SPI compatibile con Mode 1 secondo il commento del codice;
- quando arriva CS, `SPDR` viene precaricato con `returnData[0]` e l'indice ISR viene azzerato;
- a ogni byte ricevuto su MOSI, l'ISR salva il byte in `mosiBuf`, incrementa l'indice e carica in `SPDR` il prossimo byte MISO da `returnData`.

Il pacchetto emulato è lungo 33 byte (`dataLength = 33`). `returnData[0]` è `0xA5`, `returnData[1]` viene impostato a `0x03` per ClubSport Porsche 918 RSR, e l'ultimo byte è il CRC8 calcolato sui primi 32 byte.

### 3.3 CRC8

Il CRC usa una lookup table da 256 byte in `PROGMEM`, inizializza il CRC a `0xff` e aggiorna con `pgm_read_byte_near(_crc8_table + (*buf ^ crc))`.

- `calcOutgoingCrc()` aggiorna sempre `returnData[32]`.
- `checkIncomingCrc()` calcola il CRC su `mosiBuf[0..31]` e lo confronta con `mosiBuf[32]`.

Questa parte sembra derivare dal progetto Fanatec barebone citato nel README ed è una delle aree da non toccare finché non si hanno test hardware ripetibili.

### 3.4 Gestione pulsanti

La matrice pulsanti integrata è 2x2:

- righe: D5, D6 come output normalmente HIGH;
- colonne: D7, D8 come `INPUT_PULLUP`;
- scansione: una riga alla volta viene portata LOW, si leggono le colonne invertendo la logica;
- il mapping attuale è:
  - `[0][0] -> bit 1`
  - `[0][1] -> bit 2`
  - `[1][0] -> bit 3`
  - `[1][1] -> bit 4`

Quando cambia lo stato di un pulsante, `buttonBitChange()` modifica i bit dentro `returnData`.

Rischi osservati:

- non c'è debounce software;
- non ci sono diodi menzionati per prevenire ghosting se la matrice crescerà;
- le stampe Serial al cambio stato possono introdurre jitter nel loop, anche se non bloccano direttamente l'ISR SPI.

### 3.5 Paddle shifter

I paddle sono trattati come due ingressi analogici Hall convertiti in stato 0/1 tramite soglia:

- A0: shifter/paddle sinistro;
- A1: shifter/paddle destro;
- soglia: `HALL_THRESHOLD = 512`;
- paddle sinistro mappato su bit Fanatec 12;
- paddle destro mappato su bit Fanatec 9.

Rischi osservati:

- soglia fissa, non calibrata;
- nessuna isteresi, quindi vicino alla soglia può generare oscillazioni;
- nessun filtro temporale/debounce analogico.

### 3.6 Frizioni analogiche

Le frizioni sono lette come analogiche:

- A2: frizione sinistra;
- A3: frizione destra;
- valore convertito con `map(analogRead(...), 0, 1023, 0, 100)`;
- stampa seriale ogni 500 ms;
- il codice contiene solo commenti placeholder per una futura mappatura dentro `returnData`.

Conclusione: le frizioni sono lette e mostrate in debug, ma non risultano ancora integrate nel protocollo Fanatec. Questa è una parte incompleta/sperimentale.

### 3.7 Display esistente

Esistono due concetti di display:

1. **Display alfanumerico della base/volante Fanatec**: i byte `mosiBuf[2..4]` sono interpretati come segmenti e stampati su Serial. Questa sembra essere decodifica del dato ricevuto dalla base.
2. **Display fisico opzionale TM1637**: se si decommenta `HAS_TM1637_DISPLAY`, viene usata la libreria `TM1637Display`, con `CLK` su D0 e `DIO` su D1.

Il display TM1637 non è abilitato di default. Inoltre D0/D1 sono i pin della seriale hardware Arduino, quindi abilitarlo può entrare in conflitto con debug/upload seriale.

Non è presente alcuna integrazione Nextion/TJC.

## 4. Tabella pin usati

| Funzione | Pin Arduino | Direzione | Stato nel codice | Note |
| --- | --- | --- | --- | --- |
| SPI CS interrupt | D2 / `CS_ISR` | Input | Attivo | Commento: collegare CS Fanatec a D2 e D10 insieme. D2 serve per interrupt esterno. |
| SPI SS | D10 / `SS` | Input | Attivo | Usato come SS hardware ATmega328P. README indica D2 e D10 connessi insieme. |
| SPI MOSI | D11 / `MOSI` | Input | Attivo | Riceve dati dalla base. |
| SPI MISO | D12 / `MISO` | Output | Attivo | Invia `returnData` alla base. |
| SPI SCK | D13 / `SCK` | Input | Attivo | Clock SPI dalla base. |
| Matrice riga 0 | D5 | Output | Attivo | Riga normalmente HIGH, LOW durante scansione. |
| Matrice riga 1 | D6 | Output | Attivo | Riga normalmente HIGH, LOW durante scansione. |
| Matrice colonna 0 | D7 | Input pull-up | Attivo | LOW = pulsante premuto. |
| Matrice colonna 1 | D8 | Input pull-up | Attivo | LOW = pulsante premuto. |
| Paddle sinistro Hall | A0 | Input analogico | Attivo | Soglia 512, mappato a bit 12. |
| Paddle destro Hall | A1 | Input analogico | Attivo | Soglia 512, mappato a bit 9. |
| Frizione sinistra Hall | A2 | Input analogico | Letta ma non inviata | Convertita 0-100%, solo debug. |
| Frizione destra Hall | A3 | Input analogico | Letta ma non inviata | Convertita 0-100%, solo debug. |
| TM1637 CLK | D0 | Output libreria | Opzionale/disabilitato | Confligge potenzialmente con Serial RX/TX area. |
| TM1637 DIO | D1 | I/O libreria | Opzionale/disabilitato | Confligge potenzialmente con Serial RX/TX area. |
| Serial Monitor | D0/D1 USB-seriale | I/O | Attivo | `Serial.begin(250000)` nello sketch finale; test sketch a 115200. |

## 5. Librerie e toolchain necessari

### Librerie codice

- Core Arduino AVR: necessario per `pins_arduino.h`, `analogRead`, `pinMode`, `Serial`, registri SPI e ISR AVR.
- `<avr/pgmspace.h>`: usato per la tabella CRC in flash.
- `TM1637Display.h`: necessario solo se si abilita `HAS_TM1637_DISPLAY`.

### Board target probabile

- Arduino Nano o Arduino Uno con ATmega328P.
- Il README indica Arduino Nano e compatibilità Nano/Uno.

### Toolchain

Non sono presenti file `platformio.ini`, `arduino-cli.yaml`, `Makefile` o workflow CI. Per compilare serve quindi Arduino IDE oppure Arduino CLI configurata manualmente con core `arduino:avr`.

## 6. Compilabilità osservata

In questo ambiente non è installato `arduino-cli`, quindi non ho potuto eseguire una compilazione reale degli sketch. Ho verificato sintatticamente il codice per quanto possibile tramite lettura.

Possibili punti da verificare appena disponibile Arduino IDE/CLI:

- compilazione di `code/final/final.ino` per `arduino:avr:nano` o `arduino:avr:uno`;
- compilazione con e senza `HAS_TM1637_DISPLAY`;
- presenza della libreria TM1637 se il display viene abilitato;
- correttezza della modalità SPI con la base reale;
- comportamento del pin D10 se collegato insieme a D2 per CS.

Nota: gli sketch in `code/test/` non richiedono librerie esterne oltre al core Arduino.

## 7. Parti stabili vs sperimentali/incomplete

### Sembrano più stabili

- Test isolati in `code/test/`, coerenti con l'avvertenza del README.
- Tabella CRC8 e funzioni CRC, probabilmente derivate dal progetto base già reverse-engineered.
- Struttura base SPI slave con buffer MISO/MOSI da 33 byte.
- Test della matrice 2x2 e test dei sensori Hall come strumenti diagnostici.

### Sembrano sperimentali o incomplete

- `code/final/final.ino` nel suo insieme: il README dichiara che solo `test/` è verificato.
- Frizioni: lette ma non mappate nel pacchetto Fanatec.
- Display TM1637: opzionale, disabilitato e potenzialmente conflittuale con Serial su D0/D1.
- Nextion/TJC: non presente.
- Debounce/filtro/isteresi per pulsanti e Hall: assenti.
- Calibrazione sensori: hardcoded o presente solo negli sketch di test.
- Documentazione struttura repo: parzialmente non allineata alle cartelle effettivamente presenti.

## 8. Rischi tecnici principali

1. **Timing SPI e debug Serial**: il protocollo Fanatec può essere sensibile al timing. Le stampe seriali frequenti nel loop possono causare jitter generale, anche se lo scambio byte avviene in ISR.
2. **Concorrenza tra ISR e loop**: `returnData` viene modificato nel loop mentre l'ISR SPI lo legge. Su AVR le scritture a byte sono atomiche, ma un pacchetto può contenere un mix di stati se cambia durante una transazione.
3. **CS su D2 e D10 collegati insieme**: è una soluzione pratica per avere sia interrupt esterno sia SS hardware, ma va validata elettricamente con la base.
4. **Assenza debounce/isteresi**: pulsanti, paddle e Hall vicino alla soglia possono generare input multipli indesiderati.
5. **Frizioni non integrate**: leggere 0-100% non basta; bisogna sapere quali byte del protocollo supportano assi analogici o se la base/volante emulato li espone.
6. **Uso D0/D1 per TM1637**: conflitto con upload/debug seriale, e possibile problema futuro se si vuole usare una UART per Nextion/TJC.
7. **Scalabilità input**: ATmega328P ha risorse limitate. Un volante con molti pulsanti, encoder, frizioni e display può richiedere espansori I/O, multiplexer o una MCU più capiente.
8. **Mancanza di build riproducibile**: senza Arduino CLI/PlatformIO non c'è controllo automatico della compilazione.

## 9. Cosa serve per aggiungere in futuro un display Nextion/TJC

Per aggiungere un Nextion/TJC senza rompere Fanatec/SPI, conviene preparare prima il progetto:

### Hardware

- Una UART dedicata o una seriale software stabile.
- Evitare D0/D1 se si vuole mantenere debug/upload comodi su Arduino Nano.
- Verificare livelli logici del display e alimentazione 5V/assorbimento.
- Pianificare pin liberi: su Nano, dopo SPI, matrice, Hall e Serial restano poche linee. Potrebbero servire I/O expander o una MCU alternativa.

### Software

- Un modulo display separato, disattivabile con feature flag.
- Una coda/stato display aggiornata a bassa frequenza, mai dentro ISR SPI.
- Aggiornamenti non bloccanti: evitare `delay()` e invii seriali lunghi durante momenti critici.
- Protocollo chiaro: Nextion/TJC richiede comandi seriali terminati da `0xFF 0xFF 0xFF`.
- Mappatura dati: decidere cosa mostrare, per esempio marcia, speed, flag, bite point frizione, stato connessione o debug.

### Prima di implementarlo

1. Rendere riproducibile la compilazione.
2. Separare configurazione pin e mapping input.
3. Ridurre stampe Serial nel loop principale o renderle opzionali.
4. Validare il timing SPI con oscilloscopio/logic analyzer se possibile.
5. Decidere se restare su Arduino Nano o passare a MCU con più UART/RAM/flash.

## 10. Consigli per modularizzare senza refactor pesanti

Roadmap di modularizzazione consigliata, mantenendo invariata la logica Fanatec/SPI all'inizio:

1. **Aggiungere documentazione e configurazione build**: mantenere lo sketch invariato, ma aggiungere istruzioni Arduino CLI/PlatformIO.
2. **Estrarre solo costanti/configurazione**: pin, soglie e mapping in una sezione chiara o in `config.h`.
3. **Separare input**: funzioni o file per matrice, Hall paddle e frizioni, senza cambiare `buttonBitChange()`.
4. **Aggiungere debounce/isteresi in modo opt-in**: prima testare in sketch isolati, poi portare nello sketch finale.
5. **Creare un'interfaccia display astratta**: prima nessun display o TM1637, poi Nextion/TJC come modulo separato.
6. **Isolare protocollo Fanatec**: solo dopo test hardware, spostare CRC/SPI/returnData in modulo dedicato.

## 11. Roadmap consigliata a step piccoli

### Step 1 — Baseline documentata

- Completare audit e allineare README alla struttura reale.
- Aggiungere istruzioni di compilazione con Arduino IDE/CLI.
- Non toccare protocollo Fanatec/SPI.

### Step 2 — Build riproducibile

- Aggiungere `arduino-cli` instructions o `platformio.ini`.
- Verificare build di tutti gli sketch di test e dello sketch finale.
- Documentare librerie opzionali.

### Step 3 — Calibrazione input

- Definire valori min/max per Hall frizioni come nello sketch `hall_sensor_0_100.ino`.
- Aggiungere isteresi ai paddle Hall, inizialmente in uno sketch di test.
- Aggiungere debounce alla matrice, inizialmente in uno sketch di test.

### Step 4 — Validazione hardware integrata

- Testare SPI con base Fanatec e solo pacchetto base.
- Testare un input alla volta: pulsante, paddle sinistro, paddle destro.
- Verificare che il CRC uscente sia sempre corretto.

### Step 5 — Frizioni

- Capire se il profilo Fanatec emulato espone assi analogici per frizioni.
- Solo dopo, mappare A2/A3 in byte corretti di `returnData`.
- Documentare range, calibrazione e comportamento in gioco.

### Step 6 — Display Nextion/TJC

- Scegliere pin/UART e alimentazione.
- Implementare un test stand-alone Nextion/TJC.
- Integrare come modulo non bloccante e disattivabile.

### Step 7 — PCB e progetto meccanico

- Congelare pinout validato.
- Disegnare schema elettrico e PCB.
- Prevedere connettori per pulsanti, encoder, paddle, frizioni e display.

## 12. Prime modifiche consigliate

Le prime modifiche che consiglierei, in ordine, sono:

1. aggiungere una procedura di compilazione riproducibile;
2. aggiornare il README per riflettere la struttura reale del repository;
3. creare una sezione `config` per pin, soglie e mapping, senza cambiare SPI/Fanatec;
4. aggiungere test separati per debounce matrice e isteresi Hall;
5. solo dopo test hardware, integrare calibrazione frizioni e poi valutare Nextion/TJC.

La regola principale è: prima rendere misurabile e compilabile il progetto, poi fare piccoli cambiamenti sugli input, e lasciare intatto il cuore Fanatec/SPI finché non esiste una baseline testata con la base reale.
