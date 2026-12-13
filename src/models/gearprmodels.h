#pragma once

#include <QString>
#include <algorithm>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace endurancehub {

class GearPrException : public std::runtime_error {
public:
    explicit GearPrException(const std::string& message)
        : std::runtime_error(message) {}
};

// Vereiste 34: useful template function or class
// Repository<T> is één klasse die een lijst met items beheert (add, removeAt, at, size, clear) voor elk
// type T. GearPrTab gebruikt ze twee keer: Repository<RunningShoe> shoes_ en Repository<PersonalRecord>
// prs_. Zonder template zou de code, inclusief de bereikcontrole in at() die een GearPrException gooit,
// voor beide klassen apart geschreven moeten worden.
template <typename T>
class Repository {
public:
    Repository() = default;
    Repository(const Repository& other) = default;
    Repository& operator=(const Repository& other) = default;
    ~Repository() = default;

    void add(const T& item) { items_.push_back(item); }

    bool removeAt(std::size_t index) {
        if (index >= items_.size()) {
            return false;
        }
        items_.erase(items_.begin() + static_cast<std::ptrdiff_t>(index));
        return true;
    }

    void clear() { items_.clear(); }
    std::size_t size() const { return items_.size(); }
    bool empty() const { return items_.empty(); }

    const T& at(std::size_t index) const {
        if (index >= items_.size()) {
            throw GearPrException("Index buiten bereik in Repository::at");
        }
        return items_[index];
    }

    T& at(std::size_t index) {
        if (index >= items_.size()) {
            throw GearPrException("Index buiten bereik in Repository::at");
        }
        return items_[index];
    }

    const std::vector<T>& all() const { return items_; }

private:
    std::vector<T> items_;
};

class TrackableItem {
public:
    TrackableItem(QString name, QString dateStr);
    TrackableItem(const TrackableItem& other);
    TrackableItem& operator=(const TrackableItem& other);
    virtual ~TrackableItem();

    const QString& name() const { return name_; }
    const QString& dateStr() const { return dateStr_; }
    void setName(const QString& name) { name_ = name; }
    void setDateStr(const QString& dateStr) { dateStr_ = dateStr; }

    virtual QString summaryLine() const = 0;

private:
    QString name_;
    QString dateStr_;
};

class RunningShoe : public TrackableItem {
public:
    RunningShoe(QString modelName, double currentKm, double maxKm, QString dateStr);
    RunningShoe(const RunningShoe& other);
    RunningShoe& operator=(const RunningShoe& other);
    ~RunningShoe() override;

    double currentKm() const { return currentKm_; }
    double maxKm() const { return maxKm_; }

    double wearPercentage() const;
    void addKilometers(double km);
    QString summaryLine() const override;

private:
    double currentKm_ = 0.0;
    double maxKm_ = 800.0;
};

class PersonalRecord : public TrackableItem {
public:
    PersonalRecord(QString distanceLabel, int totalSeconds, QString dateStr);
    PersonalRecord(const PersonalRecord& other);
    PersonalRecord& operator=(const PersonalRecord& other);
    ~PersonalRecord() override;

    int totalSeconds() const { return totalSeconds_; }
    void setTotalSeconds(int seconds);
    QString formattedTime() const;
    QString summaryLine() const override;

private:
    int totalSeconds_ = 0;
};

class GearPrStorage {
public:
    static QString projectDataFilePath();
    static void saveToFile(const QString& filePath,
                           const Repository<RunningShoe>& shoes,
                           const Repository<PersonalRecord>& prs);
    static void loadFromFile(const QString& filePath,
                             Repository<RunningShoe>& shoes,
                             Repository<PersonalRecord>& prs);
};

} // namespace endurancehub