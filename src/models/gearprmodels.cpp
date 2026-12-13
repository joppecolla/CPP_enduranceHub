#include "models/GearPrModels.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <cmath>
#include <fstream>
#include <sstream>

namespace endurancehub {

namespace {

QString escapeField(const QString& text) {
    QString out = text;
    out.replace('%', "%25");
    out.replace('|', "%7C");
    out.replace('\n', " ");
    return out;
}

QString unescapeField(const QString& text) {
    QString out = text;
    out.replace("%7C", "|");
    out.replace("%25", "%");
    return out;
}

QDir resolveProjectRootDir() {
    // Zoek omhoog vanaf de applicatiemap (handig vanuit build/Desktop_Qt_..._Debug)
    QDir dir(QCoreApplication::applicationDirPath());
    for (int i = 0; i < 6; ++i) {
        if (dir.exists("CMakeLists.txt") && dir.exists("src")) {
            return dir;
        }
        if (!dir.cdUp()) {
            break;
        }
    }

    // Fallback: huidige werkmap controleren
    QDir current = QDir::current();
    for (int i = 0; i < 4; ++i) {
        if (current.exists("CMakeLists.txt") && current.exists("src")) {
            return current;
        }
        if (!current.cdUp()) {
            break;
        }
    }

    return QDir::current();
}

} // namespace

// Vereiste 25: member initialization in constructors (the stuff behind a colon)
// name_ en dateStr_ worden in de initialisatielijst gebouwd met de meegegeven waarden (std::move, dus zonder
// de tekst te kopiëren). RunningShoe en PersonalRecord geven hun naam en datum op dezelfde manier door aan
// deze basisconstructor, in plaats van ze in hun eigen body toe te wijzen.
TrackableItem::TrackableItem(QString name, QString dateStr)
    : name_(std::move(name)), dateStr_(std::move(dateStr)) {}

TrackableItem::TrackableItem(const TrackableItem& other)
    : name_(other.name_), dateStr_(other.dateStr_) {}

// Vereiste 28: useful usage of "this" (if the code does not work without it)
// "this != &other" vergelijkt het adres van het huidige object met dat van het object waaruit gekopieerd
// wordt, zodat "item = item" niets doet. "return *this" geeft het huidige object terug en kan enkel via
// this geschreven worden: daardoor werkt het aaneenschakelen a = b = c. RunningShoe::operator= en
// PersonalRecord::operator= roepen deze functie op voor het basisdeel.
TrackableItem& TrackableItem::operator=(const TrackableItem& other) {
    if (this != &other) {
        name_ = other.name_;
        dateStr_ = other.dateStr_;
    }
    return *this;
}

TrackableItem::~TrackableItem() = default;

// Vereiste 22: at least 2 parameterized constructors
// RunningShoe krijgt model, gelopen km, maximum km en aankoopdatum mee. De constructor begrenst de waarden
// (currentKm niet onder 0, maxKm minstens 1, zodat wearPercentage() nooit door 0 deelt) en gooit een
// GearPrException bij een lege naam. GearPrTab maakt er zo elke nieuwe schoen mee aan.
RunningShoe::RunningShoe(QString modelName, double currentKm, double maxKm, QString dateStr)
    : TrackableItem(std::move(modelName), std::move(dateStr)),
    currentKm_(std::max(0.0, currentKm)),
    maxKm_(std::max(1.0, maxKm)) {
    if (name().trimmed().isEmpty()) {
        throw GearPrException("Schoenmodel mag niet leeg zijn.");
    }
}

// Vereiste 23: at least 2 copy constructors
// Repository<RunningShoe>::add() bewaart een kopie in de std::vector en de vector kopieert de schoenen
// opnieuw wanneer ze groeit. Deze copy constructor kopieert currentKm_ en maxKm_ en geeft het basisdeel
// (naam en datum) door via TrackableItem(other), zodat een kopie een volledige, onafhankelijke schoen is.
RunningShoe::RunningShoe(const RunningShoe& other)
    : TrackableItem(other), currentKm_(other.currentKm_), maxKm_(other.maxKm_) {}

RunningShoe& RunningShoe::operator=(const RunningShoe& other) {
    if (this != &other) {
        TrackableItem::operator=(other);
        currentKm_ = other.currentKm_;
        maxKm_ = other.maxKm_;
    }
    return *this;
}

RunningShoe::~RunningShoe() = default;

// Vereiste 29: useful member function
// wearPercentage() rekent de slijtage van één schoen uit zijn eigen gegevens: gelopen km gedeeld door
// maximum km, begrensd tussen 0 en 150 %. GearPrTab gebruikt het resultaat voor de slijtagebalk, die
// oranje wordt vanaf 85 %. De formule staat zo in de klasse zelf en niet verspreid in de UI-code.
double RunningShoe::wearPercentage() const {
    if (maxKm_ <= 0.0) {
        return 100.0;
    }
    return std::clamp((currentKm_ / maxKm_) * 100.0, 0.0, 150.0);
}

void RunningShoe::addKilometers(double km) {
    if (km <= 0.0) {
        throw GearPrException("Toegevoegde kilometers moeten groter dan 0 zijn.");
    }
    currentKm_ += km;
}

QString RunningShoe::summaryLine() const {
    return QString("%1  —  %2 / %3 km (%4%)")
        .arg(name())
        .arg(currentKm_, 0, 'f', 1)
        .arg(maxKm_, 0, 'f', 0)
        .arg(static_cast<int>(std::lround(wearPercentage())));
}

PersonalRecord::PersonalRecord(QString distanceLabel, int totalSeconds, QString dateStr)
    : TrackableItem(std::move(distanceLabel), std::move(dateStr)),
    totalSeconds_(std::max(1, totalSeconds)) {
    if (name().trimmed().isEmpty()) {
        throw GearPrException("PR-afstand mag niet leeg zijn.");
    }
}

// Vereiste 23: at least 2 copy constructors
// Repository<PersonalRecord>::add() kopieert elk record in de vector (zoals bij RunningShoe). Deze copy
// constructor neemt totalSeconds_ over en laat TrackableItem(other) de afstandsnaam en datum kopiëren.
PersonalRecord::PersonalRecord(const PersonalRecord& other)
    : TrackableItem(other), totalSeconds_(other.totalSeconds_) {}

PersonalRecord& PersonalRecord::operator=(const PersonalRecord& other) {
    if (this != &other) {
        TrackableItem::operator=(other);
        totalSeconds_ = other.totalSeconds_;
    }
    return *this;
}

PersonalRecord::~PersonalRecord() = default;

void PersonalRecord::setTotalSeconds(int seconds) {
    if (seconds <= 0) {
        throw GearPrException("PR-tijd moet groter dan 0 seconden zijn.");
    }
    totalSeconds_ = seconds;
}

QString PersonalRecord::formattedTime() const {
    const int h = totalSeconds_ / 3600;
    const int m = (totalSeconds_ % 3600) / 60;
    const int s = totalSeconds_ % 60;
    if (h > 0) {
        return QString("%1:%2:%3")
        .arg(h)
            .arg(m, 2, 10, QLatin1Char('0'))
            .arg(s, 2, 10, QLatin1Char('0'));
    }
    return QString("%1:%2")
        .arg(m, 2, 10, QLatin1Char('0'))
        .arg(s, 2, 10, QLatin1Char('0'));
}

QString PersonalRecord::summaryLine() const {
    return QString("%1  —  %2  (%3)")
        .arg(name(), formattedTime(), dateStr().isEmpty() ? "onbekende datum" : dateStr());
}

QString GearPrStorage::projectDataFilePath() {
    QDir root = resolveProjectRootDir();
    if (!root.exists("data")) {
        root.mkpath("data");
    }
    return root.filePath("data/gear_pr_data.txt");
}

// Vereiste 47: useful usage of (modern) file-I/O
// Schoenen en PR's worden met std::ofstream weggeschreven naar data/gear_pr_data.txt (en met
// std::ifstream terug ingelezen), zodat je kilometers en records na een herstart bewaard blijven.
void GearPrStorage::saveToFile(const QString& filePath,
                               const Repository<RunningShoe>& shoes,
                               const Repository<PersonalRecord>& prs) {
    QFileInfo info(filePath);
    QDir parentDir = info.dir();
    if (!parentDir.exists()) {
        parentDir.mkpath(".");
    }

    std::ofstream out(filePath.toStdString(), std::ios::out | std::ios::trunc);
    if (!out.is_open()) {
        throw GearPrException("Kon data/gear_pr_data.txt niet openen om op te slaan.");
    }

    for (const RunningShoe& shoe : shoes.all()) {
        out << "SHOE|"
            << escapeField(shoe.name()).toStdString() << "|"
            << shoe.currentKm() << "|"
            << shoe.maxKm() << "|"
            << escapeField(shoe.dateStr()).toStdString() << "\n";
    }

    for (const PersonalRecord& pr : prs.all()) {
        out << "PR|"
            << escapeField(pr.name()).toStdString() << "|"
            << pr.totalSeconds() << "|"
            << escapeField(pr.dateStr()).toStdString() << "\n";
    }
}

// Vereiste 43: 2 useful (modern) call-by-references
// shoes en prs worden by reference doorgegeven: de functie vult beide lijsten in één keer
// rechtstreeks in de tab, zonder kopie en zonder twee aparte return-waarden.
void GearPrStorage::loadFromFile(const QString& filePath,
                                 Repository<RunningShoe>& shoes,
                                 Repository<PersonalRecord>& prs) {
    std::ifstream in(filePath.toStdString(), std::ios::in);
    if (!in.is_open()) {
        throw GearPrException("Bestand data/gear_pr_data.txt nog niet gevonden.");
    }

    Repository<RunningShoe> loadedShoes;
    Repository<PersonalRecord> loadedPrs;

    std::string line;
    while (std::getline(in, line)) {
        if (line.empty()) {
            continue;
        }
        std::stringstream ss(line);
        std::string type;
        if (!std::getline(ss, type, '|')) {
            continue;
        }

        if (type == "SHOE") {
            std::string namePart, curPart, maxPart, datePart;
            if (std::getline(ss, namePart, '|') &&
                std::getline(ss, curPart, '|') &&
                std::getline(ss, maxPart, '|')) {
                std::getline(ss, datePart);
                loadedShoes.add(RunningShoe(
                    unescapeField(QString::fromStdString(namePart)),
                    std::stod(curPart),
                    std::stod(maxPart),
                    unescapeField(QString::fromStdString(datePart))));
            }
        } else if (type == "PR") {
            std::string distPart, secPart, datePart;
            if (std::getline(ss, distPart, '|') &&
                std::getline(ss, secPart, '|')) {
                std::getline(ss, datePart);
                loadedPrs.add(PersonalRecord(
                    unescapeField(QString::fromStdString(distPart)),
                    std::stoi(secPart),
                    unescapeField(QString::fromStdString(datePart))));
            }
        }
    }

    shoes = loadedShoes;
    prs = loadedPrs;
}

} // namespace endurancehub