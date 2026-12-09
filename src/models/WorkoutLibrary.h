#ifndef ENDURANCEHUB_WORKOUTLIBRARY_H
#define ENDURANCEHUB_WORKOUTLIBRARY_H

#include <memory>
#include <string>
#include <vector>

#include "models/Workout.h"

namespace endurancehub {

// Maakt echte Workout-objecten (IntervalWorkout of LsdWorkout) aan voor de app.
// De Start-tab gebruikt dit om de sessie van vandaag en de volgende geplande workout
// als objecten door te geven aan de ReadinessEngine.
class WorkoutLibrary {
public:
    // Namen van de kant-en-klare workouts, in dezelfde volgorde als createPreset().
    static std::vector<std::string> presetNames();

    // Vereiste 40: 2 useful and correct smart pointers
    // createPreset() en fromSession() geven een unique_ptr<Workout> terug: zo kan één lijst zowel
    // IntervalWorkout als LsdWorkout bevatten, en wordt het object automatisch verwijderd (geen lek).

    // Bouwt kant-en-klare workout nummer 'index' op uit zijn stappen.
    static std::unique_ptr<Workout> createPreset(int index);

    // Zet de sessie uit "Dagelijkse invoer" (type uit de keuzelijst + duur) om naar een Workout.
    // typeIndex: 0 = Duurloop (LSD), 1 = Drempel / Tempo, 2 = Interval, 3 = Herstel, 4 = Fietstraining
    static std::unique_ptr<Workout> fromSession(int typeIndex, int durationMin);
};

} // namespace endurancehub

#endif // ENDURANCEHUB_WORKOUTLIBRARY_H
