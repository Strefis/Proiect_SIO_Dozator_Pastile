# Dozator inteligent de pastile cu autentificare prin amprentă

Proiect pentru laboratorul de SIO-EP.

Membri: Dușa Adriana Cristina, Carcalețeanu Cristian Nicolae, Andronache Darius Fabian

## Despre proiect

Dozatorul eliberează câte o pastilă la un interval setat de utilizator (de exemplu, la fiecare 6 ore). Pastila cade într-un compartiment cu ușă, iar ușa rămâne închisă cât timp pastila e înăuntru. Ușa se deschide doar după ce senzorul recunoaște amprenta, astfel pacientul își ia doza la timp, iar altcineva nu are acces la medicamente.

## Cum funcționează

### Programul pastilelor

- Intervalul dintre pastile (între 0h 01m și 12h 59m) se setează din butoane și se păstrează în EEPROM-ul Arduino, deci nu se pierde la repornire.
- Ora următoarei pastile este scrisă în **Alarma 1 a ceasului DS3231**. La ora respectivă DS3231 trage pinul INT pe LOW și ține flag-ul de alarmă setat până când e șters din cod, deci doza nu se pierde nici dacă programul e ocupat în acel moment (de exemplu, la înregistrarea unei amprente).
- Alarma rămâne salvată în DS3231 (pe baterie). La repornire, programul continuă de unde a rămas. Dacă ora pastilei a trecut cât timp Arduino era oprit, pastila se dă imediat după pornire.

### Ușa și senzorul de pastilă

Senzorul optic TCRT5000 vede pastila **doar cu ușa închisă** (cu ușa deschisă, lumina din cameră acoperă diferența). De aceea verificarea se face mereu închizând ușa:

| Situație | Ce se întâmplă |
|---|---|
| Compartiment gol | Ușa stă deschisă. La fiecare 5 minute se închide ~1 s ca să remăsoare valoarea „gol”, apoi se redeschide. |
| Ora pastilei, compartiment gol | Se aprinde LED-ul verde, ușa se închide, se măsoară valoarea „gol”, motorul pas cu pas rotește roata 45° și pastila cade. Buzzerul sună de 3 ori. Dacă senzorul vede pastila, ușa rămâne închisă. |
| Ora pastilei, pastila de data trecută e încă înăuntru | Nu se mai dă încă o pastilă. Se aprinde LED-ul roșu. |
| Amprentă recunoscută, cu pastilă înăuntru | Ușa se deschide 10 s, apoi se închide și se verifică: pastila luată → ușa se redeschide; pastila nu a fost luată → ușa rămâne închisă. |
| La pornire | Ușa se închide, se verifică dacă e o pastilă, apoi se deschide dacă e gol. |

Valoarea citită de senzor variază de la o zi la alta (zeci de puncte), dar e stabilă pe termen scurt. Din acest motiv pastila nu se detectează cu un prag fix, ci comparând citirea cu două valori de referință ținute mereu la zi: „compartiment gol” și „cu pastilă”. După ce cade pastila, orice schimbare de cel puțin 8 puncte față de valoarea „gol” măsurată chiar înainte înseamnă pastilă (în funcție de unde cade, pastila poate crește sau scădea valoarea).

### Butoane

| Buton | Acțiune |
|---|---|
| **SET**, apăsare scurtă | Intră în setarea intervalului: ore → minute → salvare. Ora următoarei pastile devine *acum + interval*. |
| **SET**, ținut 2 s | Înregistrează o amprentă nouă (instrucțiunile apar pe ecran). |
| **PANIC** (urgență) | În setări: +1 la ore / minute. Altfel: dacă e o pastilă înăuntru, deschide ușa; dacă compartimentul e gol, dă **imediat** o pastilă (în afara programului) și deschide ușa. |
| **RESET**, ținut 2 s | Failsafe: declară compartimentul gol, remăsoară valoarea „gol”, șterge starea „pastilă înăuntru”, stinge LED-urile și deschide ușa. Se folosește doar cu compartimentul **gol**, dacă senzorul a greșit. |

### Ecran

Ecranul OLED arată ora curentă în format 24h (`HH:MM:SS`) și cât timp mai e până la următoarea pastilă (`Next Pill in: HH:MM`). În timpul setării intervalului afișează intervalul, iar la amprentă afișează rezultatul (recunoscută / nerecunoscută).

### Setarea orei

Ora se setează din Serial Monitor (9600 baud, terminator „Newline”), trimițând data și ora în formatul:

```
2026-12-17 18:30:00
```

Dacă bateria DS3231 a fost scoasă, la pornire ceasul se setează automat la ora compilării.

## Componente

| Nr. | Componentă |
|---|---|
| 1 | Arduino UNO R3 |
| 2 | Ceas RTC DS3231 (cu memorie AT24C32) |
| 3 | Display OLED I2C SSD1306 128x64 |
| 4 | Senzor optic reflectiv TCRT5000 |
| 5 | Motor pas cu pas 28BYJ-48 cu driver ULN2003 |
| 6 | Senzor de amprentă AS608 |
| 7 | Servomotor SG90 |
| 8 | LED-uri 3 mm (verde, roșu) |
| 9 | Butoane (SET, PANIC, RESET), cu rezistențe pull-down |
| 10 | Sursă 5V 2A (pentru motor pas cu pas, servomotor) |
| 11 | Buzzer |
| 12 | Rezistențe pentru LED-uri |

## Conexiuni

| Pin Arduino | Componentă |
|---|---|
| D2 | Buton SET (activ HIGH, pull-down extern) |
| D3 | Buton PANIC (activ HIGH, pull-down extern) |
| D4 | Buton RESET (activ HIGH, pull-down extern) |
| D5 | LED roșu |
| D6 | LED verde |
| D7, D8, D12, D13 | Driver ULN2003: IN1, IN2, IN3, IN4 |
| D9 | Servomotor SG90, semnal (trebuie să rămână D9, vezi mai jos) |
| D10 | AS608 TX (RX pe Arduino, SoftwareSerial) |
| D11 | AS608 RX (TX pe Arduino, SoftwareSerial) |
| A0 | Senzor optic TCRT5000, ieșire analogică |
| A1 | DS3231 INT/SQW (alarmă, activ LOW) |
| A2 | Buzzer |
| A4 (SDA), A5 (SCL) | Magistrala I2C: DS3231 (0x68), memoria AT24C32 (0x57), OLED (0x3C) |

## Software

### Structură

| Fișier | Rol |
|---|---|
| `Proiect_SIO_Dozator_Pastile.ino` | `setup()` / `loop()`: programul pastilelor, alarma DS3231, legătura dintre module |
| `src/defines/defines.h` | Toți pinii, timpii și pragurile (aici se fac ajustările) |
| `src/rtc/` | Ora (DS3231), Alarma 1, mod 24h, setare din Serial |
| `src/door/` | Logica ușii și a detectării pastilei (stări: gol / verificare / pastilă înăuntru / deschisă temporar) |
| `src/sensor/` | Citirea senzorului TCRT5000 (medie din 16 citiri) |
| `src/servo/` | Servomotorul ușii, PWM generat direct din registrele Timer1 |
| `src/stepper/` | Roata cu pastile (45° pe pastilă) |
| `src/finger/` | Senzorul de amprentă: recunoaștere și înregistrare |
| `src/controls/` | Butoane (cu debounce), LED-uri, setarea intervalului |
| `src/display/` | Ecranul OLED |
| `src/buzzer/` | Cele 3 bipuri la eliberarea pastilei (fără blocare) |
| `src/i2c_scanner/` | Listează dispozitivele I2C la pornire (diagnostic) |
| `calibrare_senzor/` | Sketch separat pentru calibrarea senzorului (vezi mai jos) |

### Detalii de implementare

- **Servomotorul pe registre.** Biblioteca `Servo` generează pulsul din întreruperi, iar `SoftwareSerial` (senzorul de amprentă) oprește întreruperile la fiecare octet, așa că servomotorul tremura. Acum pulsul este generat hardware de Timer1 (Fast PWM, mod 14, pe pinul OC1A = D9), fără întreruperi, deci nu mai poate fi deranjat. Din acest motiv biblioteca `Servo.h` nu mai trebuie inclusă.
- **Alarma DS3231** se configurează direct prin registrele de control (0x0E) și stare (0x0F), fără bibliotecă suplimentară.
- **EEPROM:** intervalul (adresele 0–2) și valorile de referință ale senzorului (adresele 3–7). Referințele se scriu doar când se schimbă vizibil, ca să nu se uzeze memoria.

### Biblioteci

Se instalează din Library Manager (Arduino IDE):

| Bibliotecă | Autor |
|---|---|
| Time | Michael Margolis / Paul Stoffregen |
| DS1307RTC | Michael Margolis / Paul Stoffregen (funcționează și cu DS3231 pentru oră) |
| GyverOLED | AlexGyver |
| Adafruit Fingerprint Sensor Library | Adafruit |

`Wire`, `EEPROM`, `SoftwareSerial` și `Stepper` vin împreună cu Arduino IDE.

### Calibrarea senzorului

1. Se încarcă `calibrare_senzor/calibrare_senzor.ino`.
2. În Serial Monitor (9600 baud): `o` deschide ușa, `c` o închide, `s` rotește roata cu 45°.
3. Se notează valorile `avg` / `min` / `max` cu compartimentul gol și cu pastilă, cu ușa închisă.
4. Dacă e nevoie, se ajustează în `defines.h`: `sensor_pillDelta`, `servo_openAngle`, `servo_closedAngle`.

Măsurători de referință (ușa închisă): gol ≈ 510–560 (variază de la o sesiune la alta, ±3 în aceeași sesiune), cu pastilă: +17…+100 sau −77 față de gol, în funcție de unde cade pastila.

### Mesaje în Serial Monitor

```
Restored from RTC alarm. Next pill at 19:22:30
Compartment empty (A0=531, empty=531, pill=576)
Pill time! 19:22:30
Pill dispensed (A0=588, empty=534, pill=588)
Door unlocked
Pill taken (A0=531, empty=531, pill=585)
Previous pill still inside -> skipped
```

## Ce se învață din proiect

- controlul unui motor pas cu pas și al unui servomotor, inclusiv generarea PWM direct din registrele unui timer;
- lucrul cu un senzor de amprentă, cu un modul RTC (alarme, întreruperi) și cu un display OLED pe I2C;
- citirea unui senzor analogic care variază în timp și compararea cu referințe măsurate dinamic;
- structurarea unui program embedded pe module și pe stări, fără funcții care blochează execuția.

## Stadiu

Funcționează: programul pastilelor cu alarma DS3231, eliberarea pastilei, detectarea pastilei cu ușa închisă, deschiderea ușii cu amprenta, PANIC, RESET, ecranul, LED-urile și buzzerul.

Diferențe față de planul inițial / de făcut:

- [ ] O nouă încercare de eliberare (până la 3) când pastila nu este detectată, apoi `ERROR` și alarmă.
- [ ] Marcarea dozei ratate ca `MISSED`, cu alarmă, când vine ora unei doze noi și pastila veche e încă înăuntru (acum doar se sare peste doză și se aprinde LED-ul roșu).
- [ ] Contor pentru amprente greșite (maxim 3 încercări).
- [ ] Protejarea înregistrării de amprente (acum oricine poate înregistra o amprentă ținând SET 2 s).
- [ ] Jurnal (`TAKEN`, `MISSED`, `ERROR`).
- [ ] Setarea orei din butoane (acum doar din Serial Monitor).
