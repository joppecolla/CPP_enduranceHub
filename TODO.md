## Hierin staan de to-do's van dit project

## Volgende keer (stand 15/12/2026)
Klaar sinds de vorige lijst: Eigen + Critical Speed + Riegel (58, 53), voorspelvak in de simulatortab, demo-modus (`DataLocation`, `DemoDataGenerator`, balk, persoonlijke data uit git), `IntervalsParser` met test en README (60). Alle 12 tests slagen.

In deze volgorde:
1. [x] **UML bijwerken (vereiste 1)**: in de README bij "Models & engines" `DataLocation` (+ `DataLocationInfo`), `DemoDataGenerator` (+ `DemoData`) en `IntervalsParser` toevoegen, met pijlen: opslagklassen gebruiken `DataLocation`, `DemoDataGenerator` gebruikt `HardwareSyncStorage` en `GearPrStorage`, `HardwareSyncTab` gebruikt `IntervalsParser`. Daarna de "How the UI uses the models"-zin bijwerken. Eigen branch, dan een pull request.
2. [x] **Je echte sync nog eens testen** (Hardware & Sync, met je sleutel) sinds de parser verhuisd is, en kijken of de gele DEMO-balk weg is bij je eigen data.
3. [x] **Stylesheet opruimen**: klaar. Alle `setStyleSheet`-aanroepen in de UI zijn weg (enkel `app.setStyleSheet` in `main.cpp` blijft); de opmaak staat in `GarminUiHelper::appStyleSheet()` via eigenschappen en `setTone`, de navigatieknoppen gebruiken `:checked`, en de stylesheet wordt maar één keer toegepast. Ook het afgeknipte datumveld in de workout-editor is opgelost (eigen padding voor `QDateEdit`).
4. [x] **Body Battery-balk gerepareerd** (vulling is nu een deel van de balk in plaats van een vaste breedte van 260 px). Geen bug-ticket voor vereiste 54: dat telt enkel als iemand anders het ticket maakt.
5. [x] **Vereiste 55: bug melden bij een ander project: klaar** (issue #1 bij FitnessQuest, link in de README onder "Bug reported on another project"). Oude opdracht:  Zoek een echt probleem in een open-sourceproject dat je zelf gebruikt (controleer eerst of het al gemeld is, geef stappen, verwacht en werkelijk gedrag en de versie), maak het issue zelf aan en zet `Vereiste 55: report a bug ticket on another project` met de link in de README bij "Solved bug tickets".
6. [ ] **Optioneel: weken in Opbouw & Weer koppelen aan gesynchroniseerde activiteiten.** Na een sync deelt de app de opgehaalde activiteiten zelf in weken in (afstand en gemiddeld tempo/hartslag per week uit de echte data). Het weer blijft handmatig: jij voegt het zelf toe per week. Idee: een functie in `src/engines` of `src/models` die een lijst `RunActivity` per ISO-week groepeert en een `BuildWeek` teruggeeft (testbaar zonder UI; eerst een falende test), daarna een knop 'Weken uit sync vullen' in `BuildWeatherTab` die bestaande weken niet overschrijft en het weerveld van een bestaande week laat staan. Let op: in demo-modus bestaan de activiteiten ook (data/demo), dus het werkt daar ook.
7. [ ] **Extra: TFT-scherm op het PSoC-bord** (scherm 1 tot 3 met `WORKOUT`/`RECOVERY`, zie "Vereiste 59: PSoC koppelen via UART" verderop).
8. [ ] **Optioneel, als er tijd over is:** 57 (OpenGL / 3D-hoogteprofiel), weer en wedstrijdvoorspelling met Open-Meteo, voorbeeldworkouts en een bouwplan in de demo-data (nu leeg), melding bij "Haal wellness uit sync" zichtbaarder maken.
9. [ ] **Oude branches opruimen** (lokaal en op GitHub): bekijk met `git branch -a` welke gemergede branches je niet meer nodig hebt. Lokaal verwijderen met `git branch -d <naam>` (veilig: weigert als iets niet gemerged is), op GitHub met `git push origin --delete <naam>` of de prullenbak bij de gemergede PR. Verwijder nooit `main`.
10. [ ] **Fase 4 (de laatste 2-3 dagen, geen nieuwe functies):** verse `git clone`, bouwen volgens de README, de app starten (hij moet in demo-modus openen), elke tab openen, `ctest`, Ctrl+F op elke `Vereiste X:`, controleren dat `main` de laatste commit heeft en dat er geen sleutels of `build/` in git staan.

Bekende beperkingen van de demo-modus (staan ook in de README): de gele balk blijft na een echte sync staan tot je de app herstart; de demo-map wordt bij elk opstarten vernieuwd, dus wijzigingen daarin gaan verloren.

Git-herinnering: elke taak op een eigen branch, rode test in commit 1 en code in commit 2, daarna een pull request. Na het mergen `git switch main` en `git pull --no-rebase --no-edit`. `data/synced_*.txt` nooit committen (ze staan nu in `.gitignore`).

## Planning tot de eindinzending 
Voorstel, van zeker naar optioneel. Alles wat niet af is, valt in de laatste fase af.

| Wanneer | Wat | Vereisten |
|---|---|---|
| **Fase 1: nu, deze week** | Tests uitbreiden en `Vereiste 53` in de tests zetten (testen voor `WorkoutPlan` + `WorkoutStorage`). Voorbeelddata in `data/workouts.txt`. | 53, README |
| **Fase 2: kerstvakantie** | Eén echte TDD-ronde bij de formules (test eerst, aparte commit). Start-tab met eigen workouts en `workoutsChanged()`. Bug melden bij een ander project. **Demo-modus met dummy data** (zodat de docent de app zonder API-sleutel kan gebruiken). Bord en protocol vastleggen en de UART-verbinding met de PSoC testen (*Qt Serial Port* installeren). | 53, 55, 52, 59, 19, 20 |
| **Fase 3: eerste week januari** | PSoC afwerken: firmware in `firmware/psoc/` op GitHub, klasse `PsocLink` in de app (LED/LCD volgt de gereedheidsscore). Eventueel een externe bibliotheek. Stylesheet-opruiming en datumveld. Zorgen voor commits verspreid over de dagen. | 59, 58, 18 |
| **Fase 4: laatste 2-3 dagen** | **Geen nieuwe functies meer.** Verse `git clone`, bouwen volgens de README, elke tab openen, `ctest`, Ctrl+F op elke `Vereiste X:`, controleren dat `main` op GitHub de laatste commit heeft en dat er geen sleutels of `build/` in git staan. | 11-20 |

## Overzicht van alle vereisten
Rood = niet aanduiden in de code. Groen = aanduiden in de README.

| Vereisten | Stand | Nog te doen |
|---|---|---|
| **1** UML (groen, README) | Klaar | Bijwerken als er klassen bijkomen (bv. `PsocLink`) |
| **2-9** OOP-basis | Klaar | - |
| **10** (rood) | - | - |
| **11, 12, 14-19** (rood) | - | Fase 4 controleren: main schoon, geen globals, nette code, aparte headers, compileert, werkt, commits (18: ongeveer wekelijks), juiste bestanden op git (19) |
| **13** header guards | Klaar | - |
| **20** bouwinstructies (groen, README) | Klaar | Opnieuw testen op een schone pc in fase 4. Aanpassen zodra er een nieuwe Qt-module bij komt (*Serial Port*), en de demo-modus en de PSoC-firmware erin uitleggen |
| **21-35** OOP | **Alles klaar, geen OOP meer te doen** | - |
| **36-50** C++ | Klaar | - |
| **51** Qt-klasse | Klaar | Eventueel een tweede, bv. `PsocLink` |
| **52** signals/slots | Klaar | Mooi extra voorbeeld: `workoutsChanged()` en een signal van `PsocLink` |
| **53** TDD | **Klaar** (tests voor zones, readiness, workoutstorage, workoutplan, psocprotocol, psoclink, racesimulator (Riegel), performancemodel (Critical Speed), demodata, datalocation, intervalsparser, wellness; echte rood-groen-rondes: bug #6, PSoC-protocol, Riegel, Critical Speed, DemoDataGenerator, DataLocation, IntervalsParser) | Doorlopend nieuwe tests aan `tests/CMakeLists.txt` toevoegen |
| **54** bug-ticket (groen, README) | Klaar | Optioneel een derde ticket |
| **55** bug melden bij ander project (groen, README) | **Klaar** | Issue aanmaken bij een ander open-sourceproject, link met `Vereiste 55: ...` in de README |
| **56** GUI | Klaar | - |
| **57** OpenGL / 3D | **Klaar** (3D-weeroppervlak in de simulatortab: `WeatherSurface` met tests, `SurfaceWidget3D` met OpenGL, README-sectie) | Optioneel: een 3D-weergave van een route als er tijd over is |
| **58** externe bibliotheek (niet Qt) | **Klaar** (Eigen 3.4.0 in `third_party/eigen`, gewogen kleinste-kwadratenfit met QR in `PerformanceModel`, voorspelvak in de simulatortab, README-sectie) | - |
| **59** hardware (UART, BT, ...) | **Klaar** (PSoC 6 via UART: protocol, `PsocLink`, firmware met RGB-LED en knop, kaart in de app, README) | Optioneel: TFT-scherm met scherm 1 tot 3 (`WORKOUT`/`RECOVERY`), UML bijwerken met `PsocLink` en `PsocPanel` |
| **60** nice extra | **Klaar** | Intervals.icu-synchronisatie, `IntervalsParser` met test zonder sleutel, README-sectie en demo-modus |

### Open vereisten (afvinklijst)
- [ ] **Vereiste 53: TDD (2,25 p)** *(grotendeels klaar; nog één ronde bij de formules)*
  - [x] `// Vereiste 53: test-driven development (= written test plan or unit tests)` met uitleg bovenaan `tests/test_zones.cpp` en `tests/test_readiness.cpp`
  - [x] Tests voor `WorkoutPlan` (`tests/test_workoutplan.cpp`): `toWorkout()` geeft `IntervalWorkout` bij een stap in zone 4-5 en anders `LsdWorkout`; `operator==` herkent een wijziging; `displayName()`. Eerlijk vermelden dat ze achteraf geschreven zijn
  - [x] Tests voor `WorkoutStorage` (`tests/test_workoutstorage.cpp`): opslaan, inladen en vergelijken met een tijdelijk pad; een ontbrekend bestand geeft een lege lijst; een kapotte regel wordt overgeslagen
  - [x] Echte TDD-ronde bij de formules (Riegel en Critical Speed gedaan): **commit 1** met de falende test, **commit 2** met de code (zie "Berekeningen onderbouwen"). Er zijn al twee echte rood-groen-rondes: bug #6 (`test_wellness.cpp`) en het PSoC-protocol (`test_psocprotocol.cpp`); deze derde is voor de formules zelf
  - [x] Elke nieuwe test toevoegen aan `tests/CMakeLists.txt` (doorlopend: 7 tests, alle slagen) en draaien met `ctest --test-dir build --output-on-failure`
- [x] **Vereiste 55: bug melden bij een ander project (2,25 p, README)**: klaar, issue #1 bij FitnessQuest
  - [x] Een open-sourceproject kiezen, de bug nalezen en reproduceren, en een duidelijk issue aanmaken
  - [x] Link in de README zetten met `Vereiste 55: report a bug ticket on another project`
- [x] **Vereiste 59: hardware (2,25 p)**: klaar (zie hieronder). Nog optioneel: het TFT-scherm
- [x] **Vereiste 1: UML bijwerken met `PsocProtocol`, `PsocLink`, `PsocPanel` en `PerformanceModel`**
- [x] **Vereiste 58: externe bibliotheek, niet Qt (2,25 p)**: klaar met Eigen (`third_party/eigen`, `PerformanceModel`, README-sectie)
  - [ ] Een bibliotheek kiezen die echt iets doet in de app (niet enkel opgenomen om op te nemen). Ideeën: een rekenbibliotheek (bv. Eigen of een kleine statistiekbibliotheek) voor de formules/regressie, een bibliotheek voor GPX/geodata bij de routes, of een testframework (doctest/Catch2) voor `tests/`. Eerst in de docx nalezen of een testframework telt.
  - [ ] Opnemen in `CMakeLists.txt`: liefst als header-only bestand in de repo (bv. `third_party/`) of via `FetchContent`; de bouw moet nog steeds van nul werken op een schone pc
  - [ ] `// Vereiste 58: ...` met de exacte tekst uit de docx bij het gebruik, plus uitleg waarvoor ze dient
  - [ ] Bouwinstructies in de README aanpassen en de licentie van de bibliotheek vermelden
- [x] **Vereiste 57: OpenGL / 3D (2,25 p)**: klaar. 3D-weeroppervlak in de wedstrijdsimulator (`WeatherSurface` in `src/engines` met `tests/test_weathersurface.cpp`, `SurfaceWidget3D` met `QOpenGLWidget` in `src/ui`), `// Vereiste 57: usage of OpenGL or other 3D engine` in `surfacewidget3d.cpp`, README-sectie en UML.
  - [ ] Zelf nog bekijken in de app: simulatortab, onderaan de kaart "3D-weeroppervlak"; slepen draait, scrollen zoomt, het bolletje volgt temperatuur en wind
  - [ ] Optioneel later: 3D-hoogteprofiel van een route (vraagt hoogtepunten per route, nu worden enkel totalen bewaard)
- [ ] **Demo-modus & dummy data voor de docent** *(fase 2)*: plan staat hieronder (8 stappen, begint met een rode test)
- [ ] **Vereiste 1: UML bijwerken** zodra er klassen bijkomen (bv. `PsocLink`) *(telkens)*
- [ ] **Vereiste 18: commits verspreid over de dagen** *(doorlopend)*; geen drie commits in dezelfde minuut

### Vereiste 59: PSoC (of PYNQ) koppelen via UART
De opgave eist een bord van school (PYNQ of PSoC). Gekozen: **PSoC**. De app stuurt de gereedheidsscore; het bord toont ze met een LED en/of het LCD.
- [ ] **Bord en mogelijkheden vastleggen**
  - Bord: **PSoC 6 WiFi-BT** (gekozen), tool waarschijnlijk ModusToolbox. Het bord heeft een LCD. Nog uitzoeken: welk scherm precies (staat er een uitbreidingsbordje op, bv. een TFT- of e-paper-shield?) en welke tekst-/grafische bibliotheek daarvoor nodig is. Een klein tekstscherm is simpel, een kleurenscherm vraagt meer werk.
  - Bij dit soort borden staat de seriële poort via de USB-kabel (KitProg) als COM-poort in Windows (zie Apparaatbeheer).
- [ ] **Werkvolgorde: eerst de LED, daarna het scherm** (zo heb je altijd iets werkends)
  - **Mijlpaal 1: LED.** `READY:<score>` sturen, LED aan bij score >= 70. Bewijst dat de seriële verbinding werkt.
  - **Mijlpaal 2: scherm 1** (gereedheid), dan scherm 2 en 3. De LED blijft als snelle statusindicator.
- [ ] **Protocol vastleggen (één regel per bericht, 115200 baud, 8N1)**
  - App naar bord: `READY:<0-100>\n` (de score van `ReadinessEngine`), `WORKOUT:<naam>|<minuten>|<ok of niet>\n` en `RECOVERY:<slaap>|<hrv>|<bodybattery>\n`.
  - Bord naar app: `ACK:<score>\n`, zodat de app ziet dat het bord het echt ontving (bewijs van twee-weg-communicatie), en `BTN\n` wanneer de knop op het bord ingedrukt wordt.
  - Hou het klein: hoe minder je verzint, hoe makkelijker je het kunt uitleggen en documenteren.
- [ ] **Wat het scherm toont** (de knop op het bord wisselt tussen de schermen)
  - **Scherm 1: gereedheid.** De score groot (bv. "82"), de status eronder ("OPTIMAL / READY", "MODERATE" of "RECOVER") en een kleur of balk: groen vanaf 70, oranje bij 45-69, rood eronder. Zelfde logica als de meter op de Start-tab (`ReadinessGauge`).
  - **Scherm 2: vandaag.** De naam van de geplande workout (bv. "11/12 Tempoduurloop"), de geschatte duur in minuten, en het resultaat van de back-to-back-check ("OK" of "TE ZWAAR"). Komt uit de Start-tab (`TodayTab::onEvaluateBackToBack`) en de workout-bouwer.
  - **Scherm 3: herstel (optioneel).** Drie korte regels: slaapscore, HRV en Body Battery, uit de gesynchroniseerde of demo-data.
  - **Knop op het bord:** wisselt van scherm en stuurt `BTN` terug naar de app. De app kan daar iets mee doen (bv. de statusbalk melden "knop ingedrukt"), zodat de communicatie echt twee kanten op gaat.
- [ ] **Firmware schrijven en op GitHub zetten**
  - Map `firmware/psoc/` met de zelfgeschreven broncode (`main.c`, UART-lezen, LED/LCD) en een `README` met hoe je ze bouwt en op het bord zet. Geen gegenereerde bestanden en geen buildmap mee committen (`.gitignore` aanvullen).
  - De docent moet de code kunnen lezen en bouwen, ook zonder het bord.
- [ ] **Klasse `PsocLink` in de app met *Qt Serial Port* (`QSerialPort`)**
  - Qt-module *Serial Port* installeren via de Qt Maintenance Tool (staat nu niet op deze pc); in `CMakeLists.txt` `find_package(Qt6 ... SerialPort)` en `Qt6::SerialPort`.
  - Poortkeuze (lijst met COM-poorten) in de tab Hardware & Sync, knop verbinden/loskoppelen, `READY:<score>` sturen wanneer de gereedheid verandert, `ACK` terug lezen en tonen.
  - Zonder bord moet de app gewoon werken, met een duidelijke melding "geen bord verbonden".
- [ ] **Aanduiden en documenteren**
  - `// Vereiste 59: project that communicates (e.g. UART, BT) with hardware` met uitleg (welk bord, UART, baudrate, welk bericht) bij de plek in `PsocLink` waar de poort geopend en gelezen wordt.
  - README: bord, protocol, bedrading/USB, en dat de app zonder bord werkt; klasse toevoegen aan het UML-diagram.
- [ ] **Niet vergeten:** de communicatie testen zonder bord is lastig, dus liever vroeg proberen op school of thuis met het echte bord.

### Demo-modus & dummy data (zodat de docent de app kan gebruiken zonder jouw API-sleutel)

**Wat ik vastgesteld heb in de code (bepaalt het plan):**
- De app leest vier soorten gegevens uit `data/`: `synced_*.txt` (activiteiten, routes, wellness), `gear_pr_data.txt` (records), `workouts.txt` en `build_weather_data.txt`. Alle vijf de opslagklassen bepalen die map zelf (`resolveProjectRootDir()` staat drie keer gekopieerd). `sleep_history.csv` staat in AppData (niet in `data/`); het bestand `data/sleep_history.csv` in git wordt dus niet gebruikt en bevat wel jouw gegevens.
- **Vaste demo-bestanden met vaste datums werken niet:** `findSleepForDay` en `last7Days` zoeken op *vandaag*. Een docent die de app in januari opent, zou bij vaste datums van december een lege weekgrafiek en "geen slaapdata van vandaag" zien. De demo-data moet dus door code gemaakt worden, met datums ten opzichte van vandaag.
- Jouw echte data staat nu in git (`synced_*.txt`, `gear_pr_data.txt` met je records, activiteitsnamen met "Hasselt").

**Ontwerp (geen globale variabele, opslagklassen blijven statisch):**
- Nieuwe klasse `DataLocation` (in `src/models/`): `dataDir()` geeft `data/` als daar echte data staat (`synced_wellness.txt` bestaat), anders `data/demo/`. Een omgevingsvariabele `ENDURANCEHUB_DATA_DIR` of het startargument `--demo` (in `main.cpp`, via `qputenv`) dwingt demo af. `isDemo()` zegt of demo-data gebruikt wordt. De vijf opslagklassen vragen hun map aan `DataLocation` in plaats van elk een eigen kopie van `resolveProjectRootDir()` te hebben (dat is meteen een opruiming voor vereiste 15/17).
- Nieuwe klasse `DemoDataGenerator` (in `src/models/`): `generate(const QDate& today)` maakt verzonnen maar realistische gegevens: 14 dagen wellness (slaap 60-92, HRV 40-65, Body Battery), 8 activiteiten met neutrale titels ("Duurloop 12 km", geen plaatsnamen), 4 routes, 4 records (5 km, 10 km, halve marathon, marathon) voor het voorspelvak, 2 voorbeeldworkouts, 4 weken bouwplan. Zelfde `today` geeft altijd dezelfde data (vast patroon, geen willekeur), zodat het testbaar is. `writeTo(dir)` schrijft ze in het gewone formaat van de echte bestanden.
- Automatisch bij het opstarten: staat er geen echte data, dan maakt de app `data/demo/` aan (genegeerd in git) en gebruikt die. Zo werkt een verse `git clone` meteen, zonder knop of sleutel.
- Duidelijk tonen: een gekleurde balk "DEMO-DATA: verzonnen gegevens, geen echte trainingen" bovenaan `MainWindow` als `DataLocation::isDemo()`, plus de herkenbare kolom `demo` bij slaapdata. Demo en echt worden nooit gemengd, omdat er één map tegelijk gebruikt wordt.
- De Intervals.icu-sync blijft werken voor wie een eigen sleutel invult. Een sync schrijft nooit naar `data/demo/`: na een geslaagde sync met een eigen sleutel staat er echte data in `data/` en gebruikt de app die. Dat moet in de README staan.

**Stappen (elk in een eigen commit, test-eerst waar het kan, vereiste 53):**
- [x] **1. Rode test voor `DemoDataGenerator`** (`tests/test_demodata.cpp`): met vaste datum 2026-01-20 verwacht ik 14 wellnessregels van 2026-01-07 t/m 2026-01-20, een slaapscore tussen 0 en 100 per regel, vandaag heeft slaapdata (`findSleepForDay` vindt hem), 4 records met stijgende tijden bij stijgende afstand, dezelfde invoer geeft dezelfde uitvoer, en geen enkele titel bevat "Hasselt". Stub, test faalt, commit.
- [x] **2. `DemoDataGenerator` implementeren** (groen, aparte commit). Daarna een test dat de gegenereerde records door `PerformanceModel::predictFromRecords` een geldige voorspelling geven (dus het voorspelvak werkt ook met demo-data).
- [x] **3. `DataLocation` + opslagklassen ombouwen**, met test: env-variabele wint, ontbrekende `synced_wellness.txt` geeft `data/demo/`, bestaande geeft `data/`. De drie gekopieerde `resolveProjectRootDir()`-functies verdwijnen.
- [x] **4. Opstartlogica en melding:** `main.cpp` (`--demo`), demo-map aanmaken, balk "DEMO-DATA" in `MainWindow`, melding in Hardware & Sync.
- [ ] **5. Echte data uit git halen** (pas nu): `git rm --cached` voor `data/synced_*.txt`, `data/gear_pr_data.txt`, `data/sleep_history.csv`, en die plus `data/demo/` in `.gitignore`. `data/workouts.txt` en `data/build_weather_data.txt` blijven als voorbeelddata. Let op: oude commits bevatten je echte data nog; dat is voor dit schoolproject acceptabel, maar zeg het eerlijk. Controleer dat een verse `git clone` meteen in demo-modus start.
- [x] **6. Bewijs voor vereiste 60 zonder jouw sleutel (test, parser en README klaar):** test met een vast, verzonnen Intervals.icu-JSON-antwoord (3 dagen wellness, 2 activiteiten) door de parser, zonder netwerk. README-sectie bij vereiste 60: wat de sync doet (REST API met Basic auth: activiteiten, routes, slaap, HRV), hoeveel werk het was, dat de echte sync een eigen sleutel nodig heeft en dat de demo-modus zonder sleutel werkt. Eventueel screenshots met onleesbaar gemaakte persoonlijke gegevens.
- [x] **7. README bijwerken** (vereiste 20): demo-modus (automatisch, `--demo`, waar de data staat), hoe je een eigen sleutel invult (`data/intervals_config.example.txt`), en dat `data/demo/` bij elke start opnieuw mag aangemaakt worden.
- [x] **8. UML bijwerken:** `DataLocation` en `DemoDataGenerator` (vereiste 1).
- [ ] **Optioneel: testaccount voor de docent** (enkel als er tijd over is; de demo-modus dekt dit al). Apart Intervals.icu-account zonder jouw naam, eerst de servicevoorwaarden lezen. De sleutel nooit in de README of git; enkel privé aan de docent, en daarna intrekken.

**Open keuze voor jou:** moet de PSoC-test ook demo-waarden krijgen? Niet nodig: de testscore-knop werkt al zonder data.

### Extra: weer & wedstrijdvoorspelling (Open-Meteo, geen API-sleutel nodig)
Doel: een tweede API die de docent zonder sleutel kan gebruiken, en die het weer koppelt aan de plekken waar de app al rekent. Vereiste 60 (nice extra), en een tweede echte TDD-ronde voor vereiste 53.
- [ ] **`WeatherClient` (engine, `QNetworkAccessManager`)**
  - Haalt weer op via `api.open-meteo.com/v1/forecast` (temperatuur, luchtvochtigheid, wind, neerslag). Plaats typen via `geocoding-api.open-meteo.com/v1/search`.
  - Voorspelling reikt ongeveer 16 dagen vooruit. Verder weg: gemiddeld weer van dezelfde dag in vorige jaren via `archive-api.open-meteo.com`, en dat duidelijk tonen ("gemiddeld weer, geen voorspelling").
  - Zonder internet of bij een fout: geen weer tonen, de app blijft gewoon werken. Voorwaarden van Open-Meteo nalezen voor je het in de README zet.
- [ ] **Test-eerst (vereiste 53):** een parser `WeatherInfo parseWeather(const QByteArray& json)` en een rekenfunctie, getest zonder netwerk met een vaste JSON-tekst. Eerst de falende test (commit 1), dan de code (commit 2).
- [ ] **Wedstrijdvoorspelling**
  - Invoer: wedstrijddatum, plaats, afstand en een recente referentietijd (of het drempeltempo uit `ZonesTab`).
  - Basistempo met de formule van Riegel (`T2 = T1 × (D2 / D1)^1,06`), daarna een weercorrectie voor warmte, wind en regen. Uitkomst: eindtijd, tempo per km en het gebruikte weer.
  - De percentages van de weercorrectie uit een bron overnemen (bv. Ely e.a. 2007 over hitte en marathontijden) en die bron in de comment zetten. Lukt dat niet, dan eerlijk zeggen dat het een eigen schatting is, zoals bij de andere formules.
- [ ] **Op de Start-tab (`TodayTab`)**
  - Kaart "Weer & wedstrijd": huidig weer met een korte tip (bv. warm: rustiger lopen) en de voorspelde tijd voor de eerstvolgende wedstrijd.
- [ ] **Koppelen aan de andere plekken waar de app rekent**
  - `RaceSimulatorTab` / `RaceSimulatorEngine`: weer als extra invoer voor de simulatie.
  - `ReadinessEngine`: eventueel een kleine correctie voor de belasting bij hitte (duidelijk als schatting aanduiden, en niet in de gereedheidsscore zelf verwerken zonder test).
  - Workout-bouwer (`WorkoutBuilderTab`): geschatte duur per stap kan met het weer verschuiven; optioneel.
  - Eén gedeelde weerklasse gebruiken, zodat het weer maar één keer opgehaald wordt.
- [ ] **README:** de tweede API (Open-Meteo, zonder sleutel) vermelden bij de demo-modus-uitleg.

### Afgerond
- [x] **Automatische slaapkoppeling met `TodayTab`**
  - Slaapdata uit `data/synced_wellness.txt` wordt ingelezen in `TodayTab` en `MainWindow` slaat de ochtend-pop-up over als er al slaapdata van vandaag is.
- [x] **HRV + slaap uit Intervals.icu koppelen aan `TodayTab`**
  - `setValue(...)` op `BodyBatteryCard` afgehandeld, build afgerond en HRV + slaap gekoppeld aan `TodayTab`.
- [x] **Trainingsdagboek, route-matching & visuele parcoursweergave (`RoutesJournalTab` + `RouteMapWidget`)**
  - `RouteMapWidget.h/.cpp` toegevoegd aan `CMakeLists.txt`, build afgerond, wijzigingen op GitHub geplaatst en getest met GPX-trackpunten en dagboekregels.
- [x] **Volledig UML-diagram in `README.md` opnemen (Basisvereiste 1)**
  - Twee Mermaid-diagrammen in `README.md`: models & engines en UI, met alle bestaande klassen; geplande klassen (o.a. `WorkoutStorage`, `IHardwareLink`) grijs gemarkeerd.
- [x] **Basisvereisten 2 t/m 9 met `Vereiste X:`-commentaar & OOP-check (Basisvereiste 10)**
  - `Workout`, `IntervalWorkout`, `LsdWorkout` en `ReadinessEngine` worden nu echt gebruikt in de back-to-back check op `TodayTab` (via `WorkoutLibrary`).
  - OOP-opkuis: alle klassen in namespace `endurancehub`, code uit `garmincards.h`, `sleepdialog.h` en `sleepStorage.h` naar hun `.cpp`, `RaceSimulatorEngine` los van de UI in `src/engines`.

- [x] **Workout-bouwer vernieuwd in Garmin-stijl**
  - Overzicht "Mijn workouts", verplichte naam + datum ("dd/MM Naam"), stapkaarten met gekleurde streep, bewerken in de kaart zelf, herhalingsblokken met meerdere stappen, volgorde slepen, profielbalk met hoogte volgens zone.
  - Nieuw model `WorkoutPlan` (los van de UI) dat omzet naar `IntervalWorkout`/`LsdWorkout`; afstand → tijd via het drempeltempo uit de Zones-tab (signal/slot).

### Data & Synchronisatie
- [ ] **Slaapscores van vorige dagen behouden/inladen na sync**
  - Zorgen dat na synchronisatie niet alleen vandaag, maar ook de slaapscores van voorgaande dagen netjes meegenomen en zichtbaar zijn.
  - **Alle slaapdata uit de sync in `sleep_history.csv` zetten** (`%APPDATA%\EnduranceHub\sleep_history.csv`), één regel per datum, zodat de weekgrafiek (`WeeklySleepChart`, via `SleepStorage::last7Days()`) geen gaten meer toont. Nu staan er 29 regels voor maar 8 dagen (met dubbele), terwijl `data/synced_wellness.txt` al 14 dagen bevat.
  - **Upsert per datum:** `SleepStorage::saveTodayEntry` voegt nu altijd een regel toe; het moet een bestaande regel van die datum vervangen. Zo lezen `hasTodayEntry` (eerste regel) en `last7Days` (laatste regel) hetzelfde.
  - **Bij elke sync alle dagen met slaapdata overnemen**, niet enkel vandaag (bv. `SleepStorage::importFromWellness(...)`). Controleren gebeurt op datum.
  - **Vierde kolom `bron`** (`sync`, `handmatig`, `demo`) zodat demo-data in de grafiek herkenbaar is en niet met echte data vermengd wordt. Oude regels zonder vierde kolom tellen als `handmatig`.
  - **Test-eerst (vereiste 53):** eerst een falende test (tweede opslag voor dezelfde datum vervangt de regel; 14 dagen wellness geven 14 regels), dan de code, in twee aparte commits.
- [ ] **Automatisch synchroniseren bij het opstarten** *(na bug-ticket #6)*
  - Op de achtergrond (eigen thread, zoals bij `HardwareSyncTab`) wellness en activiteiten ophalen als er een API-sleutel is en de laatste sync ouder is dan een dag, zodat de hele week gevuld is zonder dat je elke dag handmatig synchroniseert.
  - Het opstarten mag er niet trager door worden; bij een fout (offline, geen sleutel) niets doen of een korte melding tonen.
  - Los te zien van bug-ticket #6: ook mét auto-sync kan er (nog) geen slaap van vandaag zijn (Garmin heeft nog niet gesynchroniseerd), dus de datumcontrole blijft nodig.
- [ ] **Foute regel uit de slaapgeschiedenis halen**
  - Door bug #6 kan er in `%APPDATA%\EnduranceHub\sleep_history.csv` nog een foute regel van vandaag staan (gisteren's score onder vandaag's datum, bv. `2026-12-14;92;8u 24m`). Handmatig verwijderen of via de upsert hierboven laten vervangen.
- [ ] **Weekopbouw nakijken en koppelen waar zinvol**
  - Controleren hoe de weekopbouw werkt en bepalen welke onderdelen baat hebben bij koppeling met gesynchroniseerde data.
- [ ] **Overige tabs nakijken op hardware-sync-koppeling**
  - Alle andere tabs (zoals Training Zones, Wedstrijdsimulator, Uitrusting/PR's en Weer) nalopen om te bepalen welke wél en welke niet gekoppeld moeten worden aan de hardware sync.
- [ ] **Directe Garmin API-koppeling onderzoeken/bouwen voor Body Battery** *(extra)*
  - Verkennen hoe Garmin API-toegang/authenticatie voor eigen accountdata werkt en of `BodyBattery` direct uit Garmin kan worden ingelezen.

### Workouts & UI-afwerking
- [ ] **Code & UI natuurlijker en strakker maken**
  - Teksten, opmaak en structuur opschonen zodat de applicatie en de code consistent en volledig eigen aanvoelen.
- [ ] **Alle opmaak naar de centrale stylesheet (`GarminUiHelper::appStyleSheet()`)** *(na woensdag, eigen branch)*
  - Nog ±59 `setStyleSheet(...)`-aanroepen in de tabs: `garmincards.cpp` (24), `MainWindow.cpp` (7), `racesimulatortab.cpp` (6), `gearprtab.cpp` (5), `sleepdialog.cpp`, `hardwaresynctab.cpp`, `buildweathertab.cpp` (3 elk), `routesjournaltab.cpp` (2).
  - Kleuren/lettergroottes verhuizen naar de stylesheet; in de tabs enkel `setObjectName(...)` of `setProperty(...)` zetten, zodat tabbestanden alleen layout + logica bevatten.
  - Navigatieknoppen in `MainWindow` via `:checked` in de stylesheet stylen i.p.v. twee stijlen in `updateNavStyles()`.
  - Stylesheet maar één keer toepassen: nu gebeurt dat zowel in `main.cpp` als in `MainWindow::applyGlobalStylesheet()`.
  - Pijltjes van keuzelijsten en datumvelden tonen een balkje (▬) i.p.v. een driehoek: de CSS-driehoek-truc werkt niet in Qt → klein SVG-pijltje via een `.qrc`-resource.
  - Op/neer-knoppen van spinboxen zien er rommelig uit (half zichtbare knoppen rechts).
  - Datumveld in de workout-bouwer is te smal: het jaartal wordt afgekapt ("10/10/2027" valt half onder het pijltje) → minimale breedte zetten (bv. in `GarminUiHelper::makeDateEdit()`).
  - Workout-bouwer is al volledig via de centrale stylesheet (geen `setStyleSheet` meer in die tab).

- [x] **Bug-ticket #2: workouts echt opslaan (`WorkoutStorage`)**
  - Issue #2 "Sla workout op bewaart niets: na herstart is de workout weg".
  - Branch `fix/issue-2-workouts-opslaan`: workouts in `data/workouts.txt`, commit met "Fixes #2", pull request + merge.
  - Vermeld in `README.md` onder "Solved bug tickets".
- [ ] **Start-tab: twee opgeslagen workouts vergelijken** *(na het bug-ticket)*
  - Op de Start-pagina de workouts kunnen kiezen die je zelf in de workout-bouwer hebt aangemaakt (nu kan je daar enkel vaste voorbeeldworkouts kiezen).
  - Keuzelijsten "Eerste workout" en "Tweede workout" met opgeslagen workouts als "dd/MM Naam" + "Sessie van vandaag".
  - Bouwer stuurt `workoutsChanged()`-signaal zodat de Start-tab meteen ververst.

### Berekeningen onderbouwen
- [ ] **Belastings-, herstel- en gereedheidsformules vervangen door een onderbouwd model**
  - Nu zijn het eigen schattingen, geen gevalideerd model: `IntervalWorkout` (`baseLoad() * 1.15`, herstel 18 u + 0.75 u per harde minuut), `LsdWorkout` (extra belasting na 90 min, herstel 10 u + 0.2 u per minuut), `WorkoutStep::load()` (minuten × zonegewicht `kZoneWeight` = 0.6/1.0/1.8/3.0/4.5: lijkt al op zone-TRIMP, maar Edwards gebruikt 1/2/3/4/5) en `ReadinessEngine::readinessScore()` (0.5 Body Battery + 0.3 slaap + 0.2 benen).
  - Eerst: bij die formules een comment `// Eigen schatting, geen gevalideerd model` zetten.
  - Opzoeken en kiezen: zone-TRIMP (Edwards: minuten per zone × 1..5), session-RPE (Foster: duur × RPE), hrTSS (Coggan); voor gereedheid het fitness-fatigue-model van Banister of ACWR (belasting 7 dagen / 28 dagen).
  - Gekozen formule uitschrijven (met een rekenvoorbeeld) en de bron vermelden in de code en in `README.md`.
  - **Eerst de test schrijven (echte TDD, vereiste 53):** in `tests/` een test met het rekenvoorbeeld (bv. 10 min in zone 4 = 40 punten bij zone-TRIMP), laten **falen**, en pas daarna de formule in de engines/models aanpassen tot de test slaagt. Zet in de test `// Vereiste 53: test-driven development (= written test plan or unit tests)` en vermeld dat de test vóór de code geschreven is.
  - Nieuwe test toevoegen aan `tests/CMakeLists.txt` (`add_executable`, `target_link_libraries(... endurancehub_core)`, `add_test`) en draaien met `ctest --test-dir build --output-on-failure`.

### Documentatie, OOP & Projectvereisten
- [ ] **Voorbeelddata & werkt op een schone laptop** *(eindcontrole)*
  - 3 voorbeeldworkouts in `data/workouts.txt` en nakijken of alle tabs iets tonen na een verse `git clone`.
  - Volledige build volgens `README.md` testen op een andere pc (zonder bestaande `data/`- of AppData-bestanden).
- [ ] **Unit tests uitbreiden (vereiste 53) & eindcontrole**
  - `tests/CMakeLists.txt` en de bouwinstructies in de README zijn klaar; `ctest` slaagt voor `zones` en `readiness`.
  - Nog: `Vereiste 53`-comment in de tests, tests voor `WorkoutPlan` (incl. `operator==`) en `WorkoutStorage` (achteraf geschreven, dat eerlijk vermelden), en één echte TDD-ronde bij de formules.
  - Daarna alle vereisten nalopen met Ctrl+F (zie fase 4 bovenaan).
- [ ] **Bug melden bij een ander project (vereiste 55)**
  - Issue bij een ander open-sourceproject aanmaken en de link in de README zetten met `Vereiste 55: report a bug ticket on another project`.
