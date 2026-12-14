// Vereiste 53: test-driven development (= written test plan or unit tests)
// Testplan voor PsocProtocol, het tekstprotocol tussen de app en het PSoC 6-bord (vereiste 59).
// Deze test is geschreven VOOR de implementatie: eerst een commit waarin hij faalt, daarna de commit met de code.
// Wat getest wordt, met het verwachte resultaat:
//  1. formatReady(82)                      -> "READY:82\n"; een score boven 100 wordt 100, onder 0 wordt 0
//  2. formatWorkout("Tempo", 34.4, true)   -> "WORKOUT:Tempo|34|1\n"; minuten worden afgerond; false geeft 0
//  3. formatWorkout met '|' of nieuwe regel in de naam -> die tekens worden spaties (anders breekt het protocol);
//     een naam langer dan 20 tekens wordt afgekapt (zo breed is het scherm)
//  4. formatRecovery(7.4, 62, 78)          -> "RECOVERY:7.4|62|78\n"; een onbekende waarde (negatief) wordt "-"
//  5. parseLine("ACK:82\n")                -> type Ack met waarde 82; ook met "\r\n" ervoor; ACK:abc is ongeldig
//  6. parseLine("BTN")                     -> type Button
//  7. parseLine("LOG:hallo")               -> type Log met tekst "hallo"
//  8. parseLine("" / "onzin")              -> type Invalid
// Draaien: ctest --test-dir build --output-on-failure (de test geeft 0 terug als alles klopt).

#include <QByteArray>
#include <QString>
#include <cstdlib>
#include <iostream>

#include "models/PsocProtocol.h"

using namespace endurancehub;

static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { std::cerr << "FAILED: " #cond " (line " << __LINE__ << ")\n"; ++failures; } } while (0)

int main() {
    using Type = PsocProtocol::Message::Type;

    // 1. READY
    CHECK(PsocProtocol::formatReady(82) == QByteArray("READY:82\n"));
    CHECK(PsocProtocol::formatReady(150) == QByteArray("READY:100\n"));
    CHECK(PsocProtocol::formatReady(-5) == QByteArray("READY:0\n"));

    // 2. WORKOUT
    CHECK(PsocProtocol::formatWorkout("Tempo", 34.4, true) == QByteArray("WORKOUT:Tempo|34|1\n"));
    CHECK(PsocProtocol::formatWorkout("Tempo", 34.6, false) == QByteArray("WORKOUT:Tempo|35|0\n"));

    // 3. Naam opschonen en afkappen
    CHECK(PsocProtocol::formatWorkout("A|B\nC", 10.0, true) == QByteArray("WORKOUT:A B C|10|1\n"));
    CHECK(PsocProtocol::formatWorkout("123456789012345678901234", 10.0, true)
          == QByteArray("WORKOUT:12345678901234567890|10|1\n"));

    // 4. RECOVERY
    CHECK(PsocProtocol::formatRecovery(7.4, 62, 78) == QByteArray("RECOVERY:7.4|62|78\n"));
    CHECK(PsocProtocol::formatRecovery(-1.0, -1, 40) == QByteArray("RECOVERY:-|-|40\n"));

    // 5. ACK
    {
        const PsocProtocol::Message ack = PsocProtocol::parseLine("ACK:82\n");
        CHECK(ack.type == Type::Ack);
        CHECK(ack.value == 82);
        const PsocProtocol::Message crlf = PsocProtocol::parseLine("ACK:7\r\n");
        CHECK(crlf.type == Type::Ack);
        CHECK(crlf.value == 7);
        CHECK(PsocProtocol::parseLine("ACK:abc").type == Type::Invalid);
    }

    // 6. BTN
    CHECK(PsocProtocol::parseLine("BTN").type == Type::Button);
    CHECK(PsocProtocol::parseLine("BTN\r\n").type == Type::Button);

    // 7. LOG
    {
        const PsocProtocol::Message log = PsocProtocol::parseLine("LOG:hallo");
        CHECK(log.type == Type::Log);
        CHECK(log.text == "hallo");
    }

    // 8. Ongeldige regels
    CHECK(PsocProtocol::parseLine("").type == Type::Invalid);
    CHECK(PsocProtocol::parseLine("onzin").type == Type::Invalid);

    if (failures == 0) std::cout << "All psoc protocol tests passed\n";
    return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
