# Filamentekstruder-kontroller (RAMPS 1.4)

Firmware for en enkel hjemmelaget filamentekstruder. Den smelter råvare i et oppvarmet rør, presser den ut gjennom en dyse med en ekstruderskrue og vikler ferdig **1,75 mm** filament på spole.

Den kjører på samme maskinvare som de første RepRap-skriverne (Prusa i3, Mini Kossel og lignende):

| Del | Antatt maskinvare |
|---|---|
| Mikrokontroller | **Arduino Mega 2560** (ATmega2560) |
| Skjold | **RAMPS 1.4** med A4988 eller DRV8825 stepperdrivere |
| Display | **RepRapDiscount Smart Controller**, 20x4 blått/hvitt tegndisplay med dreieknapp, to flatkabler (EXP1/EXP2) |
| Varme | 12 V 50 W varmeelement på **D10** |
| Temperatur | 100k NTC-termistor (beta 3950) i **T0** |
| Motor 1 | Ekstruderskrue (mating) på **E0** |
| Motor 2 | Spole/opptrekk på **E1** |
| Dyse | **3,0 mm**. Strengen strekkes ned til 1,75 mm av spolen (`NOZZLE_DIA`) |

> **Antagelser:** Du skrev "ATMEGA 2600". Det er nesten helt sikkert en Mega **2560**. "Potmeteret" på displayet er en roterende enkoder med trykk-knapp. Termistoren er antatt å være en vanlig 100k/3950. Alt dette kan endres i [`config.h`](firmware/FilamentExtruder/config.h).

## Funksjoner

- **To steppermotorer med uavhengig, tidsstyrt hastighet** (Timer1 og Timer3) og myk opp- og nedkjøring.
- **Automatisk spolehastighet ut fra massebalanse.** Skruen leverer `o/min × mm³/omdr` plast. Spolen trekker så fort at tverrsnittet blir lik 1,75 mm.
- **Kompensasjon for spoleoppbygging.** Når spolen blir tykkere, senkes turtallet slik at linjehastigheten holdes konstant.
- **Trim med dreieknappen** på statusbildet (±0,5 % per klikk) for å finjustere diameteren mens den kjører.
- **"Målt diameter".** Mål filamentet med skyvelære og skriv inn verdien. Firmwaren regner om kalibreringen selv.
- **PID-regulert varme** med innebygd **autotune**.
- **Sikkerhet:**
  - Maks-temp og frakoblet sensor gir nødstopp.
  - Oppvarmingsvakt og vern mot termisk rømming.
  - Skruen går aldri i kald plast.
  - Stopp-knappen på displayet gir nødstopp.
  - Varmen er alltid AV ved oppstart.
- Innstillinger lagres automatisk i EEPROM.
- Moduser: **Produksjon** (skrue + spole), **Kun skrue** (rens/tre inn), **Kun spole**.

## Kobling

```
RAMPS 1.4
 ├─ E0-sokkel  → driver → Ekstruderskrue-motor
 ├─ E1-sokkel  → driver → Spole-motor
 ├─ D10 (+/-)  → Varmeelement 12 V 50 W
 ├─ D9  (+/-)  → (valgfritt) vifte for kjøling av filamentet
 ├─ T0         → 100k NTC-termistor
 ├─ EXP1/EXP2  → Smart Controller via adapterkort (flatkabler)
 └─ 12 V inn   → strømforsyning, minst 12 V / 8 A anbefales
```

- Sett jumperne under E0- og E1-driveren for 1/16 mikrosteg. Hvis du bruker noe annet, endre `*_MICROSTEPS`.
- **Juster strømmen på stepperdriverne** (Vref) etter motorene dine.
- Har ekstrudermotoren gir (anbefalt, skruen trenger mye moment), sett `EXTRUDER_GEAR_RATIO`.
- Går en motor feil vei, sett `EXTRUDER_INVERT_DIR` eller `WINDER_INVERT_DIR` til `true`.

## Installere firmwaren

1. Installer [Arduino IDE](https://www.arduino.cc/en/software).
2. Åpne `firmware/FilamentExtruder/FilamentExtruder.ino`.
3. Biblioteket **LiquidCrystal** følger med IDE-en. Hvis ikke: *Verktøy → Administrer bibliotek → LiquidCrystal*.
4. *Verktøy → Kort → Arduino Mega or Mega 2560*, prosessor *ATmega2560*.
5. Velg riktig port og trykk **Last opp**.

## Bruk

### Statusbildet

```
T 215/220°C Pwr 45%      temperatur nå/mål og varmeeffekt
Skrue  10.0 o/min        ekstruderskruens turtall
Spole  2.60 o/min        spolens turtall
 0.83m/min     KJORER    linjehastighet og modus (veksler med trim/lengde og dyse/strekkforhold)
```

- **Drei** knappen for å trimme spolehastigheten (+ gir tynnere filament, - gir tykkere).
- **Klikk** for å åpne menyen.

### Hovedmeny

| Valg | Hva |
|---|---|
| Start produksjon | Starter skrue + spole. Krever at varmen er på og over min-temp. |
| Stopp | Kjører motorene rolig ned |
| Varme PA/AV | Slår varmeelementet av/på |
| Temp mal | Måltemperatur |
| Skrue o/min | Skruens turtall |
| Spole trim % | Finjustering av spolehastighet |
| Malt diam. | Skriv inn målt diameter, så korrigeres kalibreringen og trim settes til 0 |
| Kun skrue (rens) | Bare skruen går, til rensing og når filamentet skal tres inn |
| Kun spole | Bare spolen går, med manuell m/min |
| Ny spole (L=0) | Nullstiller lengde og spoleoppbygging. Gjør dette for hver tom spole. |
| Vifte % | Vifte på D9 |
| Innstillinger > | Undermeny (se under) |

### Innstillinger

| Valg | Hva |
|---|---|
| Mal diam. mm | Ønsket diameter (standard 1,75) |
| Spolemodus | **Auto** følger skruen, **Manuell** bruker fast m/min |
| Manuell m/min | Linjehastighet i manuell modus og i "Kun spole" |
| Utbytte mm3 | mm³ plast per skrueomdreining (kalibreringsfaktoren) |
| Kjerne mm / Spolebredde | Spolens mål, brukes til oppbyggingskompensasjon |
| Oppbygg.komp | Av/på for kompensasjon av spoleoppbygging |
| Min ekstr. C | Skruen nekter å gå under denne temperaturen |
| PID Kp/Ki/Kd | Reguleringsparametre |
| PID autotune | Finner PID-verdier automatisk ved måltemperaturen (ca. 5–15 min) |
| Lagre naa / Fabrikkinnst. | Lagre nå, eller tilbakestill (klikk to ganger) |

## Første oppstart

1. **Sjekk temperaturen.** Ved romtemperatur skal displayet vise cirka 20–25 °C. Står det feil, er termistortypen en annen. Endre `THERMISTOR_BETA` i `config.h`.
2. **Sjekk motorretning** med "Kun spole" og "Kun skrue". Skruen går bare når røret er varmt.
3. **Kjør PID autotune.** Sett *Temp mal* til arbeidstemperaturen, for eksempel 190 °C for PLA, og velg *Innstillinger → PID autotune*. Verdiene lagres automatisk.
4. **Rens** med *Kun skrue* til plasten kommer jevnt ut. Tre filamentet inn på spolen.
5. **Start produksjon.**
6. **Kalibrer:** La det gå et par minutter, mål diameteren med skyvelære noen steder og legg inn snittet under *Malt diam.* Gjenta et par ganger. Etter det holder `Utbytte mm3` riktig verdi, også når du endrer skruehastigheten.

### Slik regnes hastigheten ut

```
Q    = skrue_o/min × utbytte_mm³/omdr         (mm³/min plast ut)
v    = Q / (π/4 × 1,75²) × (1 + trim/100)     (mm/min linjehastighet)
D    = kjerne + (2 × lag + 1) × 1,75          (viklediameter)
spole_o/min = v / (π × D)
```

Når du legger inn målt diameter `d`:
`utbytte_ny = utbytte × (d / 1,75)² × (1 + trim/100)`, og trim settes til 0.

## Tips om prosessen

- **Dysen er 3,0 mm, og strengen strekkes ned til 1,75 mm.** Spolen trekker da omtrent (3,0 / 1,75)² ≈ **2,9 ganger** fortere enn plasten kommer ut av dysen. Displayet viser dette som "Strekk x2.94". Strekkingen gir jevnere diameter enn en liten dyse, fordi små variasjoner i trykk jevnes ut over lengden.
- Hold strekkforholdet mellom cirka 2 og 4. Er det for høyt, blir strengen ustabil og kan ryke. Er det for lavt, ligner det på å ekstrudere direkte i ferdig mål.
- Ha en kort, jevn luftstrekning (ca. 5–15 cm) fra dysen til kjølingen. Det er her strekkingen skjer. Holder du lengden og temperaturen stabil, blir diameteren stabil.
- Uten egen trekkenhet med valser er det spolen selv som trekker. Da blir lagene ujevne uten en føring som legger filamentet fram og tilbake. Oppbyggingskompensasjonen er en tilnærming, så bruk trim og *Malt diam.* underveis.
- Kjøl strengen jevnt, med vannbad eller vifte, før den når spolen.

## Sikkerhet ⚠️

- 50 W i et metallrør blir **svært varmt**. Ikke la maskinen stå uten tilsyn.
- Monter gjerne en **termosikring** i serie med varmeelementet som ekstra vern.
- Bruk ledninger som tåler strømmen. RAMPS sin D10-MOSFET og det grønne inngangspluggen blir varme ved høy belastning.
- Ved feil viser displayet **FEIL**, og varme og motorer slås av. Feilen nullstilles bare ved RESET eller omstart, slik at du må se på maskinen først.

## Prosjektstruktur

```
firmware/FilamentExtruder/
  FilamentExtruder.ino   setup() og loop()
  config.h               ALLE maskinvareinnstillinger
  pins_ramps14.h         pinnekart RAMPS 1.4 + Smart Controller
  calc.h                 matematikk (termistor, massebalanse, spole)
  heater.*               PID, autotune og varmesikkerhet
  steppers.*             tidsstyrt stepping med rampe (Timer1/Timer3)
  input.*                enkoder, knapp, stopp-knapp, summer (Timer4)
  production.*           modus, kald-ekstruderingsvern, spolehastighet
  ui.*                   statusbilde og meny
  settings.*             EEPROM-lagring
test/test_calc.cpp       tester for beregningene (kjøres på PC)
```

Timere som brukes: Timer1 (skrue), Timer3 (spole), Timer4 (knapper), Timer2 (PWM til varme/vifte), Timer0 (millis).

## Lisens

MIT
