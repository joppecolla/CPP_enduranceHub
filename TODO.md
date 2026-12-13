## Hierin staan de to-do's van dit project

## Planning tot de eindinzending (deadline: *datum invullen*, na de kerstvakantie)
Voorstel, van zeker naar optioneel. Alles wat niet af is, valt in de laatste fase af.

| Wanneer | Wat | Vereisten |
|---|---|---|
| **Fase 1: nu, deze week** | Tests uitbreiden en `Vereiste 53` in de tests zetten (testen voor `WorkoutPlan` + `WorkoutStorage`). AI-vermelding in de README. Voorbeelddata in `data/workouts.txt`. | 53, README |
| **Fase 2: kerstvakantie** | Eén echte TDD-ronde bij de formules (test eerst, aparte commit). Start-tab met eigen workouts en `workoutsChanged()`. Bug melden bij een ander project. Eerst testen of Bluetooth (BLE) werkt met de hartslagband. | 53, 55, 52, 59 |
| **Fase 3: eerste week januari** | Hartslagband of Garmin koppelen als `HeartRateLink` (alleen als de BLE-test lukte). Eventueel een externe bibliotheek. Stylesheet-opruiming en datumveld. Zorgen voor commits verspreid over de dagen. | 59, 58, 18 |
| **Fase 4: laatste 2-3 dagen** | **Geen nieuwe functies meer.** Verse `git clone`, bouwen volgens de README, elke tab openen, `ctest`, Ctrl+F op elke `Vereiste X:`, controleren dat `main` op GitHub de laatste commit heeft en dat er geen sleutels of `build/` in git staan. | 11-20 |

## Overzicht van alle vereisten
Rood = niet aanduiden in de code. Groen = aanduiden in de README.

| Vereisten | Stand | Nog te doen |
|---|---|---|
| **1** UML (groen, README) | Klaar | Bijwerken als er klassen bijkomen (bv. `HeartRateLink`) |
| **2-9** OOP-basis | Klaar | - |
| **10** (rood) | - | - |
| **11, 12, 14-19** (rood) | - | Fase 4 controleren: main schoon, geen globals, nette code, aparte headers, compileert, werkt, commits (18: ongeveer wekelijks), juiste bestanden op git (19) |
| **13** header guards | Klaar | - |
| **20** bouwinstructies (groen, README) | Klaar | Opnieuw testen op een schone pc in fase 4. Aanpassen zodra er een nieuwe Qt-module bij komt (Bluetooth) |
| **21-35** OOP | **Alles klaar, geen OOP meer te doen** | - |
| **36-50** C++ | Klaar | - |
| **51** Qt-klasse | Klaar | Eventueel een tweede, bv. `HeartRateLink` |
| **52** signals/slots | Klaar | Mooi extra voorbeeld: `workoutsChanged()` en `heartRateChanged(int)` |
| **53** TDD | **Open, belangrijkste punt** | Zie fase 1 en 2 en de sectie "Berekeningen onderbouwen" |
| **54** bug-ticket (groen, README) | Klaar | Optioneel een derde ticket |
| **55** bug melden bij ander project (groen, README) | **Open** | Issue aanmaken bij een ander open-sourceproject, link met `Vereiste 55: ...` in de README |
| **56** GUI | Klaar | - |
| **57** OpenGL / 3D | Open, optioneel | Waarschijnlijk niet doen |
| **58** externe bibliotheek (niet Qt) | Open, optioneel | Alleen als er tijd over is |
| **59** hardware (UART, BT, ...) | **Open, haalbaar** | Zie hieronder |
| **60** nice extra | Klaar | Intervals.icu-synchronisatie |

### Open vereisten (afvinklijst)
- [ ] **Vereiste 53: TDD (2,25 p)** *(fase 1 en 2)*
  - [ ] `// Vereiste 53: test-driven development (= written test plan or unit tests)` met uitleg bovenaan `tests/test_zones.cpp` en `tests/test_readiness.cpp`
  - [ ] Tests voor `WorkoutPlan`: `toWorkout()` geeft `IntervalWorkout` bij een stap in zone 4-5 en anders `LsdWorkout`; `operator==` herkent een wijziging; `displayName()`. Eerlijk vermelden dat ze achteraf geschreven zijn
  - [ ] Tests voor `WorkoutStorage`: opslaan, inladen en vergelijken met een tijdelijk pad; een ontbrekend bestand geeft een lege lijst; een kapotte regel wordt overgeslagen
  - [ ] Echte TDD-ronde bij de formules: **commit 1** met de falende test, **commit 2** met de code (zie "Berekeningen onderbouwen")
  - [ ] Elke nieuwe test toevoegen aan `tests/CMakeLists.txt` en draaien met `ctest --test-dir build --output-on-failure`
- [ ] **Vereiste 55: bug melden bij een ander project (2,25 p, README)** *(fase 2)*
  - [ ] Een open-sourceproject kiezen dat je gebruikt, de bug nalezen en reproduceren, en een duidelijk issue aanmaken
  - [ ] Link in de README zetten met `Vereiste 55: report a bug ticket on another project`
- [ ] **Vereiste 59: hardware (2,25 p)** *(fase 2 en 3)*: zie hieronder
- [ ] **Vereiste 58: externe bibliotheek, niet Qt (2,25 p)** *(optioneel, fase 3)*
  - [ ] Een nuttige toepassing bedenken (bv. JSON of een rekenbibliotheek) en in `CMakeLists.txt` opnemen
  - [ ] Bouwinstructies in de README aanpassen
- [ ] **Vereiste 57: OpenGL / 3D (2,25 p)** *(optioneel, waarschijnlijk niet doen)*
- [ ] **AI-vermelding in de README** *(fase 1, zelf schrijven)*
- [ ] **Vereiste 1: UML bijwerken** zodra er klassen bijkomen (bv. `HeartRateLink`) *(telkens)*
- [ ] **Vereiste 18: commits verspreid over de dagen** *(doorlopend)*; geen drie commits in dezelfde minuut

### Vereiste 59: hartslagband / Garmin via Bluetooth (BLE)
- [ ] **Eerst testen of BLE werkt vóór je tijd investeert**
  - Qt-module *Qt Bluetooth* installeren via de Qt Maintenance Tool (staat nu niet op deze pc). Op Windows met MinGW is niet zeker dat BLE werkt: eerst een proefprogramma dat apparaten in de buurt toont.
  - Lukt dat niet, dan terugvallen op een ESP32/Arduino via UART met *Qt Serial Port*.
- [ ] **Klasse `HeartRateLink` met `QLowEnergyController`**
  - Standaard BLE-service Heart Rate (0x180D), kenmerk 0x2A37. Garmin: *Hartslag uitzenden* aanzetten in de horloge-instellingen.
  - Signal `heartRateChanged(int)`; de Start-tab toont de live hartslag. Zonder apparaat moet de app gewoon werken, met een duidelijke melding.
- [ ] **Aanduiden en documenteren**
  - `// Vereiste 59: project that communicates (e.g. UART, BT) with hardware` met uitleg (apparaat, service, kenmerk) bij de plek waar de verbinding gemaakt wordt.
  - `CMakeLists.txt`: `find_package(Qt6 ... Bluetooth)` en `Qt6::Bluetooth`; README-bouwinstructies bijwerken; klasse toevoegen aan het UML-diagram.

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
- [ ] **Weekopbouw nakijken en koppelen waar zinvol**
  - Controleren hoe de weekopbouw werkt en bepalen welke onderdelen baat hebben bij koppeling met gesynchroniseerde data.
- [ ] **Overige tabs nakijken op hardware-sync-koppeling**
  - Alle andere tabs (zoals Training Zones, Wedstrijdsimulator, Uitrusting/PR's en Weer) nalopen om te bepalen welke wél en welke niet gekoppeld moeten worden aan de hardware sync.
- [ ] **Directe Garmin API-koppeling onderzoeken/bouwen voor Body Battery** *(extra)*
  - Verkennen hoe Garmin API-toegang/authenticatie voor eigen accountdata werkt en of `BodyBattery` direct uit Garmin kan worden ingelezen.

### Workouts & UI-afwerking
- [ ] **Minder AI-gevoel / code & UI natuurlijker en strakker maken**
  - Teksten, opmaak en structuur opschonen zodat de applicatie en codebase minder "AI-gegenereerd" aanvoelen en volledig eigen ogen.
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
