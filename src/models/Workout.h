// Vereiste 13: correct protections (for header files)
// De include guard (#ifndef/#define/#endif) zorgt dat deze header maar één keer per bestand
// wordt ingelezen, ook als IntervalWorkout.h en ReadinessEngine.h hem allebei includen.
// Zonder guard krijgen we "class Workout redefined" fouten.
#ifndef ENDURANCEHUB_WORKOUT_H
#define ENDURANCEHUB_WORKOUT_H

#include <string>
#include <utility>
#include <vector>

#include "models/WorkoutStep.h"

// Vereiste 36: everything in one or more self-made useful namespace(s)
// Alle klassen van het project staan in namespace endurancehub (enkel main() niet, dat moet globaal zijn).
// Zo botsen namen als Workout of Zone nooit met Qt of andere bibliotheken.
namespace endurancehub {

// Vereiste 7: useful and correct base class
// Workout bundelt alles wat elke training gemeen heeft: titel, lijst van stappen, totale duur,
// harde minuten en basisbelasting. IntervalWorkout en LsdWorkout erven dit, waardoor die code
// niet dubbel in beide klassen staat.
//
// Vereiste 8: useful and correct abstract base class
// Workout heeft pure virtuele functies (calculateLoad, recoveryHours, typeName) en kan dus niet
// zelf aangemaakt worden. Dat klopt inhoudelijk: een "algemene training" bestaat niet, de belasting
// en hersteltijd hangen altijd af van het type (interval of lange duurloop).
//
// Vereiste 2: useful and correct abstraction (explain why)
// De ReadinessEngine kent enkel de interface van Workout: evaluateDoubleSession(const Workout&, const Workout&, ...)
// vraagt recoveryHours() op zonder te weten of het een IntervalWorkout of LsdWorkout is.
// Een nieuw type (bv. TempoWorkout) toevoegen vraagt dus geen enkele aanpassing in de engine.
class Workout {
public:
    Workout();
    explicit Workout(std::string title);
    // Vereiste 24: at least 2 destructors
    // De destructor is virtual omdat trainingen als std::unique_ptr<Workout> bewaard worden (zie
    // ReadinessEngine::totalLoad). Verwijdert die pointer een IntervalWorkout of LsdWorkout, dan moet ook
    // de destructor van de afgeleide klasse lopen; zonder virtual zou enkel ~Workout() uitgevoerd worden.
    virtual ~Workout() = default;

    void addStep(const WorkoutStep& step);

    const std::string& title() const { return title_; }
    const std::vector<WorkoutStep>& steps() const { return steps_; }

    double totalMinutes() const;
    double hardMinutes() const;
    double baseLoad() const;
    bool isHard() const;

    // Vereiste 9: useful and correct virtual function
    // Deze functies zijn virtual (en hier zelfs pure virtual) omdat elk trainingstype een eigen formule heeft:
    // IntervalWorkout rekent baseLoad() * 1.15, LsdWorkout laat de belasting stijgen na 90 minuten.
    // In ReadinessEngine::totalLoad() en evaluateDoubleSession() wordt via een Workout-pointer of
    // -referentie tijdens runtime de juiste override gekozen.
    virtual double calculateLoad() const = 0;
    virtual double recoveryHours() const = 0;
    virtual std::string typeName() const = 0;

private:
    // Vereiste 3: useful and correct encapsulation (explain why)
    // title_ en steps_ zijn private. Stappen kunnen enkel toegevoegd worden via addStep() en steps()
    // geeft een const referentie terug, dus andere code kan de lijst lezen maar niet wijzigen of leegmaken.
    // Daardoor kloppen totalMinutes(), hardMinutes() en baseLoad() altijd: ze rekenen telkens op die lijst.
    std::string title_;

    // Vereiste 6: useful and correct object composition (explain why)
    // Een Workout BEVAT zijn WorkoutStep-objecten (by value, "has-a"). De stappen leven en sterven met
    // de training: een stap "4 min zone 4" heeft los van een training geen betekenis, dus is het
    // compositie en geen losse verwijzing.
    std::vector<WorkoutStep> steps_;
};

// Vereiste 33: correct usage of inline function
// isHard() is een test van één regel die ReadinessEngine::evaluateDoubleSession() bij elke berekening
// oproept. Met 'inline' mag de compiler de oproep vervangen door de vergelijking zelf, zonder
// functie-oproep. Omdat de definitie in een header staat die door meerdere .cpp-bestanden ingesloten
// wordt, is het sleutelwoord hier ook nodig: zonder 'inline' geeft de linker "multiple definition".
inline bool Workout::isHard() const { return hardMinutes() >= 10.0; }

} // namespace endurancehub

#endif // ENDURANCEHUB_WORKOUT_H
