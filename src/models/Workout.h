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
// De ReadinessEngine werkt enkel met de interface calculateLoad()/recoveryHours() van Workout.
// Ze hoeft niet te weten hoe een interval of LSD dat berekent. Een nieuw trainingstype toevoegen
// (bv. TempoWorkout) vraagt dus geen aanpassing in de engine.
class Workout {
public:
    Workout();
    explicit Workout(std::string title);
    virtual ~Workout() = default;

    void addStep(const WorkoutStep& step);

    const std::string& title() const { return title_; }
    const std::vector<WorkoutStep>& steps() const { return steps_; }

    double totalMinutes() const;
    double hardMinutes() const;
    double baseLoad() const;
    bool isHard() const { return hardMinutes() >= 10.0; }

    // Vereiste 9: useful and correct virtual function
    // Deze functies zijn virtual (en hier zelfs pure virtual) omdat elk trainingstype een eigen formule
    // heeft. Via een Workout-referentie of -pointer wordt tijdens runtime de juiste override gekozen.
    virtual double calculateLoad() const = 0;
    virtual double recoveryHours() const = 0;
    virtual std::string typeName() const = 0;

private:
    // Vereiste 3: useful and correct encapsulation (explain why)
    // title_ en steps_ zijn private. Van buitenaf kan je enkel stappen toevoegen via addStep() en lezen
    // via een const referentie. Zo kan geen andere code stappen verwijderen of aanpassen terwijl de
    // engine de lijst doorloopt, en blijven totalen altijd consistent met de stappen.
    std::string title_;

    // Vereiste 6: useful and correct object composition (explain why)
    // Een Workout BEVAT zijn WorkoutStep-objecten (by value, "has-a"). De stappen leven en sterven met
    // de training: een stap "4 min zone 4" heeft los van een training geen betekenis, dus is het
    // compositie en geen losse verwijzing.
    std::vector<WorkoutStep> steps_;
};

} // namespace endurancehub

#endif // ENDURANCEHUB_WORKOUT_H
