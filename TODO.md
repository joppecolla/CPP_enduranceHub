## Hierin staan de to-do's van dit project

### Afgerond
- [x] **Automatische slaapkoppeling met `TodayTab`**
  - Slaapdata uit `data/synced_wellness.txt` wordt ingelezen in `TodayTab` en `MainWindow` slaat de ochtend-pop-up over als er al slaapdata van vandaag is.
- [x] **HRV + slaap uit Intervals.icu koppelen aan `TodayTab`**
  - `setValue(...)` op `BodyBatteryCard` afgehandeld, build afgerond en HRV + slaap gekoppeld aan `TodayTab`.
- [x] **Trainingsdagboek, route-matching & visuele parcoursweergave (`RoutesJournalTab` + `RouteMapWidget`)**
  - `RouteMapWidget.h/.cpp` toegevoegd aan `CMakeLists.txt`, build afgerond, wijzigingen op GitHub geplaatst en getest met GPX-trackpunten en dagboekregels.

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
- [ ] **Workouts mooier/beter maken, persistent opslaan (File-I/O) & koppelen aan `TodayTab`**
  - De workouts-weergave en -flow verfijnen en mooier maken, workouts opslaan in een bestand, tonen in `WorkoutBuilderTab` en kiesbaar maken in de Back-to-Back Evaluatie op `TodayTab`.
- [ ] **Minder AI-gevoel / code & UI natuurlijker en strakker maken**
  - Teksten, opmaak en structuur opschonen zodat de applicatie en codebase minder "AI-gegenereerd" aanvoelen en volledig eigen ogen.

### Documentatie, OOP & Projectvereisten
- [ ] **Volledig UML-diagram in `README.md` opnemen (Basisvereiste 1)**
  - Het klassendiagram van het volledige project uitwerken in `README.md`.
- [ ] **Basisvereisten 2 t/m 9 met `Vereiste X:`-commentaar & OOP-check (Basisvereiste 10)**
  - Duidelijke `Vereiste X:`-verantwoordingen toevoegen volgens het exacte voorschrift en controleren op OOP-fouten.
- [ ] **Unit tests, `README.md`-bouwinstructies & eindcontrole**
  - Unit tests schrijven, het bouwen documenteren en alle vereisten (inclusief meaningful usage of a GUI) controleren.
