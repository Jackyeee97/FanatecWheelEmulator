# Riferimento upstream StuyoP/Fanatec-Wheel-Barebone-Emulator

## Scopo del documento

Questo documento confronta il fork/progetto `CustomFanatecWheelEmulator` con il repository storico upstream `StuyoP/Fanatec-Wheel-Barebone-Emulator`, usato come riferimento tecnico per la comunicazione Fanatec e per esempi di volanti custom.

In questo step non è stato copiato codice, non è stato implementato Nextion/TJC e non è stato modificato il firmware. L'obiettivo è solo documentare le differenze, i rischi e le parti utili da studiare prima di fare modifiche future.

## Perché il repository StuyoP è importante

Il repository StuyoP è importante perché raccoglie una versione più matura e orientata a progetti reali del concetto di emulatore Fanatec basato su ATmega328P. Dal README upstream emergono alcuni punti chiave:

- dichiara l'obiettivo di creare volanti DIY con supporto a pulsanti, display e LED;
- cita esperienze pratiche con più emulatori e periferiche differenti;
- documenta problemi di avvio, alimentazione e safe/protected mode della base;
- confronta Arduino Nano con ATmega328P barebone a 3.3V;
- contiene una cartella `projects/` con sketch completi per volanti diversi;
- dichiara compatibilità positiva con alcune basi Fanatec e incompatibilità con ClubSport DD / DD+.

Per il progetto `CustomFanatecWheelEmulator` è quindi una fonte utile soprattutto per capire i vincoli reali del protocollo, del timing e dell'hardware, non solo per vedere esempi di codice.

## Fonti analizzate

Sono stati consultati:

- repository GitHub: https://github.com/StuyoP/Fanatec-Wheel-Barebone-Emulator
- README raw: https://raw.githubusercontent.com/StuyoP/Fanatec-Wheel-Barebone-Emulator/main/README.md
- cartella `projects/`: https://github.com/StuyoP/Fanatec-Wheel-Barebone-Emulator/tree/main/projects
- esempi `4Button_Wheel.ino`, `FordPuma_Wheel.ino` e `RSClio_Rally4_Wheel.ino`;
- issue pubbliche relative a CRC e connettore/ATmega328P.

Nota: il clone Git diretto non era disponibile dall'ambiente corrente per errore di rete/proxy, quindi l'analisi è stata fatta tramite pagine GitHub e raw file pubblici.

## Confronto tecnico sintetico

| Area | StuyoP/Fanatec-Wheel-Barebone-Emulator | CustomFanatecWheelEmulator | Implicazione pratica |
| --- | --- | --- | --- |
| Scopo | Emulatore barebone per più volanti DIY con pulsanti, display e LED. | Fork/prototipo per volante DIY con Hall, matrice pulsanti, paddle, frizioni e futuro display. | StuyoP è più utile come archivio di pattern hardware/progetti; il fork è più mirato al tuo volante. |
| MCU | Preferenza documentata per ATmega328P barebone a 3.3V. | Arduino Nano/ATmega328P con boost 3.3V -> 5V. | Il fork è più semplice da sviluppare, ma potenzialmente più fragile sul timing di avvio. |
| SPI | Stessa famiglia di approccio: base Fanatec come master, microcontrollore come slave SPI. | Implementazione SPI slave in `code/final/final.ino`. | Conviene non toccare SPI finché non c'è una baseline misurata. |
| CRC8 | Usa tabella CRC8, pacchetto da 33 byte e controllo CRC ingresso/uscita. | Usa tabella CRC8 molto simile, `dataLength = 33`, `returnData[32]` come CRC. | Parte da trattare come compatibilità critica. |
| Startup | Documenta safe/protected mode se la base non riceve risposta SPI abbastanza presto. | README/build docs citano Arduino Nano, ma non c'è ancora una strategia documentata di rimozione bootloader. | Da validare prima di progettare PCB finale. |
| Alimentazione | Sottolinea separazione 3.3V/5V e sequenza di power-up della base. | Usa boost 3.3V -> 5V per alimentare Arduino Nano. | Aggiungere display aumenta rischio su corrente e stabilità. |
| Pulsanti | Esempi con pulsanti diretti, keypad matrix, analog D-pad/switch. | Matrice 2x2 e mapping semplice su bit Fanatec. | Le tecniche StuyoP sono utili per espandere input, ma vanno integrate gradualmente. |
| Display/LED | Esempi con TM1637, 7-segment, aRGB LED. | TM1637 opzionale disabilitato; Nextion/TJC assente. | Studiare pattern non bloccanti prima di aggiungere display complessi. |
| Progetti esempio | `4Button_Wheel`, `FordPuma_Wheel`, `Funky+3x3Keypad+Paddles`, `GTPlate_LEDs_Joy`, `RSClio_Rally4_Wheel`. | Test separati e un prototipo integrato. | Gli esempi upstream mostrano configurazioni reali ma non sono drop-in. |
| Compatibilità basi | Dichiara non compatibilità con ClubSport DD/DD+ e funzionamento con basi fino a CSW/CSL DD/DD1/DD2. | Compatibilità non ancora validata e documentata su hardware reale. | Non assumere compatibilità con basi moderne senza test. |

## Protocollo Fanatec/SPI

Entrambi i progetti usano lo stesso principio generale:

1. la base Fanatec genera il clock SPI;
2. il microcontrollore lato volante risponde come slave;
3. il pacchetto MISO contiene identificativo volante, stati pulsanti e CRC;
4. il pacchetto MOSI dalla base può contenere dati display/alfanumerici e un CRC da verificare;
5. CS/SS e il precaricamento del primo byte sono critici per non perdere il primo byte della transazione.

Nel fork attuale questa logica è concentrata in `code/final/final.ino` e non è stata modificata in questo step. La lezione principale da StuyoP è che il protocollo non va visto solo come formato dati, ma anche come vincolo temporale: l'emulatore deve essere pronto molto presto e rispondere con latenza bassa.

## Gestione CRC8

StuyoP usa una tabella CRC8 in flash (`PROGMEM`) e calcola il CRC del pacchetto uscente, oltre a validare quello in ingresso. Il fork usa la stessa impostazione concettuale:

- pacchetto da 33 byte;
- CRC calcolato sui primi 32 byte;
- ultimo byte come CRC;
- debug opzionale in caso di match/mismatch;
- interpretazione display solo quando il pacchetto in ingresso è valido.

Questa parte sembra una base comune e non dovrebbe essere riscritta senza strumenti di verifica, per esempio logic analyzer, test CRC noti e test con base reale.

## Startup timing, bootloader e safe mode

Il punto più importante emerso dal riferimento StuyoP riguarda il tempo di avvio. Il README upstream spiega che alimentare Arduino Nano tramite boost dalla 3.3V della base può non bastare: se il Nano impiega troppo tempo ad avviarsi, la base può interpretare il volante come incompatibile e andare in safe/protected mode.

StuyoP indica come mitigazioni:

- rimuovere il bootloader Arduino Nano per ridurre il tempo di boot;
- usare ATmega328P barebone alimentato nativamente a 3.3V;
- tenere il codice snello;
- ridurre periferiche e debug che possono interferire con timing e reattività.

Per il fork attuale questa è una nota critica: PlatformIO/Arduino IDE aiutano a compilare, ma non risolvono automaticamente il problema del bootloader. Se la base reale mostra safe mode all'accensione, il primo debug deve riguardare sequenza alimentazione/boot, non mapping pulsanti o display.

## Alimentazione 3.3V / 5V

StuyoP documenta che la base Fanatec gestisce linee/forniture 3.3V e 5V con sequenza non simultanea: la logica 3.3V diventa disponibile prima della 5V. Questo spiega perché alimentare il microcontrollore dalla 5V della base può essere troppo tardi.

Il fork attuale documenta un boost converter 3.3V -> 5V per Arduino Nano. Questa scelta è pratica ma va verificata con misure reali:

- tempo di salita del boost;
- stabilità sotto carico;
- assorbimento di Arduino + Hall + eventuali LED/display;
- comportamento quando la base accende e spegne le linee;
- margine prima della prima richiesta SPI della base.

Per un futuro display Nextion/TJC, il rischio aumenta: un display seriale può assorbire più corrente di un semplice TM1637 e può creare drop di tensione o ritardi di avvio.

## Arduino Nano vs ATmega328P barebone

StuyoP preferisce ATmega328P barebone a 3.3V per tre motivi principali:

1. footprint più piccolo;
2. alimentazione nativa a 3.3V senza level shifting sulla logica;
3. avvio più controllabile rispetto a un Nano completo con bootloader.

Il fork attuale usa Arduino Nano, che è più comodo per sviluppo, upload USB e prototipazione. Per un progetto personale con parti stampate 3D e firmware ancora in evoluzione, il Nano è una scelta valida nella fase iniziale. Però, per una versione finale da montare dentro un volante, va valutato se passare a:

- ATmega328P barebone;
- Nano senza bootloader e programmato via ISP;
- una MCU più veloce e con più UART se Nextion/TJC diventa requisito forte.

La scelta non va fatta ora: prima serve verificare se il Nano attuale è stabile con la tua base.

## Gestione pulsanti

StuyoP mostra più strategie:

- pochi pulsanti diretti nel progetto `4Button_Wheel`;
- keypad/matrice per risparmiare pin;
- analog D-pad e analog switch basati su letture ADC;
- mapping personalizzati per ogni volante.

Il fork attuale usa una matrice 2x2 semplice, senza debounce software e con mapping diretto su bit Fanatec. Le idee upstream sono utili per espandere il numero di input, ma non vanno copiate alla cieca perché:

- ogni volante upstream ha mapping specifici;
- alcune configurazioni usano librerie esterne;
- l'uso di D0/D1 o pin analogici può confliggere con debug, display o sensori Hall;
- più input aumentano il carico nel loop e possono peggiorare timing/debug.

Consiglio: prima validare la matrice 2x2, poi aggiungere debounce/isteresi, poi espandere a una matrice più grande o a expander I/O.

## Display e LED

StuyoP include esempi con display 7-segment/TM1637 e LED aRGB. In particolare i progetti più complessi mostrano che è possibile avere un volante con molti pulsanti, display e LED, ma anche che il codice diventa molto specifico per l'hardware.

Il fork attuale ha TM1637 opzionale disabilitato e nessun Nextion/TJC. Questa è una scelta prudente: un display Nextion/TJC richiede UART e aggiornamenti seriali, che non devono bloccare lo SPI Fanatec.

Per un futuro Nextion/TJC:

- evitare D0/D1 su Arduino Nano se si vuole mantenere Serial per debug/upload;
- non aggiornare il display dentro ISR o durante sezioni sensibili;
- limitare frequenza e dimensione dei messaggi seriali;
- creare un modulo display disattivabile;
- valutare MCU con più UART hardware;
- misurare assorbimento e stabilità alimentazione prima di cablare il display definitivo.

## Esempi nella cartella projects upstream

La cartella `projects/` upstream contiene almeno questi sketch:

- `4Button_Wheel.ino`: esempio semplice con quattro pulsanti, utile come riferimento minimale;
- `FordPuma_Wheel.ino`: esempio complesso con keypad, display TM1637, LED aRGB e più ingressi analogici;
- `Funky+3x3Keypad+Paddles.ino`: esempio orientato a keypad/funky switch/paddle;
- `GTPlate_LEDs_Joy.ino`: esempio con LED e joystick;
- `RSClio_Rally4_Wheel.ino`: esempio volante rally con button pods e supporto display.

Questi esempi sono utili come catalogo di soluzioni, non come codice da incollare. Ogni progetto ha assunzioni su cablaggio, pin, librerie e mapping dei bit.

## Compatibilità dichiarata con basi Fanatec

Il README StuyoP dichiara esplicitamente:

- non compatibilità con le nuove ClubSport DD e DD+;
- funzionamento buono con basi fino a CSWB2/2.5, CSL DD e DD1/DD2.

Questa informazione va trattata come esperienza dell'autore, non come garanzia universale. Firmware della base, revisione hardware, cablaggio, boot timing e microcontrollore possono cambiare il risultato.

Per il fork CustomFanatecWheelEmulator, la compatibilità deve rimanere “non verificata” finché non viene testata con la tua base specifica.

## Rischi legati a ClubSport DD / DD+

Il rischio principale è che ClubSport DD/DD+ richiedano timing più severo o un comportamento protocollo non identico a quello supportato dagli emulatori ATmega328P storici. StuyoP ipotizza che Arduino/ATmega non sia abbastanza veloce per queste basi.

Rischi concreti:

- safe/protected mode all'avvio;
- CRC mismatch frequenti;
- primo byte SPI perso o risposta tardiva;
- base che non abilita force feedback;
- input intermittenti;
- necessità di MCU più veloce o diversa gestione ISR.

Se il tuo obiettivo include DD/DD+, non conviene investire subito in PCB definitivo su Nano: prima serve un test minimo con firmware snello e logic analyzer.

## Parti utili per il progetto CustomFanatecWheelEmulator

Da StuyoP conviene studiare:

- note su bootloader e tempo di avvio;
- scelta ATmega328P barebone a 3.3V;
- gestione alimentazione 3.3V/5V;
- esempi di mapping pulsanti;
- uso di keypad matrix per aumentare input;
- esempi TM1637 e LED;
- approccio “un progetto, un mapping” per volanti diversi;
- avvertenza su ClubSport DD/DD+.

## Parti da non copiare alla cieca

Non conviene copiare direttamente:

- pinout dei progetti upstream;
- mapping bit pulsanti non corrispondenti al tuo volante;
- uso di D0/D1 per display o keypad senza valutare debug/upload;
- LED aRGB o display complessi prima di stabilizzare SPI;
- librerie esterne senza misurare impatto su timing;
- ipotesi di compatibilità con basi diverse dalla tua;
- codice di progetto specifico di un volante senza separare configurazione e hardware.

## Differenze principali rispetto al fork

1. **Maturità hardware**: StuyoP documenta più esperienze reali; il fork è ancora baseline/prototipo.
2. **Target MCU**: StuyoP spinge verso ATmega328P barebone; il fork usa Arduino Nano.
3. **Input**: StuyoP mostra molti input e varianti; il fork è limitato a matrice 2x2, paddle Hall e frizioni lette.
4. **Frizioni**: il fork ha A2/A3 per frizioni analogiche non mappate; StuyoP si concentra più su pulsanti/switch/display/LED.
5. **Display**: StuyoP usa TM1637 in esempi reali; il fork lo lascia opzionale e disabilitato.
6. **Nextion/TJC**: assente in entrambi; nel fork è un obiettivo futuro.
7. **Build**: il fork ora ha `platformio.ini` e documentazione build; StuyoP sembra più sketch-based.
8. **Rischio DD/DD+**: StuyoP lo esplicita chiaramente; il fork deve riportarlo come rischio da testare.

## Raccomandazioni per futuro volante custom con Nextion/TJC

Per il tuo volante custom con parti stampate 3D, pulsanti/encoder/paddle/frizioni e futuro Nextion/TJC:

1. **Non aggiungere Nextion/TJC finché SPI non è stabile** con la base reale.
2. **Misura il boot timing**: tempo tra alimentazione e prima risposta SPI valida.
3. **Misura alimentazione**: tensione 3.3V, 5V boost, ripple e corrente durante avvio.
4. **Mantieni Serial debug libero** in prototipo, quindi evita D0/D1 per display.
5. **Valuta una MCU con più UART** se il display Nextion/TJC diventa centrale.
6. **Tieni il modulo display disattivabile** a compile-time.
7. **Aggiorna display a bassa frequenza** e mai in ISR.
8. **Separa mapping input da protocollo** solo dopo avere test hardware.
9. **Non progettare subito PCB definitivo** finché boot, SPI e alimentazione non sono validati.

## Roadmap consigliata dopo questo confronto

### Step 1 — Baseline SPI minima

- Compilare firmware attuale con PlatformIO/Arduino IDE.
- Testare con base reale senza aggiungere display o periferiche extra.
- Loggare eventuali safe mode o CRC mismatch.

### Step 2 — Misure hardware

- Misurare 3.3V e 5V all'avvio.
- Misurare tempo di boot del Nano.
- Verificare CS, SCK, MOSI, MISO con logic analyzer.

### Step 3 — Decisione su bootloader/MCU

- Se il Nano è troppo lento, provare upload via ISP senza bootloader.
- Valutare ATmega328P barebone a 3.3V.
- Se serve Nextion/TJC e molti input, valutare MCU più moderna con più UART e più margine CPU.

### Step 4 — Input robusti

- Aggiungere debounce alla matrice in modo testabile.
- Aggiungere isteresi ai paddle Hall.
- Calibrare frizioni A2/A3, ancora senza mapparle nel protocollo finché non è chiaro il byte corretto.

### Step 5 — Espansione input

- Valutare matrice più grande, keypad library o expander I/O.
- Definire un mapping fisso per il tuo volante.
- Documentare pinout finale prima del PCB.

### Step 6 — Display

- Prima test stand-alone Nextion/TJC.
- Poi integrazione non bloccante e disattivabile.
- Evitare D0/D1 su Nano se serve Serial.
- Verificare alimentazione sotto carico con display acceso.

### Step 7 — PCB/meccanica

- Congelare pinout e connettori.
- Disegnare schema elettrico.
- Prevedere test point per SPI, 3.3V, 5V e GND.
- Solo dopo realizzare PCB e integrazione meccanica nel volante stampato in 3D.

## Conclusione

Il repository StuyoP è un riferimento tecnico molto utile, soprattutto per timing di avvio, alimentazione e varianti hardware reali. Tuttavia non va trattato come sorgente da copiare direttamente: ogni volante ha mapping, pinout, periferiche e vincoli di base diversi.

Per `CustomFanatecWheelEmulator` la priorità resta: mantenere intatta la logica Fanatec/SPI, ottenere una build riproducibile, validare il comportamento con la base reale e solo dopo procedere con input più complessi, frizioni mappate e display Nextion/TJC.
