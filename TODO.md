## Hierin staan de to-do's van dit project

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

### Documentatie, OOP & Projectvereisten
- [ ] **Voorbeelddata & werkt op een schone laptop** *(eindcontrole)*
  - 3 voorbeeldworkouts in `data/workouts.txt` en nakijken of alle tabs iets tonen na een verse `git clone`.
  - Volledige build volgens `README.md` testen op een andere pc (zonder bestaande `data/`- of AppData-bestanden).
- [ ] **Unit tests, `README.md`-bouwinstructies & eindcontrole**
  - Unit tests schrijven, het bouwen documenteren en alle vereisten (inclusief meaningful usage of a GUI) controleren.
