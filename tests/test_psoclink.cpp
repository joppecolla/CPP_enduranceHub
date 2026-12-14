// Vereiste 53: test-driven development (= written test plan or unit tests)
// Testplan voor PsocLink: de verwerking van wat het PSoC-bord stuurt, zonder bord en zonder seriële poort.
// Geschreven samen met de klasse (niet eerst); de test bewaakt het samenstellen van regels uit losse stukjes.
// Wat getest wordt, met het verwachte resultaat:
//  1. "AC" + "K:82\r" + "\n" in drie stukken -> precies één acknowledged(82) (een regel kan in stukken aankomen)
//  2. "BTN\r\nLOG:hoi\r\nACK:5\r\n" in één stuk -> één buttonPressed, één logReceived("hoi"), één acknowledged(5)
//  3. een onbekende regel ("onzin") -> geen enkel signal
//  4. 5000 tekens zonder regeleinde en daarna "\nACK:9\n" -> de rommel wordt weggegooid en ACK:9 komt wel aan
//  5. zonder verbinding: isOpen() is false en sendReadiness() geeft geen fout; open() van een niet-bestaande poort
//     geeft false met een foutmelding (ook als de app zonder Qt Serial Port gebouwd is)
// Draaien: ctest --test-dir build --output-on-failure (de test geeft 0 terug als alles klopt).

#include <QList>
#include <QString>
#include <cstdlib>
#include <iostream>

#include "engines/PsocLink.h"

using namespace endurancehub;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAILED: " #cond " (line " << __LINE__ << ")\n"; ++failures; } } while (0)

namespace {
// Verzamelt de signals van een PsocLink.
struct Recorder {
    QList<int> acks;
    int buttons = 0;
    QStringList logs;
    explicit Recorder(PsocLink& link) {
        QObject::connect(&link, &PsocLink::acknowledged, [this](int score) { acks.append(score); });
        QObject::connect(&link, &PsocLink::buttonPressed, [this]() { ++buttons; });
        QObject::connect(&link, &PsocLink::logReceived, [this](const QString& text) { logs.append(text); });
    }
};
}

int main() {
    // 1. Een regel in stukken
    {
        PsocLink link;
        Recorder rec(link);
        link.handleIncoming("AC");
        link.handleIncoming("K:82\r");
        CHECK(rec.acks.isEmpty());   // nog geen regeleinde
        link.handleIncoming("\n");
        CHECK(rec.acks.size() == 1);
        CHECK(rec.acks.value(0) == 82);
    }

    // 2. Meerdere regels in één stuk
    {
        PsocLink link;
        Recorder rec(link);
        link.handleIncoming("BTN\r\nLOG:hoi\r\nACK:5\r\n");
        CHECK(rec.buttons == 1);
        CHECK(rec.logs.size() == 1);
        CHECK(rec.logs.value(0) == "hoi");
        CHECK(rec.acks.size() == 1);
        CHECK(rec.acks.value(0) == 5);
    }

    // 3. Onbekende regel
    {
        PsocLink link;
        Recorder rec(link);
        link.handleIncoming("onzin\r\n");
        CHECK(rec.acks.isEmpty());
        CHECK(rec.buttons == 0);
        CHECK(rec.logs.isEmpty());
    }

    // 4. Rommel zonder regeleinde wordt weggegooid
    {
        PsocLink link;
        Recorder rec(link);
        link.handleIncoming(QByteArray(5000, 'x'));
        link.handleIncoming("\nACK:9\n");
        CHECK(rec.acks.size() == 1);
        CHECK(rec.acks.value(0) == 9);
    }

    // 5. Zonder verbinding
    {
        PsocLink link;
        CHECK(!link.isOpen());
        link.sendReadiness(80);   // mag niets doen en niet crashen
        CHECK(!link.open("COM_BESTAAT_NIET_99"));
        CHECK(!link.lastError().isEmpty());
        CHECK(!link.isOpen());
    }

    if (failures == 0) std::cout << "All psoc link tests passed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
