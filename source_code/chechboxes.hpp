#include <vector>
#include <string>

using namespace std;

vector<string> getCheckboxes(int taksId){
    vector<string> task1 = {
        "did everything in simulation",
        "one sequence only",
        "when pressed block",
        "port C in event block",
        "pressed option in event block",
        "motor block",
        "motor A in motor block",
        "motor rotation 1 in motor block",
        "motor direction in motor block"
    };

    vector<string> task2 = {
        "moved a bit",
        "correct distance",
        "correct direction",
        "event block"
    };

    vector<string> task3 = {
        "moved a bit",
        "changed direction",
        "correct distance 1",
        "correct distance 2",
        "correct direction 1",
        "correct direction 2",
        "event block"
    };

    vector<string> task4 = {
        "did everything in simulation",
        "one sequence only",
        "when pressed block",
        "port C in event block",
        "pressed option in event block",
        "motor block open",
        "motor B in motor block",
        "direction",
        "unit",
        "wait block",
        "wait duration",
        "motor block close",
        "motor B in motor block",
        "direction",
        "unit"
    };

    vector<string> task6 = {
        "moved a bit",
        "changed direction",
        "correct distance 1",
        "correct distance 2",
        "correct direction 1",
        "correct direction 2",
        "opened",
        "closed",
        "waited",
        "correct order",
        "event block"
    };

    vector<string> task7 = {
        "moved a bit",
        "changed direction",
        "correct distance 1",
        "correct distance 2",
        "correct direction 1",
        "correct direction 2",
        "opened",
        "closed",
        "waited",
        "correct order",
        "event block"
    };

    vector<string> task11 = {
        "did everything in simulation",
        "one sequence only",
        "when color event",
        "D sensor",
        "yellow color",
        "wait before block",
        "wait before duration",
        "drive block",
        "motor A in drive block",
        "direction in drive block",
        "unit in drive block",
        "open block",
        "motor B in open block",
        "direction in open block",
        "unit in open block",
        "wait basket block",
        "wait basket duration",
        "close block",
        "motor B in close block",
        "direction in close block",
        "unit in close block",
        "return block",
        "motor A in return block",
        "direction in return block",
        "unit in return block"
    };

    vector<string> task12 = {
        "started moving only after color",
        "waited before moving",
        "moved a bit",
        "changed direction",
        "correct distance 1",
        "correct distance 2",
        "correct direction 1",
        "correct direction 2",
        "opened",
        "closed",
        "waited",
        "correct order",
        "event block"
    };

    vector<string> task13 = {
        "started moving only after color pink",
        "waited before moving pink",
        "moved a bit pink",
        "changed direction pink",
        "correct distance 1 pink",
        "correct distance 2 pink",
        "correct direction 1 pink",
        "correct direction 2 pink",
        "opened pink",
        "closed pink",
        "waited pink",
        "correct order pink",

        "started moving only after color blue",
        "waited before moving blue",
        "moved a bit blue",
        "changed direction blue",
        "correct distance 1 blue",
        "correct distance 2 blue",
        "correct direction 1 blue",
        "correct direction 2 blue",
        "opened blue",
        "closed blue",
        "waited blue",
        "correct order blue",

        "started moving only after color yellow",
        "waited before moving yellow",
        "moved a bit yellow",
        "changed direction yellow",
        "correct distance 1 yellow",
        "correct distance 2 yellow",
        "correct direction 1 yellow",
        "correct direction 2 yellow",
        "opened yellow",
        "closed yellow",
        "waited yellow",
        "correct order yellow"
    };

    switch (taksId) {
        case 1: return task1;
        case 2: return task2;
        case 3: return task3;
        case 4: return task4;
        case 6: return task6;
        case 7: return task7;
        case 11: return task11;
        case 12: return task12;
        case 13: return task13;
        default: return {};
    };
}