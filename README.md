# optaRokgasflakt

**Niva K0** (fristaende, ingen standardisering — se
[KATAPULT-OPTA.md](KATAPULT-OPTA.md)) · MIT-licens

Styrning av rokgasflaktar i tre trapphus med Arduino Opta (STM32H747).
Helt fristaende — ingen Ethernet, ingen Modbus, ingen natverkskod.

Startslingan ar en SERIEKEDJA av normalt slutna knappkontakter (en per
trapphus) med kodmotstanden parallellt over respektive kontakt (TH1=2k2,
TH2=4k7, TH3=10k). Ett formotstand 47k i skapet bildar spanningsdelare:
Optans I1 mater pa skarven formotstand/slinga; ett bottenmotstand ~440 ohm
i returen lyfter vilonivan over kortslutningsbandet.
Aktiverad knapp oppnar sin kontakt → kodmotstandet laggs in i serie →
spanningen stiger; seriesummorna ar unika per kombination. Avbrott i
kedjan → linjefelslarm; kontakt som fastnar oppen → flakten startar
(sakra hallet). Max slingstrom ~0,5 mA — egensaker krets.

Utgangstest: langt tryck (2 s) pa USER-knappen = testlage, korta tryck
stegar D0→D1→D2→D3→alla av. Provprotokoll for driftsattning:
[Dokumentation/provprotokoll-driftsattning.md](Dokumentation/provprotokoll-driftsattning.md).

| Utgang | Funktion |
|--------|----------|
| D0     | Kontaktor flakt trapphus 1 |
| D1     | Kontaktor flakt trapphus 2 |
| D2     | Kontaktor flakt trapphus 3 |
| D3     | Statisk friskhetssignal till tidrela CRM-91H (sluten = frisk; larmlampa nar den fallit ~30 s) |

## Anlaggningsstatus

Driftsatt 2026-09-11, kor **K0 v3.5.0** sedan 2026-10-29 (nivatabellen
inmatt pa plats). Versionen pa etiketten och i boot-bannern pa USB-porten
ska stamma med det har repot. Driftinformation och servicehistorik:
[jlstyrab.github.io/optaRokgasflakt](https://jlstyrab.github.io/optaRokgasflakt).

Tidrelat CRM-91H och larmlampan ar ett TILLVAL: kontrollera i skapet om de
ar monterade. Svarta ladans logg pa USB-porten finns alltid.

Ifyllda protokoll och servicelogg ligger inte har. Fraga JL STYR AB
(johan@jlstyr.se) eller anlaggningsagaren.

All logik, nivatabellen och **driftsattningsinstruktionen** ligger i
[src/main.cpp](src/main.cpp) (kommentaren overst). Gemensamma
Opta-konventioner: [KATAPULT-OPTA.md](KATAPULT-OPTA.md).

## Bygga och flasha

Kraver [PlatformIO](https://platformio.org/). Versionerna ar pinnade i
`platformio.ini` — bygget ska ge samma resultat aven om flera ar.

```bash
pio run                # bygga
pio run -t upload      # flasha (Opta pa USB, hittas automatiskt)
pio device monitor     # seriemonitor 115200 baud, driftsattningsutskrift 1 Hz
```

## Aterflasha utan byggmiljo

Den exakta binar som sitter i anlaggningen ligger i `firmware/`.
Satt Optan i bootloader-lage (dubbeltryck pa reset-knappen, gron LED pulserar)
och flasha med dfu-util:

```bash
dfu-util -d 0x2341:0x0364 -a 0 --dfuse-address=0x08040000:leave -D firmware/optaRokgasflakt-v3.5.0.bin
```

## Driftsattning (sammanfattning)

1. Mat in nivatabellen: tryck in knappkombinationerna en i taget, las av
   "U=" pa seriemonitorn, for in vardena i `NIVA_VOLT[]` i `src/main.cpp`,
   flasha om. Full instruktion overst i `src/main.cpp`.
2. Tidrela CRM-91H: funktion e/OFF DELay, tid **30 s**, 24 V DC, Optans D3
   mellan A1 och S, larmlampa via kontakt 15–16. INGEN hallkrets — lampan
   visar nulaget, historiken bor i svarta ladan (rapport pa serieporten
   vid boot och vid testlage).
3. Kretsen ar egensaker (max ~0,5 mA via formotstandet) — inga effektkrav
   pa motstanden. Byt det skadade 440-bottenmotstandet mot en frasch 470:a
   vid tillfalle (kraver ny inmatning av vilonivan).
