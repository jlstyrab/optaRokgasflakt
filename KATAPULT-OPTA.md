<img src="bilder/katapultnrg-logo.png" alt="KatapultNRG" height="56"> &nbsp; <img src="bilder/jlstyr-logo.png" alt="JL STYR AB" height="56">

# KATAPULT-OPTA — gemensamma konventioner

Gemensam grund for Katapult-byggda Arduino Opta-projekt. Systerprojekt:
optaModbusRemoteIO (privat repo)
(fullt PLC-ramverk med Modbus/HMI — motsatt filosofi mot detta repo,
som ar medvetet fristaende och natlost).

## Standardiseringsnivaer (K-nivaer)

Varje firmware marks med niva + version, t.ex. "optaRokgasflakt K0 v1.2.0" —
bade i boot-bannern och pa enhetens etikett. Nivan sager vilken SORTS system
det ar; versionsnumret ar projektets egen historik. En anlaggning kan
uppgraderas (K0 → K1) utan att versionshistoriken nollstalls.

| Niva | Betydelse |
|------|-----------|
| K0   | Helt fri, ingen standardisering. Fristaende styrning utan natverkskod |
| K1   | Modbus-exponering till SCADA/overordnat system |
| K2   | Standardiserat ramverk med funktionsblock (optaModbusRemoteIO-metoden) |

## Hardvarufakta (uppmatta pa referens-Optan)

- ADC: 12-bit — kalla `analogReadResolution(12)` i setup (default ar 10-bit).
- Analog fullskala: **10,577 V** (uppmatt; inte 10,0 — intern delare avviker).
- Analog ingangsimpedans: **~12 kohm** — belastar externa spanningsdelare/shuntar.
- Ingangarna I1–I8 (= A0–A7) tal 24 V (samma plintar anvands som digitalingang).
- Relaerna R1–R4 = pinnarna D0–D3. Frontlysdioderna LED_D0–LED_D3 ar
  **oberoende I/O** — de foljer inte relaerna av sig sjalva.
- Rod front-LED = `LEDR`. Bla anvandar-LED = `LED_USER`. Gron = `LED_BUILTIN`.

## Kodregler

- Kommentarer pa svenska, utan diakriter (ASCII-sakert i tio ar).
- Konstantnamn sa att en annan tekniker forstar anlaggningen (`R_FORMOTSTAND_OHM`, `R_TH1_OHM`).
- Ingen `String`, ingen dynamisk minnesallokering, inga `delay()` i `loop()` —
  all timing med `millis()`. (`delay()` i `setup()` ar OK.)
- Ingen flyttals-`printf` (`%f` ar inte garanterad pa mbed) — formatera med heltal.
- Hardvaruwatchdog: `mbed::Watchdog::get_instance().start(ms)` i setup,
  `.kick()` i varje loopvarv.
- Vanta ALDRIG blockerande pa `Serial` — max ett par sekunder med timeout,
  enheten ska starta utan dator.
- Boot-banner pa serieporten (115200): projektnamn + version + byggdatum.
  Om tio ar ar "vilken firmware sitter i den har?" forsta fragan.

## Faltavlasning med mobiltelefon

**Ej faltverifierat (2026-09-15)** — forsta forsoket med telefon gick inte,
troligen fel kabel. Ta bort denna rad nar det provats med OTG-kabel.

- Android-telefon med USB OTG (host-lage) + OTG-kabel/adapter till Optans
  USB-C. iPhone fungerar inte (inget stod for USB-serieport).
- App: **Serial USB Terminal** (Kai Morich, Google Play). Optan syns som en
  CDC-serieport (Arduino, VID 2341).
- Stall in **115200 baud** och se till att **DTR ar pa**. mbed-karnan
  kastar ALL utdata tills porten oppnats med DTR — utan DTR syns ingenting,
  inte ens statusraden. Pa manga telefoner maste OTG dessutom slas pa i
  installningarna och stangs av automatiskt efter en stund.
- **Valj ALDRIG 1200 baud.** mbed-karnan tolkar en anslutning pa 1200 baud
  som "hoppa till bootloadern" — Optan startar om i uppladdningslage och
  styrningen star still tills den startas om.
- Monster for svarta ladan: skriv banner + rapport nar terminalen ansluts
  (flank pa `_SerialUSB.connected()`, kort vantan), inte bara vid boot —
  annars maste teknikern starta om enheten for att se historiken, vilket i
  sig bokfors som en ovantad omstart. Pa Opta ar `Serial` en UART-omslutning
  utan `connected()`; `if (Serial)` gor `delay(1)`, och `Serial.dtr()`
  nollstalls INTE nar kabeln dras ur. Infort i optaRokgasflakt v3.4.0.

## Drift- och startstatistik i backupregister

Monster fran optaRokgasflakt v3.5.0: rakna starter och drifttid per utgang
i de lediga RTC-backupregistren (index 25-31 nar smulorna ligger pa 20-24).
Ge statistiken en EGEN magic-markering — da behaller en enhet som
uppgraderas sina bootraknare och borjar om pa noll bara for statistiken.
Rakna pa utgangens verkliga lage sa att aven provkorningar i testlaget syns,
och hall funktionen passiv: den far lasa tillstand och skriva register, men
aldrig paverka styrningen. Skriv ut "Detta liv: uptime Xs" i rapporten —
annars maste teknikern starta om enheten for att se om den startat om.

## Repo-regler

- `platformio.ini` pinnar `platform` och core-paket till exakta versioner.
- Fardigbyggd `firmware/<namn>-vX.Y.Z.bin` committas — anlaggningen ska kunna
  aterflashas utan fungerande byggmiljo.
- Driftsattningsinstruktion som kommentar overst i `main.cpp`.

## LED-konvention

- Natlosa driftprojekt (detta repo): LED_D0–D2 speglar utgangar,
  LED_D3 = watchdog/heartbeat, LEDR = fellage.
- optaModbusRemoteIO (aldre konvention): D0=power, D1=client, D2=warning,
  D3=heartbeat. Avvikelsen ar medveten — dar finns inga utgangs-LED att spegla.
