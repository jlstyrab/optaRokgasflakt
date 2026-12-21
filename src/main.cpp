/**
 * ============================================================================
 *  optaRokgasflakt — Styrning av rokgasflaktar i tre trapphus
 *  Arduino Opta (STM32H747) — helt fristaende, ingen natverkskod.
 * ============================================================================
 *
 *  PRINCIP (v3: SERIEKEDJA — kontakterna ar seriekopplade, verifierat pa plats)
 *  Knapparna ar NORMALT SLUTNA kontakter som sitter I SERIE i slingan.
 *  Varje kodmotstand ligger PARALLELLT over sin kontakt:
 *  TH1=2k2, TH2=4k7, TH3=10k. Kretsen ar en spanningsdelare:
 *
 *    +24 V ──[47k formotstand, i skapet]──┬── slinga ut:
 *                                         │   ─[TH1-kontakt ∥ 2k2]─
 *                                    I1 ──┘   ─[TH2-kontakt ∥ 4k7]─
 *                                             ─[TH3-kontakt ∥ 10k]─
 *    0 V ────[440 ohm bottenmotstand]─────────── slinga ater
 *
 *  I VILA ar alla kontakter slutna → slingan ≈ 0 ohm → I1 lag (~0,2 V).
 *  AKTIVERAD knapp oppnar sin kontakt → strommen tvingas genom kodmotstandet
 *  → slingresistansen OKAR med motstandsvardet → I1 STIGER. Seriesummorna ar
 *  unika: 0 / 2k2 / 4k7 / 6k9 / 10k / 12k2 / 14k7 / 16k9.
 *  AVBROTT nagonstans i kedjan → I1 dras mot +24 via formotstandet → HOG
 *  spanning = OPPEN LINJE. KORTSLUTNING av slinga/matpunkt mot 0 → I1 ~0 V.
 *  Max slingstrom = 24 V / 47k ≈ 0,5 mA — ingenting kan bli varmt oavsett fel.
 *
 *  FELRIKTNING: kontakt som fastnar oppen (motstandet intakt) ser ut som
 *  "knapp aktiverad" → flakten STARTAR (sakra hallet). Tradbrott i kedjan
 *  → linjefelslarm via CRM-91H.
 *
 *  Rela D0/D1/D2 drar kontaktorerna for flakt i trapphus 1/2/3 sa lange
 *  respektive knapp ar aktiverad. Rela D3 haller en STATISK friskhets-
 *  signal (sluten = allt friskt) till ett tidrela CRM-91H — faller
 *  signalen i mer an ~30 s tands en larmlampa.
 *
 * ----------------------------------------------------------------------------
 *  DRIFTSATTNING — INMATNING AV NIVATABELLEN
 *  (fullstandigt provprotokoll: Dokumentation/provprotokoll-driftsattning.md)
 * ----------------------------------------------------------------------------
 *  1. Anslut dator till Optans USB-C. Seriemonitor 115200 baud
 *     (t.ex. "pio device monitor"). Programmet skriver status 1 gang/sekund:
 *     ravarde ADC, spanning pa I1, klassificerad kombination, linjestatus,
 *     lage och flaktstatus. Ingen inmatning behovs.
 *  2. Verifiera kopplingen: 47k mellan +24 och slingan (I SKAPET), I1 pa
 *     skarven 47k/slinga, bottenmotstand 440 mellan slingans retur och 0 V.
 *  3. Aktivera kombinationerna EN I TAGET (ingen, TH1, TH2, TH1+TH2, TH3,
 *     TH1+TH3, TH2+TH3, alla tre). Las av "U=" for varje och vanta pa
 *     stabilt varde. OBS: vilolaget (ingen aktiverad) ger LAGSTA spanningen;
 *     alla tre aktiverade ger hogsta (~2,6 V). Avbrott ar uppmatt till
 *     3,75 V (2026-09-08); OPPEN_LINJE_MIN_V ligger mitt emellan hogsta
 *     giltiga niva och det vardet — verifiera vid inmatningen.
 *  4. For in de uppmatta spanningarna i NIVA_VOLT[] nedan
 *     (index = bitmask over AKTIVERADE knappar: bit0=TH1, bit1=TH2,
 *     bit2=TH3) och flasha om: "pio run -t upload".
 *  5. Kontrollera att minsta avstand mellan tva nivaer ar storre an
 *     2 x NIVA_TOLERANS_V — annars minska toleransen.
 *
 * ----------------------------------------------------------------------------
 *  TESTLAGE — UTGANGSTEST VIA USER-KNAPPEN (ovansidan)
 * ----------------------------------------------------------------------------
 *  - LANGT tryck (>= 2 s): vaxla testlage PA/AV.
 *  - I testlage stegar varje KORT tryck slutningen till nasta utgang:
 *    D0 → D1 → D2 → D3 → alla av → D0 → ...
 *  - Testlaget ager utgangarna helt (ordinarie styrning och friskhets-
 *    signalen pausas). Lysdioden vid USER-knappen blinkar SNABBT i testlage.
 *  - Atergang: langt tryck igen, eller automatiskt efter 10 min utan tryck.
 *    Friskhetssignalen sluter direkt vid atergang.
 *  - OBS: i testlage ar D3 oppen (utom nar den stegas fram) — larmlampan
 *    tands darfor efter ~30 s och slocknar av sig sjalv nar testlaget
 *    lamnas. Svarta ladans rapport skrivs pa serieporten vid varje
 *    aktivering av testlaget.
 *
 * ----------------------------------------------------------------------------
 *  TIDRELA CRM-91H (larm nar friskhetssignalen faller)
 * ----------------------------------------------------------------------------
 *  - Funktion:  e / OFF DELay
 *  - Tid:       30 s
 *  - Matning:   24 V DC
 *  - Styrning:  Optans D3 kopplas mellan A1 och S
 *  - Larm:      larmlampa via kontakt 15-16 (sluter nar tidrelaet faller)
 *  D3 ar en STATISK friskhetssignal: SLUTEN sa lange huvudloopen snurrar
 *  och linjen ar frisk — inga relaklick i normal drift. Vid linjefel
 *  oppnas den. Hanger programmet startar IWDG om Optan och D3 faller
 *  under omstarten; ar Optan dod eller stromlos ar D3 oppen. CRM-91H
 *  faller 30 s efter att signalen forsvunnit → larmlampa. En ensam
 *  sjalvlakt omstart (~2 s) rider CRM-tiden ut utan larm — den bokfors
 *  i svarta ladan i stallet. HALLKRETS BEHOVS INTE: lampan visar
 *  nulaget, historiken bor i svarta ladan. (v3.1 och aldre pulsade D3
 *  500 ms var 10:e minut med CRM-tid 15 min.)
 *
 * ----------------------------------------------------------------------------
 *  SVARTA LADAN (flight recorder, forenklad K0-variant)
 * ----------------------------------------------------------------------------
 *  Brodsmulor i RTC-backupregister BKP20R-BKP24R. Opta-bootloadern ager
 *  de LAGSTA backupregistren (DFU-magi) och NOLLAR RCC-RSR fore appen —
 *  darfor bor smulorna pa index 20-24 och omstartsorsaken harleds ur
 *  senaste fas nar RSR-bitarna saknas. Registren overlever reset och
 *  korta strombortfall (RTC-backup); efter langt strombortfall borjar
 *  rakningen om. Innehall: fas (drift/testlage/linjefel), uptime,
 *  bootraknare och raknare for OVANTADE omstarter (watchdog/strom/
 *  omflash — kan inte sarskiljas). Rapport pa serieporten vid varje boot,
 *  nar en terminal ansluts och nar testlaget aktiveras. Bootraknaren och
 *  antalet ovantade omstarter star dessutom i varje statusrad.
 *
 *  DRIFT- OCH STARTSTATISTIK (v3.5.0): antal starter och sammanlagd
 *  drifttid per trapphus, aven de over backupregister. Raknarna ar HELT
 *  PASSIVA — de laser utgangarnas lage och kan aldrig paverka styrningen.
 *  De rakar aven provkorningar i testlaget, sa en motionskorning syns.
 *  Visas i anslutningsrapporten tillsammans med nuvarande uptime, sa att
 *  en tekniker ser bade att enheten levt och att flaktarna faktiskt gatt.
 *
 *  USB-SERIEPORTEN: Optan skickar INGENTING forran terminalen oppnat porten
 *  med DTR satt (mbed-karnan kastar all utdata dessforinnan). I en
 *  mobilapp maste DTR alltsa vara pa. Valj ALDRIG 1200 baud — karnan
 *  tolkar det som "hoppa till bootloadern" och styrningen star still.
 *
 * ----------------------------------------------------------------------------
 *  HARDVARUNOTERINGAR
 * ----------------------------------------------------------------------------
 *  - Tack vare formotstandet 47k ar kretsen egensaker: max ~0,5 mA oavsett
 *    fel. (Utan formotstand pa matningssidan brann det forsta 470-motstandet —
 *    darav R_BOTTENMOTSTAND_OHM = 440, det skadade motstandets uppmatta varde. Byts mot
 *    en frasch 470 ohm vid tillfalle; da andras vilonivan nagot.)
 *  - Optans analoga ingangsimpedans (~12 kohm, osaker) belastar matpunkten
 *    och trycker ihop de OVRE nivaerna. De teoretiska vardena i NIVA_VOLT[]
 *    ar beraknade med 12k, men just darfor ar INMATNING PA PLATS obligatorisk
 *    — de verkliga ovre nivaerna kan avvika flera tiondels volt.
 *
 *  LYSDIODER
 *  - LED_D0..LED_D2: speglar flaktrela 1..3 (aven i testlage)
 *  - LED_D3:         lyser nar D3 ar sluten — dvs. konstant i normal drift
 *  - USER-LED (ovansidan): hjartslag — kort blink varje sekund = programmet
 *                    lever; SNABB blink = testlage aktivt
 *  - Rod LED (LEDR): blinkar vid linjefel — LANGSAMT (500 ms) = oppen linje,
 *                    SNABBT (125 ms) = kortslutning. Slackt = linje OK.
 *
 *  BETEENDE VID LINJEFEL (stabilt fel i minst 2 s)
 *  - Flaktutgangarna FRYSER i senast giltiga lage (inget slas av eller pa).
 *  - Friskhetssignalen D3 oppnas → larmlampa via tidrelaet efter ~30 s.
 *  - Nar linjen varit frisk i 10 s atergar styrningen automatiskt.
 *
 *  Efter en intern watchdog-omstart (IWDG, 8 s) startar Optan med alla
 *  flaktar AV; aktiverade knappar laser in igen inom ~0,4 s.
 * ============================================================================
 */

#include <Arduino.h>
#include <mbed.h>
#include "USB/PluggableUSBSerial.h"  // _SerialUSB.connected() — se terminalTick()

// ── Firmware-identitet (skrivs pa serieporten vid start) ────────────────────
constexpr char FIRMWARE_NAMN[]    = "optaRokgasflakt";
constexpr char FIRMWARE_NIVA[]    = "K0";  // standardiseringsniva, se KATAPULT-OPTA.md
constexpr char FIRMWARE_VERSION[] = "3.5.0";

// ── Anlaggningskonstanter (dokumentation av inkopplingen) ───────────────────
constexpr float SLINGA_MATNING_V        = 24.0f;    // slingans matningsspanning
constexpr float R_TH1_OHM               = 2200.0f;  // kodmotstand trapphus 1 (PARALLELLT over NC-kontakten)
constexpr float R_TH2_OHM               = 4700.0f;  // kodmotstand trapphus 2 (PARALLELLT over NC-kontakten)
constexpr float R_TH3_OHM               = 10000.0f; // kodmotstand trapphus 3 (PARALLELLT over NC-kontakten)
constexpr float R_FORMOTSTAND_OHM       = 47000.0f; // formotstand i skapet, +24 → slinga (spanningsdelarens overdel + linjeovervakning)
constexpr float R_BOTTENMOTSTAND_OHM    = 440.0f;   // delarens bottensteg, slingretur → 0 V: lyfter vilan
                                                    // over kortslutningsbandet. EJ matshunt langre — I1 ror
                                                    // den inte. (Uppmatt; skadad 470:a, byts vid tillfalle.)
constexpr float ADC_INGANGSIMPEDANS_OHM = 8700.0f;  // Optans ingangsimpedans — harledd ur
                                                    // uppmatt avbrottsspanning 3,75 V (2026-09-08)

// ── ADC-kalibrering ─────────────────────────────────────────────────────────
// Fullskala ar UPPMATT till 10,577 V pa Katapults referens-Opta (inte 10,0 —
// Optans interna spanningsdelare avviker). Absolutvardet ar oviktigt har
// eftersom nivatabellen mats in vid driftsattning med samma ADC.
constexpr float ADC_FULLSKALA_V = 10.577f;

// ── NIVATABELL — MATS IN VID DRIFTSATTNING ──────────────────────────────────
// Spanning pa I1 (skarven formotstand/slinga) per kombination av AKTIVERADE
// knappar. Index = bitmask: bit0 = TH1 (2k2), bit1 = TH2 (4k7), bit2 = TH3
// (10k). Aktiverad knapp = kontakt oppen = kodmotstandet laggs in i serie
// → I1 stiger. Vila ger LAGSTA spanningen, alla tre aktiverade den hogsta.
// Vardena nedan ar TEORETISKA utgangspunkter (24 V, 47k formotstand, 440 ohm
// bottenmotstand, ~12k ingangsimpedans pa matpunkten — de ovre nivaerna ar extra
// osakra pga impedansen) — ersatt med uppmatta varden vid driftsattning.
// Samtliga nivaer INMATTA PA PLATS 2026-09-11 (medianvarden fran
// driftsattningsutskriften, verklig slinga, alla kombinationer provade
// och klassade ratt). Avbrott uppmatt till 3,75 V (2026-09-08).
constexpr float NIVA_VOLT[8] = {
  0.22f,  // 0b000: ingen aktiverad — kedjan sluten    (+0 ohm)
  0.99f,  // 0b001: TH1 aktiverad                      (+2k2)
  1.53f,  // 0b010: TH2 aktiverad                      (+4k7)
  1.86f,  // 0b011: TH1+TH2                            (+6k9)
  2.18f,  // 0b100: TH3 aktiverad                      (+10k)
  2.34f,  // 0b101: TH1+TH3                            (+12k2)
  2.50f,  // 0b110: TH2+TH3                            (+14k7)
  2.60f,  // 0b111: alla aktiverade                    (+16k9)
};
constexpr float NIVA_TOLERANS_V    = 0.05f; // matvarde maste ligga inom ±tolerans.
                                            // Minsta uppmatta nivagap 0,10 V (TH2+TH3
                                            // mot alla tre) → ±0,05 ger ren separation;
                                            // medianbruset ar ±5 mV
constexpr float OPPEN_LINJE_MIN_V  = 3.20f; // OVER detta = avbrott i kedjan. Uppmatt
                                            // avbrott = 3,75 V; gransen mitt emellan
                                            // hogsta giltiga niva (2,63) och 3,75
constexpr float KORTSLUTNING_MAX_V = 0.10f; // UNDER detta = matpunkt/slinga kortsluten mot 0

// ── Pinnar ──────────────────────────────────────────────────────────────────
// OBS: relaerna D0-D3 och frontlysdioderna LED_D0-LED_D3 ar OBEROENDE I/O.
constexpr int PIN_SLINGA        = A0;                       // I1: matpunkten (skarven formotstand/slinga)
constexpr int PIN_FLAKT[3]      = { D0, D1, D2 };           // kontaktor TH1-TH3
constexpr int PIN_FRISKSIGNAL   = D3;                       // statisk friskhetssignal till CRM-91H
constexpr int PIN_LED_FLAKT[3]  = { LED_D0, LED_D1, LED_D2 };
constexpr int PIN_LED_PULS      = LED_D3;
constexpr int PIN_LED_FEL       = LEDR;                     // rod LED
// Hjartslaget drivs pa BADA pinnarna vid USER-knappen: LED_USER (bla, finns
// pa WiFi-varianten) och LED_BUILTIN (gron). Den som finns pa aktuell Opta
// blinkar — koden behover inte veta vilken variant den sitter i.
constexpr int PIN_LED_HJARTA[2] = { LED_USER, LED_BUILTIN };

// ── Timing ──────────────────────────────────────────────────────────────────
constexpr uint32_t SAMPEL_INTERVALL_MS  = 2;      // ADC-sampling var 2:a ms
constexpr int      MEDIAN_ANTAL         = 15;     // medianfilter, 15 sampel (~30 ms)
constexpr uint32_t KLASS_STABIL_MS      = 300;    // krav pa stabil klass (kontaktstuds)
constexpr uint32_t LINJEFEL_STABIL_MS   = 2000;   // fel maste sta i 2 s innan atgard
constexpr uint32_t LINJE_FRISK_MS       = 10000;  // frisk i 10 s innan atergang
// D3 ar statisk (sluten = frisk) — CRM-91H stalls pa e/OFF DELay, 30 s.
constexpr uint32_t HJARTSLAG_PERIOD_MS  = 1000;   // hjartslags-LED: period ...
constexpr uint32_t HJARTSLAG_LANGD_MS   = 60;     // ... och blinklangd
constexpr uint32_t IWDG_TIMEOUT_MS      = 8000;   // intern hardvaruwatchdog
constexpr uint32_t STATUS_INTERVALL_MS  = 1000;   // serieutskrift 1 Hz
constexpr uint32_t TERMINAL_VANTA_MS    = 500;    // vanta efter anslutning sa terminalen hinner bli redo
constexpr uint32_t FELBLINK_OPPEN_MS    = 500;    // rod LED-halvperiod, oppen linje
constexpr uint32_t FELBLINK_KORT_MS     = 125;    // rod LED-halvperiod, kortslutning

// ── Testlage (USER-knappen pa ovansidan) ────────────────────────────────────
constexpr uint32_t KNAPP_DEBOUNCE_MS    = 50;     // avstudsning USER-knappen
constexpr uint32_t KNAPP_LANGT_TRYCK_MS = 2000;   // langt tryck = vaxla testlage
constexpr uint32_t TESTLAGE_TIMEOUT_MS  = 600000; // 10 min utan tryck → atergang
constexpr uint32_t TESTBLINK_MS         = 150;    // USER-LED-halvperiod i testlage

// ── Klassificeringskoder ────────────────────────────────────────────────────
// 0..7 = giltig bitmask (aktiverade knappar). Negativa varden = ej giltig niva.
constexpr int8_t KLASS_OPPEN = -1; // avbrott i kedjan (I1 over OPPEN_LINJE_MIN_V)
constexpr int8_t KLASS_KORT  = -2; // kortslutning mot 0 (I1 under KORTSLUTNING_MAX_V)
constexpr int8_t KLASS_OKAND = -3; // i dodzon mellan tva nivaer (t.ex. under omslag)

// ── Tillstand ───────────────────────────────────────────────────────────────
static uint16_t adcRing[MEDIAN_ANTAL];       // ringbuffert for medianfiltret
static int      ringPos = 0;
static uint16_t senasteAdc = 0;              // senaste rasampel
static uint16_t medianAdc  = 0;              // medianfiltrerat ADC-varde
static float    medianVolt = 0.0f;           // dito i volt

static int8_t   aktivKlass    = 0;           // stabil, gallande knappbitmask (0..7)
static int8_t   kandidatKlass = 0;           // kandidat som vantar pa stabilitet
static uint32_t kandidatSedanMs = 0;

static bool     linjefel      = false;
static int8_t   linjefelTyp   = KLASS_OPPEN; // giltig endast nar linjefel ar satt
static int8_t   senasteFelTyp = KLASS_OPPEN;
static bool     felPagar   = false;          // ra-klassen ar just nu oppen/kort
static uint32_t felStartMs = 0;
static bool     friskPagar   = false;        // ra-klassen ar just nu giltig niva
static uint32_t friskStartMs = 0;

static bool     flaktPa[3] = { false, false, false };

// Testlage
static bool     testlage = false;
static int8_t   testUtgang = -1;             // -1 = alla av, 0..3 = D0..D3 sluten
static uint32_t testSenasteTryckMs = 0;
// USER-knappens avstudsning och tryckdetektering
static bool     knappRa = false;             // ra avlasning (true = nedtryckt)
static uint32_t knappRaSedanMs = 0;
static bool     knappStabil = false;         // avstudsad niva
static uint32_t knappNerMs = 0;              // nar knappen trycktes ner
static bool     langtTryckHanterat = false;

static uint32_t senasteSampelMs = 0;
static uint32_t senasteStatusMs = 0;

// ── Svarta ladan (flight recorder, K0-variant) ──────────────────────────────
// Porterad fran optaModbusRemoteIO (blackbox.cpp) och forenklad: en trad →
// ingen loop-vakt behovs (IWDG matas av samma loop som overvakas), ingen
// flash-persistens → raknarna bor i backupregistren och overlever reset +
// korta strombortfall. Se aven avsnittet i filhuvudet.
//
// Backupregister-layout (RTC->BKP0R-basen + index):
//   BKP20R  magic (giltiga smulor)
//   BKP21R  fas (BbFas)
//   BKP22R  uptime i sekunder (stamplas 1 Hz)
//   BKP23R  bootraknare
//   BKP24R  raknare ovantade omstarter
//   BKP25R-27R  antal starter TH1, TH2, TH3
//   BKP28R-30R  sammanlagd drifttid i sekunder TH1, TH2, TH3
//   BKP31R  magic for drift-/startraknarna (egen markering, sa att aldre
//           enheter behaller bootraknarna nar statistiken tillkommer)
// VIKTIGT: bootloadern ager de LAGSTA backupregistren (DFU-magi) och
// NOLLAR RCC->RSR — ror aldrig index under 20, och las forra livets
// smulor ALLRA FORST i setup().

constexpr uint32_t BB_MAGIC      = 0x52474631;  // "RGF1" — giltiga smulor
constexpr uint32_t BB_STAT_MAGIC = 0x52474653;  // "RGFS" — giltig driftstatistik
constexpr int      BB_BKP_BAS    = 20;

enum BbFas : uint8_t {
  BB_INGEN    = 0,
  BB_BOOT     = 1,   // i setup()
  BB_DRIFT    = 2,   // normal drift
  BB_TESTLAGE = 3,   // testlage aktivt
  BB_LINJEFEL = 4,   // drift med linjefel
};

static uint16_t bbOrsakBitar   = 0;      // ra RCC-RSR-bitar (oftast 0 — bootloadern nollar)
static bool     bbSmulorOk     = false;  // backupregistren skrivbara?
static bool     bbHadeSmulor   = false;  // forra livet lamnade smulor
static uint8_t  bbForraFas     = 0;
static uint32_t bbForraUptimeS = 0;
static uint32_t bbBootAntal    = 0;
static uint32_t bbOvantatAntal = 0;
static uint32_t bbStarter[3]   = { 0, 0, 0 };  // antal starter per trapphus
static uint32_t bbDrifttidS[3] = { 0, 0, 0 };  // sammanlagd drifttid, sekunder
static bool     bbStatOk       = false;        // statistikregistren giltiga?
static bool     bbForraUtgang[3] = { false, false, false };

static void bbBkpSkriv(int idx, uint32_t v) {
  volatile uint32_t* r = &RTC->BKP0R;
  r[BB_BKP_BAS + idx] = v;
}
static uint32_t bbBkpLas(int idx) {
  volatile uint32_t* r = &RTC->BKP0R;
  return r[BB_BKP_BAS + idx];
}

// ALLRA FORST i setup(): fanga omstartsorsak + forra livets smulor innan
// nagot annat hinner rora RCC-RSR eller backup-domanen.
static void bbTidigFangst() {
  uint32_t rsr = RCC->RSR;
  RCC->RSR |= RCC_RSR_RMVF;                            // nollstall flaggorna
  if (rsr & RCC_RSR_PORRSTF)   bbOrsakBitar |= 0x01;   // spanningspaslag
  if (rsr & RCC_RSR_PINRSTF)   bbOrsakBitar |= 0x02;   // reset-pinnen
  if (rsr & RCC_RSR_BORRSTF)   bbOrsakBitar |= 0x04;   // brownout
  if (rsr & RCC_RSR_SFT1RSTF)  bbOrsakBitar |= 0x08;   // mjukvara
  if (rsr & RCC_RSR_IWDG1RSTF) bbOrsakBitar |= 0x10;   // watchdog!
  if (rsr & RCC_RSR_WWDG1RSTF) bbOrsakBitar |= 0x20;   // window watchdog

  PWR->CR1 |= PWR_CR1_DBP;                             // slapp skrivskyddet
  (void)PWR->CR1;
  bbHadeSmulor = (bbBkpLas(0) == BB_MAGIC);
  if (bbHadeSmulor) {
    bbForraFas     = (uint8_t)bbBkpLas(1);
    bbForraUptimeS = bbBkpLas(2);
    bbBootAntal    = bbBkpLas(3);
    bbOvantatAntal = bbBkpLas(4);
  }
  // Driftstatistiken har egen markering — en enhet som uppgraderas fran
  // aldre firmware behaller darmed bootraknarna och borjar om pa noll har.
  if (bbBkpLas(11) == BB_STAT_MAGIC) {
    for (int i = 0; i < 3; i++) {
      bbStarter[i]   = bbBkpLas(5 + i);
      bbDrifttidS[i] = bbBkpLas(8 + i);
    }
    bbStatOk = true;
  }
}

static const char* bbFasNamn(uint8_t fas) {
  switch (fas) {
    case BB_BOOT:     return "uppstart";
    case BB_DRIFT:    return "drift";
    case BB_TESTLAGE: return "testlage";
    case BB_LINJEFEL: return "drift-med-linjefel";
    default:          return "-";
  }
}

// Omstartsorsak. Bootloadern nollar oftast RSR-bitarna — da harleds orsaken
// ur fasen: fanns driftsmulor hann ingen stanga snyggt = ovantad omstart
// (watchdog, strombortfall eller omflash — kan inte sarskiljas).
static const char* bbOrsakText() {
  if (bbOrsakBitar & 0x10) return "WATCHDOG";
  if (bbOrsakBitar & 0x04) return "brownout";
  if (bbOrsakBitar & 0x01) return "spanningspaslag";
  if (bbOrsakBitar & 0x08) return "mjukvara";
  if (bbOrsakBitar & 0x02) return "reset-pin";
  if (bbHadeSmulor && bbForraFas >= BB_DRIFT) return "OVANTAD (watchdog/strom/omflash?)";
  return "okand (forsta boot eller tom backup-doman)";
}

// Skrivs vid boot, nar en terminal ansluts och nar testlaget aktiveras.
// Drifttid som "3h 20m" — inga flyttal, inget %f.
static void drifttidTillText(uint32_t sekunder, char *buf, size_t n) {
  snprintf(buf, n, "%luh %02lum", (unsigned long)(sekunder / 3600),
           (unsigned long)((sekunder % 3600) / 60));
}

static void bbRapport() {
  char rad[160];
  snprintf(rad, sizeof rad,
           "Svarta ladan: boot #%lu (ovantade: %lu). Forra livet: fas=%s"
           "  uptime=%lus  orsak=%s%s",
           (unsigned long)bbBootAntal, (unsigned long)bbOvantatAntal,
           bbHadeSmulor ? bbFasNamn(bbForraFas) : "-",
           (unsigned long)(bbHadeSmulor ? bbForraUptimeS : 0),
           bbOrsakText(),
           bbSmulorOk ? "" : "  VARNING: backupregister ej skrivbara");
  Serial.println(rad);

  // Nuvarande liv + flaktstatistik. Uptimen har galler INNEVARANDE liv och
  // svarar pa "har den startat om sedan jag var har sist?" utan omstart.
  char t1[16], t2[16], t3[16];
  drifttidTillText(bbDrifttidS[0], t1, sizeof t1);
  drifttidTillText(bbDrifttidS[1], t2, sizeof t2);
  drifttidTillText(bbDrifttidS[2], t3, sizeof t3);
  char rad2[224];
  snprintf(rad2, sizeof rad2,
           "  Detta liv: uptime %lus.  Flaktdrift: TH1 %lu starter / %s,"
           "  TH2 %lu starter / %s,  TH3 %lu starter / %s",
           (unsigned long)(millis() / 1000),
           (unsigned long)bbStarter[0], t1,
           (unsigned long)bbStarter[1], t2,
           (unsigned long)bbStarter[2], t3);
  Serial.println(rad2);
}

// Efter Serial-init: rakna boot, klassa forra livet, nollstall smulorna.
static void bbStart() {
  bbBootAntal++;
  bool ovantat = (bbOrsakBitar & 0x30) ||
                 (bbOrsakBitar == 0 && bbHadeSmulor && bbForraFas >= BB_DRIFT);
  if (ovantat) bbOvantatAntal++;

  bbBkpSkriv(1, BB_BOOT);
  bbBkpSkriv(2, 0);
  bbBkpSkriv(3, bbBootAntal);
  bbBkpSkriv(4, bbOvantatAntal);
  bbBkpSkriv(0, BB_MAGIC);
  bbSmulorOk = (bbBkpLas(0) == BB_MAGIC);

  if (!bbStatOk) {               // forsta starten med statistik — nollstall
    for (int i = 0; i < 3; i++) { bbBkpSkriv(5 + i, 0); bbBkpSkriv(8 + i, 0); }
    bbBkpSkriv(11, BB_STAT_MAGIC);
    bbStatOk = (bbBkpLas(11) == BB_STAT_MAGIC);
  }
  bbRapport();
}

// Brodsmula: skrivs bara vid fasbyte (billigt).
static void bbSattFas(uint8_t fas) {
  static uint8_t aktuell = 0xFF;
  if (fas != aktuell && bbSmulorOk) {
    bbBkpSkriv(1, fas);
    aktuell = fas;
  }
}

// Uptime-stampel, 1 Hz.
static void bbUptimeTick(uint32_t nu) {
  static uint32_t sistMs = 0;
  if (nu - sistMs < 1000) return;
  sistMs = nu;
  if (bbSmulorOk) bbBkpSkriv(2, nu / 1000);
}

// Drift- och startstatistik per trapphus. Rakar pa utgangens VERKLIGA lage,
// sa aven provkorningar i testlaget syns. Helt passiv: funktionen laser bara
// tillstand och skriver backupregister — den kan aldrig paverka styrningen.
static void bbFlaktTick(uint32_t nu, const bool utgang[3]) {
  static uint32_t sistMs = 0;
  bool sekundSlagen = (nu - sistMs >= 1000);
  if (sekundSlagen) sistMs = nu;

  for (int i = 0; i < 3; i++) {
    if (utgang[i] && !bbForraUtgang[i]) {        // flank = ny start
      bbStarter[i]++;
      if (bbStatOk) bbBkpSkriv(5 + i, bbStarter[i]);
    }
    if (sekundSlagen && utgang[i]) {
      bbDrifttidS[i]++;
      if (bbStatOk) bbBkpSkriv(8 + i, bbDrifttidS[i]);
    }
    bbForraUtgang[i] = utgang[i];
  }
}

// ── Hjalpfunktioner ─────────────────────────────────────────────────────────

// Median av ringbufferten: kopiera + insertionssortering (15 element).
static uint16_t beraknaMedian() {
  uint16_t s[MEDIAN_ANTAL];
  for (int i = 0; i < MEDIAN_ANTAL; i++) s[i] = adcRing[i];
  for (int i = 1; i < MEDIAN_ANTAL; i++) {
    uint16_t v = s[i];
    int j = i - 1;
    while (j >= 0 && s[j] > v) { s[j + 1] = s[j]; j--; }
    s[j + 1] = v;
  }
  return s[MEDIAN_ANTAL / 2];
}

// Klassificera en spanning mot nivatabellen. Vald niva = den narmaste som
// ligger inom toleransen (robust aven om tva inmatta nivaer skulle ligga tatt).
static int8_t klassificera(float u) {
  if (u > OPPEN_LINJE_MIN_V)  return KLASS_OPPEN;  // dras mot +24 = avbrott
  if (u < KORTSLUTNING_MAX_V) return KLASS_KORT;   // mot 0 = kortslutning
  int8_t bast = KLASS_OKAND;
  float bastDiff = NIVA_TOLERANS_V;
  for (int8_t i = 0; i < 8; i++) {
    float diff = fabsf(u - NIVA_VOLT[i]);
    if (diff <= bastDiff) { bastDiff = diff; bast = i; }
  }
  return bast;
}

// Formatera volt som "x.yyy" utan flyttals-printf (ej garanterad pa mbed).
static void voltTillText(float v, char *buf, size_t n) {
  if (v < 0.0f) v = 0.0f;
  unsigned mv = (unsigned)(v * 1000.0f + 0.5f);
  snprintf(buf, n, "%u.%03u", mv / 1000, mv % 1000);
}

// Klartext for en knappbitmask: "ingen", "TH1", "TH1+TH3" osv.
static void klassTillText(int8_t klass, char *buf, size_t n) {
  if (klass <= 0) { snprintf(buf, n, "ingen"); return; }
  buf[0] = '\0';
  static const char *NAMN[3] = { "TH1", "TH2", "TH3" };
  for (int i = 0; i < 3; i++) {
    if (klass & (1 << i)) {
      if (buf[0] != '\0') strncat(buf, "+", n - strlen(buf) - 1);
      strncat(buf, NAMN[i], n - strlen(buf) - 1);
    }
  }
}

// ── Loopens delsteg (alla icke-blockerande) ─────────────────────────────────

// Sampla I1 var 2:a ms och uppdatera medianvardet.
static void sampelTick(uint32_t nu) {
  if (nu - senasteSampelMs < SAMPEL_INTERVALL_MS) return;
  senasteSampelMs = nu;
  senasteAdc = (uint16_t)analogRead(PIN_SLINGA);
  adcRing[ringPos] = senasteAdc;
  ringPos = (ringPos + 1) % MEDIAN_ANTAL;
  medianAdc  = beraknaMedian();
  medianVolt = (float)medianAdc * ADC_FULLSKALA_V / 4095.0f;
}

// Knapplogik: en ny klass maste sta stabil i KLASS_STABIL_MS innan den galler.
// Dodzonen mellan nivaerna ger hysteres — dar behaller vi gallande klass.
static void klassTick(uint32_t nu, int8_t raKlass) {
  if (raKlass < 0) {                 // fel eller dodzon paverkar inte knapplaget
    kandidatKlass = aktivKlass;
    return;
  }
  if (raKlass != kandidatKlass) {
    kandidatKlass = raKlass;
    kandidatSedanMs = nu;
  } else if (kandidatKlass != aktivKlass &&
             nu - kandidatSedanMs >= KLASS_STABIL_MS) {
    aktivKlass = kandidatKlass;
  }
}

// Linjeovervakning: fel maste sta stabilt i 2 s for att galla,
// och linjen maste vara frisk i 10 s for automatisk atergang.
static void linjefelTick(uint32_t nu, int8_t raKlass) {
  bool arFel    = (raKlass == KLASS_OPPEN || raKlass == KLASS_KORT);
  bool arGiltig = (raKlass >= 0);

  if (arFel) {
    if (!felPagar) { felPagar = true; felStartMs = nu; }
    senasteFelTyp = raKlass;
  } else {
    felPagar = false;
  }

  if (arGiltig) {
    if (!friskPagar) { friskPagar = true; friskStartMs = nu; }
  } else {
    friskPagar = false;
  }

  if (!linjefel && felPagar && nu - felStartMs >= LINJEFEL_STABIL_MS) {
    linjefel = true;
  }
  // Feltypen foljer senaste felband aven under pagaende fel (ett fel kan
  // byta karaktar, t.ex. kortslutning under omkoppling → avbrott).
  if (linjefel && felPagar) {
    linjefelTyp = senasteFelTyp;
  }
  if (linjefel && friskPagar && nu - friskStartMs >= LINJE_FRISK_MS) {
    linjefel = false;
  }
}

// Flaktreläerna foljer bitarna for aktiverade knappar — utom vid linjefel,
// da laget fryser.
static void flaktTick() {
  if (!linjefel) {
    for (int i = 0; i < 3; i++) flaktPa[i] = (aktivKlass >> i) & 1;
  }
  for (int i = 0; i < 3; i++) {
    digitalWrite(PIN_FLAKT[i], flaktPa[i] ? HIGH : LOW);
  }
}

// Statisk friskhetssignal till CRM-91H: D3 SLUTEN = allt friskt, oppen vid
// linjefel. Hanger programmet startar IWDG om Optan och D3 faller under
// omstarten; ar Optan dod ar D3 oppen — CRM-91H faller efter ~30 s → larm.
// Inga relaklick i normal drift (v3.1 och aldre pulsade var 10:e minut).
static void friskSignalTick() {
  digitalWrite(PIN_FRISKSIGNAL, linjefel ? LOW : HIGH);
}

// Testlage: styr utgangarna direkt. -1 = alla av, 0..3 = endast den utgangen.
static void testUtgangTick() {
  for (int i = 0; i < 3; i++) {
    digitalWrite(PIN_FLAKT[i], (testUtgang == i) ? HIGH : LOW);
  }
  digitalWrite(PIN_FRISKSIGNAL, (testUtgang == 3) ? HIGH : LOW);
}

// Vaxla testlage. Vid atergang sluter friskSignalTick D3 direkt igen.
// Vid aktivering skrivs svarta ladans rapport — teknikern ar ju pa plats.
static void vaxlaTestlage(uint32_t nu) {
  testlage = !testlage;
  if (testlage) {
    testUtgang = -1;                 // borja med alla utgangar av
    testSenasteTryckMs = nu;
    Serial.println(">> TESTLAGE PA — kort tryck stegar D0→D1→D2→D3→alla av");
    bbRapport();
  } else {
    Serial.println(">> TESTLAGE AV — ordinarie styrning ateraktiverad");
  }
}

// USER-knappen: avstudsning + kort/langt tryck.
// Langt tryck (>=2 s) vaxlar testlage. Kort tryck stegar utgang i testlage.
static void knappTick(uint32_t nu) {
  bool ra = (digitalRead(BTN_USER) == LOW);  // aktiv lag
  if (ra != knappRa) { knappRa = ra; knappRaSedanMs = nu; }
  if (nu - knappRaSedanMs < KNAPP_DEBOUNCE_MS) return;

  if (knappRa != knappStabil) {
    knappStabil = knappRa;
    if (knappStabil) {               // nedtryckning
      knappNerMs = nu;
      langtTryckHanterat = false;
    } else if (!langtTryckHanterat) { // slappt fore langtrycksgransen = kort tryck
      if (testlage) {
        testUtgang = (testUtgang >= 3) ? -1 : (int8_t)(testUtgang + 1);
        testSenasteTryckMs = nu;
      }
    }
  }

  if (knappStabil && !langtTryckHanterat &&
      nu - knappNerMs >= KNAPP_LANGT_TRYCK_MS) {
    langtTryckHanterat = true;
    vaxlaTestlage(nu);
  }

  // Automatisk atergang om testlaget glomts kvar
  if (testlage && nu - testSenasteTryckMs >= TESTLAGE_TIMEOUT_MS) {
    vaxlaTestlage(nu);
  }
}

// Lysdioder. Flakt-LED speglar respektive rela (aven i testlage).
// LED_D3 speglar D3-utgangen. USER-LED: hjartslag (kort blink varje sekund),
// snabb blink i testlage. Rod LED blinkar vid linjefel (langsamt = oppen,
// snabbt = kort) — da pausas hjartslaget sa felfargen ar entydig aven om
// lysdioderna delar RGB-paket.
static void ledTick(uint32_t nu) {
  for (int i = 0; i < 3; i++) {
    bool pa = testlage ? (testUtgang == i) : flaktPa[i];
    digitalWrite(PIN_LED_FLAKT[i], pa ? HIGH : LOW);
  }
  bool d3 = testlage ? (testUtgang == 3) : !linjefel;
  digitalWrite(PIN_LED_PULS, d3 ? HIGH : LOW);

  bool hjarta;
  if (testlage) {
    hjarta = ((nu / TESTBLINK_MS) & 1) == 0;         // snabb blink
  } else if (linjefel) {
    hjarta = false;                                   // ge rod LED foretrade
  } else {
    hjarta = (nu % HJARTSLAG_PERIOD_MS) < HJARTSLAG_LANGD_MS;
  }
  for (int i = 0; i < 2; i++) {
    digitalWrite(PIN_LED_HJARTA[i], hjarta ? HIGH : LOW);
  }

  if (linjefel) {
    uint32_t halvperiod = (linjefelTyp == KLASS_KORT) ? FELBLINK_KORT_MS
                                                      : FELBLINK_OPPEN_MS;
    digitalWrite(PIN_LED_FEL, ((nu / halvperiod) & 1) ? LOW : HIGH);
  } else {
    digitalWrite(PIN_LED_FEL, LOW);
  }
}

// Driftsattningsutskrift, 1 Hz. Anvands for att mata in nivatabellen.
static void statusTick(uint32_t nu) {
  if (nu - senasteStatusMs < STATUS_INTERVALL_MS) return;
  senasteStatusMs = nu;

  char volt[12];
  voltTillText(medianVolt, volt, sizeof volt);
  char komb[16];
  klassTillText(aktivKlass, komb, sizeof komb);
  const char *linje = "OK";
  if (linjefel) {
    linje = (linjefelTyp == KLASS_KORT) ? "KORTSLUTNING" : "OPPEN LINJE";
  }
  char lage[12];
  if (testlage) {
    if (testUtgang < 0) snprintf(lage, sizeof lage, "TEST(av)");
    else                snprintf(lage, sizeof lage, "TEST(D%d)", testUtgang);
  } else {
    snprintf(lage, sizeof lage, "NORMAL");
  }

  char rad[240];
  snprintf(rad, sizeof rad,
           "ADC=%4u (median %4u)  U=%s V  knappar=0b%d%d%d (%s)  linje=%s"
           "  lage=%s  flakt: TH1=%s TH2=%s TH3=%s  boot=%lu ovantade=%lu",
           senasteAdc, medianAdc, volt,
           (aktivKlass >> 2) & 1, (aktivKlass >> 1) & 1, aktivKlass & 1, komb,
           linje, lage,
           flaktPa[0] ? "TILL" : "FRAN",
           flaktPa[1] ? "TILL" : "FRAN",
           flaktPa[2] ? "TILL" : "FRAN",
           (unsigned long)bbBootAntal, (unsigned long)bbOvantatAntal);
  Serial.println(rad);
}

static void skrivBanner() {
  Serial.println();
  Serial.print(FIRMWARE_NAMN);
  Serial.print(" ");
  Serial.print(FIRMWARE_NIVA);
  Serial.print(" v");
  Serial.print(FIRMWARE_VERSION);
  Serial.print("  (byggd ");
  Serial.print(__DATE__);
  Serial.print(" ");
  Serial.print(__TIME__);
  Serial.println(")");
}

// Nar en terminal ansluts (DTR satt) skrivs banner + svarta ladans rapport,
// sa att omstartshistoriken kan lasas utan att starta om Optan eller
// aktivera testlaget (som stanger av flaktarna).
static bool     terminalVarAnsluten = false;
static bool     terminalRapportVantar = false;
static uint32_t terminalAnslotMs = 0;

static void terminalTick(uint32_t nu) {
  // _SerialUSB.connected() (DTR satt och USB konfigurerad). Inte `if (Serial)`
  // — den gor delay(1) — och inte Serial.dtr(), som INTE nollstalls nar
  // kabeln dras ur (da missas flanken vid nasta anslutning).
  bool ansluten = _SerialUSB.connected();
  if (ansluten && !terminalVarAnsluten) {
    terminalRapportVantar = true;
    terminalAnslotMs = nu;
  }
  if (!ansluten) terminalRapportVantar = false;
  terminalVarAnsluten = ansluten;

  if (terminalRapportVantar && nu - terminalAnslotMs >= TERMINAL_VANTA_MS) {
    terminalRapportVantar = false;
    skrivBanner();
    bbRapport();
  }
}

// ── setup / loop ────────────────────────────────────────────────────────────

void setup() {
  // Svarta ladan ALLRA FORST: fanga omstartsorsak och forra livets smulor
  // innan nagot annat ror RCC-RSR eller backup-domanen.
  bbTidigFangst();

  // Utgangar forst, i sakert lage (allt av).
  for (int i = 0; i < 3; i++) {
    pinMode(PIN_FLAKT[i], OUTPUT);
    digitalWrite(PIN_FLAKT[i], LOW);
    pinMode(PIN_LED_FLAKT[i], OUTPUT);
    digitalWrite(PIN_LED_FLAKT[i], LOW);
  }
  pinMode(PIN_FRISKSIGNAL, OUTPUT);
  digitalWrite(PIN_FRISKSIGNAL, LOW);  // sluts av friskSignalTick i forsta loopvarvet
  pinMode(PIN_LED_PULS, OUTPUT);
  digitalWrite(PIN_LED_PULS, LOW);
  pinMode(PIN_LED_FEL, OUTPUT);
  digitalWrite(PIN_LED_FEL, LOW);
  for (int i = 0; i < 2; i++) {
    pinMode(PIN_LED_HJARTA[i], OUTPUT);
    digitalWrite(PIN_LED_HJARTA[i], LOW);
  }
  pinMode(BTN_USER, INPUT);

  // 12-bit ADC (0-4095). Default ar 10-bit.
  analogReadResolution(12);

  // Vanta pa USB-serieport max 2 s — enheten ska starta aven utan dator.
  Serial.begin(115200);
  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 2000) { /* vanta kort */ }

  skrivBanner();
  Serial.println("Seriekedja (v3): index=bitmask AKTIVERADE knappar, bit0=TH1 bit1=TH2 bit2=TH3");
  for (int i = 0; i < 8; i++) {
    char volt[12], namn[16], rad[48];
    voltTillText(NIVA_VOLT[i], volt, sizeof volt);
    klassTillText((int8_t)i, namn, sizeof namn);
    snprintf(rad, sizeof rad, "  [%d] %s V  (%s)", i, volt, namn);
    Serial.println(rad);
  }

  // Svarta ladan: rakna boot, klassa forra livet, rapportera pa serieporten.
  bbStart();

  // Kort LED-svep som startkvitto (delay ar OK har — bara i setup).
  constexpr int SVEP[4] = { LED_D0, LED_D1, LED_D2, LED_D3 };
  for (int i = 0; i < 4; i++) { digitalWrite(SVEP[i], HIGH); delay(80); }
  for (int i = 3; i >= 0; i--) { digitalWrite(SVEP[i], LOW);  delay(80); }

  // Fyll medianbufferten med en forsta avlasning sa klassificeringen
  // inte startar pa nollor.
  uint16_t start = (uint16_t)analogRead(PIN_SLINGA);
  for (int i = 0; i < MEDIAN_ANTAL; i++) adcRing[i] = start;
  medianAdc  = start;
  medianVolt = (float)start * ADC_FULLSKALA_V / 4095.0f;

  // Intern hardvaruwatchdog: hanger programmet startar Optan om efter 8 s.
  // Under omstarten faller D3-friskhetssignalen — kommer enheten inte
  // tillbaka inom CRM-tiden (~30 s) tands larmlampan.
  mbed::Watchdog::get_instance().start(IWDG_TIMEOUT_MS);

  Serial.println("Start klar - driftsattningsutskrift 1 Hz foljer.");

  // Var terminalen redan ansluten vid boot har rapporten just skrivits —
  // skriv den inte en gang till i forsta loopvarvet.
  terminalVarAnsluten = _SerialUSB.connected();
}

void loop() {
  uint32_t nu = millis();
  mbed::Watchdog::get_instance().kick();

  sampelTick(nu);
  int8_t raKlass = klassificera(medianVolt);
  klassTick(nu, raKlass);
  linjefelTick(nu, raKlass);
  knappTick(nu);
  if (testlage) {
    testUtgangTick();  // testlaget ager utgangarna helt
  } else {
    flaktTick();
    friskSignalTick();
  }
  bool utgang[3];
  for (int i = 0; i < 3; i++) {
    utgang[i] = testlage ? (testUtgang == i) : flaktPa[i];
  }
  bbFlaktTick(nu, utgang);
  bbSattFas(testlage ? BB_TESTLAGE : (linjefel ? BB_LINJEFEL : BB_DRIFT));
  bbUptimeTick(nu);
  ledTick(nu);
  terminalTick(nu);
  statusTick(nu);
}
