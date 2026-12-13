#ifndef ENDURANCEHUB_WORKOUTSTORAGE_H
#define ENDURANCEHUB_WORKOUTSTORAGE_H

#include <QString>
#include <stdexcept>
#include <string>
#include <vector>

#include "models/WorkoutPlan.h"

namespace endurancehub {

class WorkoutStorageException : public std::runtime_error {
public:
    explicit WorkoutStorageException(const std::string& message)
        : std::runtime_error(message) {}
};

// Bewaart de workouts uit de workout-bouwer in een tekstbestand (standaard data/workouts.txt),
// zodat ze na een herstart van de app terug in "Mijn workouts" staan.
//
// Formaat (één regel per item, velden gescheiden door '|'):
//   WORKOUT|naam|yyyy-MM-dd|notities
//   BLOCK|isRepeat(0/1)|aantalHerhalingen
//   STEP|soort|duurSoort|duurWaarde|doelSoort|zone|notities
//   END
class WorkoutStorage {
public:
    // Vereiste 30: default values in function definition
    // Zonder argument gebruikt WorkoutStorage de standaardplaats data/workouts.txt in de projectmap
    // (defaultFilePath()). WorkoutBuilderTab maakt zijn lid "WorkoutStorage storage_;" daardoor zonder
    // pad aan; een test kan een eigen tijdelijk pad meegeven en raakt de echte workouts niet aan.
    explicit WorkoutStorage(QString filePath = defaultFilePath());

    const QString& filePath() const { return filePath_; }

    // Geeft een lege lijst als het bestand nog niet bestaat (eerste keer opstarten).
    // Regels die niet te lezen zijn worden overgeslagen.
    std::vector<WorkoutPlan> load() const;

    // Overschrijft het bestand met alle workouts. Gooit WorkoutStorageException als dat niet lukt.
    void save(const std::vector<WorkoutPlan>& workouts) const;

    // data/workouts.txt in de projectmap (zelfde map als de andere data-bestanden).
    static QString defaultFilePath();

private:
    QString filePath_;
};

} // namespace endurancehub

#endif // ENDURANCEHUB_WORKOUTSTORAGE_H
