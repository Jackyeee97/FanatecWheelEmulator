# Guida build progetto

Questa guida spiega come compilare il firmware del progetto CustomFanatecWheelEmulator senza modificare la logica Fanatec/SPI.

## Board consigliata

La board consigliata è:

- **Arduino Nano con ATmega328P**.

Note pratiche:

- molti cloni Arduino Nano usano il bootloader vecchio;
- in Arduino IDE potrebbe essere necessario scegliere **ATmega328P (Old Bootloader)**;
- in PlatformIO la configurazione base usa `board = nanoatmega328`.

## Struttura sorgenti

- `code/final/final.ino`: firmware integrato/prototipo principale.
- `code/test/hall_sensor_0_1.ino`: test Hall con soglia e uscita 0/1.
- `code/test/hall_sensor_0_100.ino`: test Hall/frizione con calibrazione 0-100%.
- `code/test/matrix_button.ino`: test matrice pulsanti 2x2.

Il file `platformio.ini` punta a `code/final` come directory sorgente, così il progetto resta compatibile anche con Arduino IDE: lo sketch `final.ino` può ancora essere aperto direttamente.

## Librerie necessarie

### Sempre necessarie

Per la configurazione attuale servono solo:

- core Arduino AVR;
- supporto AVR standard per `avr/pgmspace.h`.

Queste dipendenze sono incluse quando si installa il core Arduino AVR tramite Arduino IDE o PlatformIO.

### Opzionali

La libreria `TM1637Display` serve solo se viene abilitato `HAS_TM1637_DISPLAY` in `code/final/final.ino`.

Nello stato attuale `HAS_TM1637_DISPLAY` è commentato, quindi la libreria TM1637 non è necessaria per compilare il firmware standard.

## Compilare con Arduino IDE

1. Installa Arduino IDE.
2. Apri `code/final/final.ino`.
3. Seleziona **Tools > Board > Arduino AVR Boards > Arduino Nano**.
4. Seleziona il processore corretto:
   - prova **ATmega328P** per board recenti;
   - prova **ATmega328P (Old Bootloader)** per molti cloni Nano.
5. Seleziona la porta seriale corretta.
6. Lascia `HAS_TM1637_DISPLAY` disabilitato se non hai installato la libreria TM1637.
7. Esegui **Sketch > Verify/Compile**.
8. Se la compilazione passa e la board è collegata, esegui **Upload**.

## Compilare con PlatformIO

Installa PlatformIO, poi dalla root del repository esegui:

```bash
pio run
```

In alternativa:

```bash
platformio run
```

La configurazione usa:

```ini
[platformio]
default_envs = nanoatmega328
src_dir = code/final

[env:nanoatmega328]
platform = atmelavr
board = nanoatmega328
framework = arduino
monitor_speed = 250000
```

Per caricare su Arduino Nano:

```bash
pio run --target upload
```

Per aprire il monitor seriale dello sketch integrato:

```bash
pio device monitor --baud 250000
```

## Compilare gli sketch di test

Gli sketch in `code/test/` sono pensati per essere aperti e caricati singolarmente da Arduino IDE.

Per evitare confusione:

- apri un solo file `.ino` di test alla volta;
- usa il Serial Monitor a **115200 baud** per gli sketch di test;
- usa il Serial Monitor a **250000 baud** per `code/final/final.ino`.

## Possibili errori e soluzioni

### `arduino-cli: command not found`, `pio: command not found` o `platformio: command not found`

Il tool di build non è installato o non è nel `PATH`.

Soluzioni:

- installare Arduino IDE per compilare manualmente;
- installare PlatformIO e riaprire il terminale;
- verificare il `PATH` del terminale.

### Errore sulla board Nano o upload che non parte

Possibili cause:

- bootloader diverso da quello selezionato;
- porta seriale errata;
- driver USB-seriale mancante, ad esempio CH340 su molti cloni;
- cavo USB solo alimentazione e non dati.

Soluzioni:

- provare **ATmega328P** e poi **ATmega328P (Old Bootloader)**;
- cambiare porta seriale;
- installare driver USB-seriale appropriato;
- provare un altro cavo USB.

### Errore `TM1637Display.h: No such file or directory`

Succede se `HAS_TM1637_DISPLAY` viene abilitato senza installare la libreria TM1637.

Soluzioni:

- lasciare `HAS_TM1637_DISPLAY` commentato;
- oppure installare una libreria compatibile, per esempio `TM1637Display`, e aggiungerla alla configurazione PlatformIO con `lib_deps`.

### Problemi con Serial Monitor

`code/final/final.ino` usa **250000 baud**. Gli sketch di test usano **115200 baud**.

Se il testo appare corrotto, controlla il baud rate del monitor seriale.

## Note su TM1637 opzionale

Il supporto TM1637 è presente ma disabilitato di default.

Prima di abilitarlo considera che:

- i pin configurati sono D0 e D1;
- D0/D1 sono anche i pin della seriale hardware Arduino;
- usare D0/D1 per un display può rendere più scomodo upload e debug seriale;
- per un progetto futuro con Nextion/TJC conviene pianificare attentamente l'uso delle seriali e dei pin disponibili.

## Note su Nextion/TJC

Nextion/TJC non è implementato in questa fase.

Prima di aggiungerlo è consigliato:

1. validare la build standard;
2. validare il comportamento Fanatec/SPI con la base reale;
3. ridurre o rendere opzionali le stampe seriali di debug;
4. decidere se Arduino Nano ha abbastanza pin, RAM, flash e seriali per il progetto finale.
