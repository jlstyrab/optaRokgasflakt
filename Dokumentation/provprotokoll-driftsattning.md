# Provprotokoll — driftsättning optaRokgasflakt

**Anläggning:** ________________________________  **Datum:** ____________

**Tekniker:** __________________________________  **Firmware:** K0 v________

**Instrument (multimeter):** ____________________  **Serienr Opta:** ________

Styrning av rökgasfläktar i tre trapphus. Startslingan är en **seriekedja**:
normalt slutna kontakter i serie, med kodmotstånden **parallellt över
respektive kontakt** (TH1 = 2k2, TH2 = 4k7, TH3 = 10k). Förmotstånd 47k i
skåpet mellan +24 V och slingan; Optans I1 mäter på skarven förmotstånd/
slinga; bottenmotstånd ~440 Ω mellan slingans retur och 0 V (lyfter
vilonivån över kortslutningsbandet — I1 är INTE ansluten till det).
Aktiverad knapp = kontakt
öppen ⇒ motståndet läggs in i serie ⇒ spänningen på I1 stiger. Avbrott i
kedjan ⇒ linjefelslarm. Kontakt som fastnar öppen ⇒ fläkten startar (säkra
hållet). Max slingström ~0,5 mA — kretsen är egensäker.

---

## 1. Slingresistans (spänningslöst)

Mät med ohmmeter över slingans trådpar i apparatskåpet, **med matning,
förmotstånd och bottenmotstånd frånkopplade**. Teoretiska värden = seriesumman av
de aktiverade knapparnas kodmotstånd (+ trådresistans).

| Aktiverade knappar | Teoretisk R | Uppmätt R | OK |
|---|---|---|---|
| Ingen (vila) | ~0 Ω (trådres.) | ________ | ☐ |
| TH1 | 2,2 kΩ | ________ | ☐ |
| TH2 | 4,7 kΩ | ________ | ☐ |
| TH1+TH2 | 6,9 kΩ | ________ | ☐ |
| TH3 | 10 kΩ | ________ | ☐ |
| TH1+TH3 | 12,2 kΩ | ________ | ☐ |
| TH2+TH3 | 14,7 kΩ | ________ | ☐ |
| Alla tre | 16,9 kΩ | ________ | ☐ |

## 2. Nivåmätning (spänningssatt, via USB-seriemonitor 115200 baud)

Läs av `U=` i statusutskriften (1 Hz). Vänta på stabilt värde per
kombination. Teoretiska värden vid exakt 24,0 V matning; de övre nivåerna
påverkas av Optans ingångsimpedans och kan avvika flera tiondels volt —
de uppmätta värdena förs in i `NIVA_VOLT[]` i `src/main.cpp` och flashas om.

| Aktiverade knappar | Bitmask | Förväntad U | Uppmätt U | Klassad rätt | Fläktrespons OK |
|---|---|---|---|---|---|
| Ingen (vila) | 0b000 | 0,22 V (uppmätt 2026-09-08) | ________ | ☐ | ☐ (alla FRÅN) |
| TH1 | 0b001 | ~0,99 V | ________ | ☐ | ☐ (fläkt 1 TILL) |
| TH2 | 0b010 | ~1,54 V | ________ | ☐ | ☐ (fläkt 2 TILL) |
| TH1+TH2 | 0b011 | ~1,87 V | ________ | ☐ | ☐ |
| TH3 | 0b100 | ~2,20 V | ________ | ☐ | ☐ (fläkt 3 TILL) |
| TH1+TH3 | 0b101 | ~2,37 V | ________ | ☐ | ☐ |
| TH2+TH3 | 0b110 | ~2,53 V | ________ | ☐ | ☐ |
| Alla tre | 0b111 | ~2,63 V | ________ | ☐ | ☐ (alla TILL) |

(Förväntade värden beräknade ur härledd ingångsimpedans 8,7 kΩ.)

Uppmätt matningsspänning på slingan: ________ V (bör vara 23–25 V)

Uppmätt U vid **avbrott** (slingan lossad): ________ V (uppmätt 2026-09-08:
3,75 V) — `OPPEN_LINJE_MIN_V` sätts mitt emellan högsta giltiga nivå och
detta värde.

## 3. Linjefelsprov

| Prov | Förväntat beteende | OK |
|---|---|---|
| Öppna kedjan (lossa tråd) | U stiger till ~3,75 V; efter ~2 s: röd LED blinkar LÅNGSAMT, fläktarna fryser i senaste läge, friskhetssignalen D3 öppnas | ☐ |
| Återanslut | Efter ~10 s frisk linje: normal drift, D3 sluter direkt | ☐ |
| Kortslut mätpunkten/slingan mot 0 V | U ~0 V; efter ~2 s: röd LED blinkar SNABBT, samma frysning | ☐ |
| Kortslutning borttagen | Automatisk återgång efter ~10 s | ☐ |

## 4. Friskhetssignal och larmkrets (CRM-91H)

Inställningar: funktion **e/OFF DELay**, tid **30 s**, matning 24 V DC,
Optans D3 mellan A1 och S, larmlampa via kontakt 15–16. **Hållkrets ska
INTE användas** (demonteras om den finns) — lampan visar nuläget,
historiken läses ur svarta lådan på USB-serieporten.

| Prov | Förväntat beteende | OK |
|---|---|---|
| Normal drift | D3 konstant sluten (LED_D3 lyser fast), inga reläklick | ☐ |
| Koppla bort D3 (eller bryt Optans matning) | Larmlampan tänds efter ~30 s | ☐ |
| D3/matning åter | Larmlampan släcks av sig själv, normal drift | ☐ |
| Linjefelsprov (steg 3) med lampan inkopplad | Lampan tänds ~30 s efter linjefel, släcks efter återgång | ☐ |
| Svarta lådan | Boot-rapport på serieporten (boot-räknare + förra livets fas/uptime); ny rapport när testläget aktiveras | ☐ |

## 5. Utgångstest (testläge via USER-knappen på Optans ovansida)

Långt tryck (≥2 s) = testläge PÅ/AV. Kort tryck stegar: D0 → D1 → D2 → D3 →
alla av. LED vid USER-knappen blinkar snabbt i testläge. Automatisk återgång
efter 10 min. OBS: i testläge är D3 öppen (utom när den stegas fram) —
larmlampan tänds efter ~30 s och släcks av sig själv när testläget lämnas.

| Utgång | Funktion | OK |
|---|---|---|
| D0 | Kontaktor fläkt trapphus 1 drar | ☐ |
| D1 | Kontaktor fläkt trapphus 2 drar | ☐ |
| D2 | Kontaktor fläkt trapphus 3 drar | ☐ |
| D3 | Tidreläets S-ingång matas | ☐ |
| — | Testläge avslutat, normal drift åter | ☐ |

## 6. Slutkontroll

| Punkt | OK |
|---|---|
| Uppmätta nivåer införda i `NIVA_VOLT[]`, omflashad och omverifierad (steg 2 igen) | ☐ |
| Hjärtslags-LED blinkar varje sekund (USER-LED) | ☐ |
| Boot-bannerns version = versionen på etiketten | ☐ |
| Flashad binär committad i `firmware/` och pushad | ☐ |
| Ifyllt protokoll skannat och uppladdat till `Dokumentation/` i repot | ☐ |

## 7. Övrigt / anteckningar

### Tryckmätning med rökgasfläkt i drift

Mätpunkt (t.ex. dörrens spaltventil mot uteluft): ______________________

| Trapphus | Uppmätt tryck |
|---|---|
| A | ________ Pa |
| B | ________ Pa |
| C | ________ Pa |

Projekterat/krävt värde: ________ Pa

### Anteckningar

_______________________________________________________________________

_______________________________________________________________________

_______________________________________________________________________

---

**Underskrift tekniker:** ________________________________

**Namnförtydligande:** ___________________________________

**Ort och datum:** _______________________________________
