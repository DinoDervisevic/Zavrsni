#ifndef RADIONICA_GLEDANJE_KODA_HPP
#define RADIONICA_GLEDANJE_KODA_HPP

#include <iostream>
#include <string>
#include <map>
#include <math.h>
#include <vector>
#include <algorithm>

#include "robot/Robot.hpp"
#include "utils/color_names.hpp"
#include "json_export.hpp"
#include "radionica.hpp"


using namespace std;




// Pomoćni helper za sigurno čitanje shadow/field vrijednosti
static string get_selector_field(const json& blocks, const json& block, const string& input_key, const string& field_key) {
    if (!block.contains("inputs") || !block["inputs"].contains(input_key)) return "";
    const auto& inp = block["inputs"][input_key];
    if (!inp.is_array() || inp.size() < 2 || !inp[1].is_string()) return "";

    string ref_id = inp[1].get<string>();
    if (!blocks.contains(ref_id)) return "";

    const auto& ref_block = blocks[ref_id];
    if (!ref_block.contains("fields") || !ref_block["fields"].contains(field_key)) return "";
    const auto& fld = ref_block["fields"][field_key];
    if (!fld.is_array() || fld.empty() || !fld[0].is_string()) return "";

    return fld[0].get<string>();
}

TaskResult check_task_1_code(json blocks) {
    bool when = false;
    bool c_when = false;
    bool when_pressed = false;

    bool motor_block = false;
    bool a_motor = false;
    bool motor_rotation = false;
    bool motor_direction = false;

    bool one_sequence = false;
    int sequence_count = 0;

    for (auto it = blocks.begin(); it != blocks.end(); ++it) {
        const auto& block = it.value();
        if (!block.contains("topLevel") || !block["topLevel"].is_boolean() || !block["topLevel"].get<bool>()) {
            continue;
        }

        sequence_count++;

        string opcode = block.value("opcode", "");
        if (opcode == "flipperevents_whenPressed") {
            when = true;

            if (block.contains("fields") && block["fields"].contains("OPTION") &&
                block["fields"]["OPTION"].is_array() && !block["fields"]["OPTION"].empty() &&
                block["fields"]["OPTION"][0].is_string()) {
                if (block["fields"]["OPTION"][0].get<string>() == "pressed") {
                    when_pressed = true;
                }
            }

            string port_name = get_selector_field(blocks, block, "PORT", "field_flipperevents_force-sensor-selector");
            if (port_name == "C") {
                c_when = true;
            }
        }

        if (block.contains("next") && block["next"].is_string()) {
            string next_id = block["next"].get<string>();
            if (blocks.contains(next_id)) {
                const auto& next_block = blocks[next_id];
                if (next_block.value("opcode", "") == "flippermotor_motorTurnForDirection") {
                    motor_block = true;

                    string motor_port = get_selector_field(
                        blocks, next_block, "PORT", "field_flippermotor_multiple-port-selector"
                    );
                    if (motor_port == "A") {
                        a_motor = true;
                    }

                    string direction = get_selector_field(
                        blocks, next_block, "DIRECTION", "field_flippermotor_custom-icon-direction"
                    );
                    if (direction == "counterclockwise") {
                        motor_direction = true;
                    }

                    string unit = "";
                    if (next_block.contains("fields") && next_block["fields"].contains("UNIT") &&
                        next_block["fields"]["UNIT"].is_array() && !next_block["fields"]["UNIT"].empty() &&
                        next_block["fields"]["UNIT"][0].is_string()) {
                        unit = next_block["fields"]["UNIT"][0].get<string>();
                    }

                    string value_str = "";
                    if (next_block.contains("inputs") && next_block["inputs"].contains("VALUE")) {
                        const auto& val_inp = next_block["inputs"]["VALUE"];
                        if (val_inp.is_array() && val_inp.size() >= 2 && val_inp[1].is_array() && val_inp[1].size() >= 2) {
                            if (val_inp[1][1].is_string()) value_str = val_inp[1][1].get<string>();
                            else if (val_inp[1][1].is_number()) value_str = to_string(val_inp[1][1].get<double>());
                        }
                    }

                    if (unit == "rotations" && value_str == "1") {
                        motor_rotation = true;
                    }
                }
            }
        }
    }

    one_sequence = (sequence_count == 1);

    return TaskResult(0, {
        one_sequence,
        when,
        c_when,
        when_pressed,
        motor_block,
        a_motor,
        motor_rotation,
        motor_direction
    });
}


// Ako get_selector_field već imaš u radionica.hpp / istom .cpp fajlu, nemoj ga duplicirati.
static string get_selector_field_task4(
    const json& blocks,
    const json& block,
    const string& input_key,
    const string& field_key
) {
    if (!block.contains("inputs") || !block["inputs"].contains(input_key)) return "";
    const auto& inp = block["inputs"][input_key];
    if (!inp.is_array() || inp.size() < 2 || !inp[1].is_string()) return "";

    string ref_id = inp[1].get<string>();
    if (!blocks.contains(ref_id)) return "";

    const auto& ref_block = blocks[ref_id];
    if (!ref_block.contains("fields") || !ref_block["fields"].contains(field_key)) return "";
    const auto& fld = ref_block["fields"][field_key];
    if (!fld.is_array() || fld.empty() || !fld[0].is_string()) return "";

    return fld[0].get<string>();
}

static string get_direct_field_task4(const json& block, const string& field_key) {
    if (!block.contains("fields") || !block["fields"].contains(field_key)) return "";
    const auto& fld = block["fields"][field_key];
    if (!fld.is_array() || fld.empty() || !fld[0].is_string()) return "";
    return fld[0].get<string>();
}

static string get_number_input_string(const json& block, const string& input_key) {
    if (!block.contains("inputs") || !block["inputs"].contains(input_key)) return "";
    const auto& inp = block["inputs"][input_key];
    if (!inp.is_array() || inp.size() < 2 || !inp[1].is_array() || inp[1].size() < 2) return "";

    const auto& val = inp[1][1];
    if (val.is_string()) return val.get<string>();
    if (val.is_number_integer()) return to_string(val.get<long long>());
    if (val.is_number_float()) return to_string(val.get<double>());
    return "";
}

TaskResult check_task_4_code(json blocks) {
    // 1. Event blok
    bool when = false;
    bool c_when = false;
    bool when_pressed = false;

    // 2. Motor otvaranje (40 deg, counterclockwise, B)
    bool open_motor_block = false;
    bool open_b_motor = false;
    bool open_direction = false;
    bool open_value_unit = false;

    // 3. Wait blok (1 s)
    bool wait_block = false;
    bool wait_duration = false;

    // 4. Motor zatvaranje (50 deg, clockwise, B)
    bool close_motor_block = false;
    bool close_b_motor = false;
    bool close_direction = false;
    bool close_value_unit = false;

    bool one_sequence = false;
    int sequence_count = 0;

    for (auto it = blocks.begin(); it != blocks.end(); ++it) {
        const auto& block = it.value();
        if (!block.contains("topLevel") || !block["topLevel"].is_boolean() || !block["topLevel"].get<bool>()) {
            continue;
        }

        sequence_count++;

        if (block.value("opcode", "") == "flipperevents_whenPressed") {
            when = true;
            if (get_direct_field_task4(block, "OPTION") == "pressed") {
                when_pressed = true;
            }
            if (get_selector_field_task4(blocks, block, "PORT", "field_flipperevents_force-sensor-selector") == "C") {
                c_when = true;
            }

            // Blok 2: otvaranje
            if (block.contains("next") && block["next"].is_string()) {
                string id2 = block["next"].get<string>();
                if (blocks.contains(id2)) {
                    const auto& b2 = blocks[id2];
                    if (b2.value("opcode", "") == "flippermotor_motorTurnForDirection") {
                        open_motor_block = true;
                        if (get_selector_field_task4(blocks, b2, "PORT", "field_flippermotor_multiple-port-selector") == "B") {
                            open_b_motor = true;
                        }
                        if (get_selector_field_task4(blocks, b2, "DIRECTION", "field_flippermotor_custom-icon-direction") == "counterclockwise") {
                            open_direction = true;
                        }
                        if (get_direct_field_task4(b2, "UNIT") == "degrees" &&
                            get_number_input_string(b2, "VALUE") == "40") {
                            open_value_unit = true;
                        }
                    }

                    // Blok 3: wait
                    if (b2.contains("next") && b2["next"].is_string()) {
                        string id3 = b2["next"].get<string>();
                        if (blocks.contains(id3)) {
                            const auto& b3 = blocks[id3];
                            if (b3.value("opcode", "") == "control_wait") {
                                wait_block = true;
                                if (get_number_input_string(b3, "DURATION") == "1") {
                                    wait_duration = true;
                                }
                            }

                            // Blok 4: zatvaranje
                            if (b3.contains("next") && b3["next"].is_string()) {
                                string id4 = b3["next"].get<string>();
                                if (blocks.contains(id4)) {
                                    const auto& b4 = blocks[id4];
                                    if (b4.value("opcode", "") == "flippermotor_motorTurnForDirection") {
                                        close_motor_block = true;
                                        if (get_selector_field_task4(blocks, b4, "PORT", "field_flippermotor_multiple-port-selector") == "B") {
                                            close_b_motor = true;
                                        }
                                        if (get_selector_field_task4(blocks, b4, "DIRECTION", "field_flippermotor_custom-icon-direction") == "clockwise") {
                                            close_direction = true;
                                        }
                                        if (get_direct_field_task4(b4, "UNIT") == "degrees" &&
                                            get_number_input_string(b4, "VALUE") == "50") {
                                            close_value_unit = true;
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    one_sequence = (sequence_count == 1);

    return TaskResult(0, {
        one_sequence,
        when,
        c_when,
        when_pressed,
        open_motor_block,
        open_b_motor,
        open_direction,
        open_value_unit,
        wait_block,
        wait_duration,
        close_motor_block,
        close_b_motor,
        close_direction,
        close_value_unit
    });
}


// Ako helper funkcije već imaš u radionica.hpp / istom .cpp fajlu, makni duplikate.
static string get_selector_field_task11(
    const json& blocks,
    const json& block,
    const string& input_key,
    const string& field_key
) {
    if (!block.contains("inputs") || !block["inputs"].contains(input_key)) return "";
    const auto& inp = block["inputs"][input_key];
    if (!inp.is_array() || inp.size() < 2 || !inp[1].is_string()) return "";

    string ref_id = inp[1].get<string>();
    if (!blocks.contains(ref_id)) return "";

    const auto& ref_block = blocks[ref_id];
    if (!ref_block.contains("fields") || !ref_block["fields"].contains(field_key)) return "";
    const auto& fld = ref_block["fields"][field_key];
    if (!fld.is_array() || fld.empty() || !fld[0].is_string()) return "";

    return fld[0].get<string>();
}

static string get_direct_field_task11(const json& block, const string& field_key) {
    if (!block.contains("fields") || !block["fields"].contains(field_key)) return "";
    const auto& fld = block["fields"][field_key];
    if (!fld.is_array() || fld.empty() || !fld[0].is_string()) return "";
    return fld[0].get<string>();
}

static string get_number_input_task11(const json& block, const string& input_key) {
    if (!block.contains("inputs") || !block["inputs"].contains(input_key)) return "";
    const auto& inp = block["inputs"][input_key];
    if (!inp.is_array() || inp.size() < 2 || !inp[1].is_array() || inp[1].size() < 2) return "";

    const auto& val = inp[1][1];
    if (val.is_string()) return val.get<string>();
    if (val.is_number_integer()) return to_string(val.get<long long>());
    if (val.is_number_float()) return to_string(val.get<double>());
    return "";
}

static const json* get_next_block_task11(const json& blocks, const json& block) {
    if (!block.contains("next") || !block["next"].is_string()) return nullptr;
    string next_id = block["next"].get<string>();
    if (!blocks.contains(next_id)) return nullptr;
    return &blocks[next_id];
}

TaskResult check_task_11_code(json blocks) {
    // 1. When color event (D, boja "7")
    bool when_color = false;
    bool d_sensor = false;
    bool yellow_color = false;

    // 2. Wait 2 s
    bool wait_before_block = false;
    bool wait_before_duration = false;

    // 3. Drive to container (A, counterclockwise, 1 rotation)
    bool drive_block = false;
    bool drive_a_motor = false;
    bool drive_direction = false;
    bool drive_value_unit = false;

    // 4. Open basket (B, counterclockwise, 40 deg)
    bool open_block = false;
    bool open_b_motor = false;
    bool open_direction = false;
    bool open_value_unit = false;

    // 5. Wait 1 s
    bool wait_basket_block = false;
    bool wait_basket_duration = false;

    // 6. Close basket (B, clockwise, 50 deg)
    bool close_block = false;
    bool close_b_motor = false;
    bool close_direction = false;
    bool close_value_unit = false;

    // 7. Return (A, clockwise, 1 rotation)
    bool return_block = false;
    bool return_a_motor = false;
    bool return_direction = false;
    bool return_value_unit = false;

    bool one_sequence = false;
    int sequence_count = 0;

    for (auto it = blocks.begin(); it != blocks.end(); ++it) {
        const auto& block = it.value();
        if (!block.contains("topLevel") || !block["topLevel"].is_boolean() || !block["topLevel"].get<bool>()) {
            continue;
        }

        sequence_count++;

        if (block.value("opcode", "") == "flipperevents_whenColor") {
            when_color = true;
            if (get_selector_field_task11(blocks, block, "PORT", "field_flipperevents_color-sensor-selector") == "D") {
                d_sensor = true;
            }
            if (get_selector_field_task11(blocks, block, "OPTION", "field_flipperevents_color-selector") == "7") {
                yellow_color = true;
            }

            // 2. Wait 2 s
            const json* b2 = get_next_block_task11(blocks, block);
            if (b2 && b2->value("opcode", "") == "control_wait") {
                wait_before_block = true;
                if (get_number_input_task11(*b2, "DURATION") == "2") {
                    wait_before_duration = true;
                }

                // 3. Drive to container
                const json* b3 = get_next_block_task11(blocks, *b2);
                if (b3 && b3->value("opcode", "") == "flippermotor_motorTurnForDirection") {
                    drive_block = true;
                    if (get_selector_field_task11(blocks, *b3, "PORT", "field_flippermotor_multiple-port-selector") == "A") {
                        drive_a_motor = true;
                    }
                    if (get_selector_field_task11(blocks, *b3, "DIRECTION", "field_flippermotor_custom-icon-direction") == "counterclockwise") {
                        drive_direction = true;
                    }
                    if (get_direct_field_task11(*b3, "UNIT") == "rotations" &&
                        get_number_input_task11(*b3, "VALUE") == "1") {
                        drive_value_unit = true;
                    }

                    // 4. Open basket
                    const json* b4 = get_next_block_task11(blocks, *b3);
                    if (b4 && b4->value("opcode", "") == "flippermotor_motorTurnForDirection") {
                        open_block = true;
                        if (get_selector_field_task11(blocks, *b4, "PORT", "field_flippermotor_multiple-port-selector") == "B") {
                            open_b_motor = true;
                        }
                        if (get_selector_field_task11(blocks, *b4, "DIRECTION", "field_flippermotor_custom-icon-direction") == "counterclockwise") {
                            open_direction = true;
                        }
                        if (get_direct_field_task11(*b4, "UNIT") == "degrees" &&
                            get_number_input_task11(*b4, "VALUE") == "40") {
                            open_value_unit = true;
                        }

                        // 5. Wait 1 s
                        const json* b5 = get_next_block_task11(blocks, *b4);
                        if (b5 && b5->value("opcode", "") == "control_wait") {
                            wait_basket_block = true;
                            if (get_number_input_task11(*b5, "DURATION") == "1") {
                                wait_basket_duration = true;
                            }

                            // 6. Close basket
                            const json* b6 = get_next_block_task11(blocks, *b5);
                            if (b6 && b6->value("opcode", "") == "flippermotor_motorTurnForDirection") {
                                close_block = true;
                                if (get_selector_field_task11(blocks, *b6, "PORT", "field_flippermotor_multiple-port-selector") == "B") {
                                    close_b_motor = true;
                                }
                                if (get_selector_field_task11(blocks, *b6, "DIRECTION", "field_flippermotor_custom-icon-direction") == "clockwise") {
                                    close_direction = true;
                                }
                                if (get_direct_field_task11(*b6, "UNIT") == "degrees" &&
                                    get_number_input_task11(*b6, "VALUE") == "50") {
                                    close_value_unit = true;
                                }

                                // 7. Return
                                const json* b7 = get_next_block_task11(blocks, *b6);
                                if (b7 && b7->value("opcode", "") == "flippermotor_motorTurnForDirection") {
                                    return_block = true;
                                    if (get_selector_field_task11(blocks, *b7, "PORT", "field_flippermotor_multiple-port-selector") == "A") {
                                        return_a_motor = true;
                                    }
                                    if (get_selector_field_task11(blocks, *b7, "DIRECTION", "field_flippermotor_custom-icon-direction") == "clockwise") {
                                        return_direction = true;
                                    }
                                    if (get_direct_field_task11(*b7, "UNIT") == "rotations" &&
                                        get_number_input_task11(*b7, "VALUE") == "1") {
                                        return_value_unit = true;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    one_sequence = (sequence_count == 1);

    return TaskResult(0, {
        one_sequence,
        when_color,
        d_sensor,
        yellow_color,
        wait_before_block,
        wait_before_duration,
        drive_block,
        drive_a_motor,
        drive_direction,
        drive_value_unit,
        open_block,
        open_b_motor,
        open_direction,
        open_value_unit,
        wait_basket_block,
        wait_basket_duration,
        close_block,
        close_b_motor,
        close_direction,
        close_value_unit,
        return_block,
        return_a_motor,
        return_direction,
        return_value_unit
    });
}


bool check_and_change_event_pressed(json& blocks) {
    vector<string> top_ids;
    for (auto it = blocks.begin(); it != blocks.end(); ++it) {
        const auto& b = it.value();
        if (b.value("topLevel", false)) {
            top_ids.push_back(it.key());
            if (b.value("opcode", "") == "flipperevents_whenPressed" &&
                b.contains("inputs") && b["inputs"].contains("PORT") &&
                b["inputs"]["PORT"].is_array() && b["inputs"]["PORT"].size() >= 2 &&
                b["inputs"]["PORT"][1].is_string()) {
                string port_id = b["inputs"]["PORT"][1].get<string>();
                if (blocks.contains(port_id) &&
                    blocks[port_id]["fields"]["field_flipperevents_force-sensor-selector"][0] == "C" &&
                    b["fields"]["OPTION"][0] == "pressed") {
                    return true;
                }
            }
        }
    }

    for (const string& id : top_ids) {
        string port_id = id + "_port";
        blocks[port_id] = {
            {"opcode", "flipperevents_force-sensor-selector"},
            {"next", nullptr},
            {"parent", id},
            {"inputs", json::object()},
            {"fields", {{"field_flipperevents_force-sensor-selector", {"C", nullptr}}}},
            {"shadow", true},
            {"topLevel", false}
        };
        json& b = blocks[id];
        b["opcode"] = "flipperevents_whenPressed";
        b["inputs"] = {{"PORT", {1, port_id}}};
        b["fields"] = {{"OPTION", {"pressed", nullptr}}};
    }

    return false;
}

bool check_and_change_event_color(json& blocks, string color) {
    vector<string> top_ids;
    string expected_color = to_string(color_names.at(color));

    for (auto it = blocks.begin(); it != blocks.end(); ++it) {
        const auto& b = it.value();
        if (b.value("topLevel", false)) {
            top_ids.push_back(it.key());
            if (b.value("opcode", "") == "flipperevents_whenColor" &&
                b.contains("inputs") && b["inputs"].contains("PORT") && b["inputs"].contains("OPTION") &&
                b["inputs"]["PORT"].is_array() && b["inputs"]["PORT"].size() >= 2 && b["inputs"]["PORT"][1].is_string() &&
                b["inputs"]["OPTION"].is_array() && b["inputs"]["OPTION"].size() >= 2 && b["inputs"]["OPTION"][1].is_string()) {
                string port_id = b["inputs"]["PORT"][1].get<string>();
                string color_id = b["inputs"]["OPTION"][1].get<string>();
                if (blocks.contains(port_id) && blocks.contains(color_id) &&
                    blocks[port_id]["fields"]["field_flipperevents_color-sensor-selector"][0] == "D" &&
                    blocks[color_id]["fields"]["field_flipperevents_color-selector"][0] == expected_color) {
                    return true;
                }
            }
        }
    }

    for (const string& id : top_ids) {
        string port_id = id + "_port";
        string color_id = id + "_color";
        blocks[port_id] = {
            {"opcode", "flipperevents_color-sensor-selector"},
            {"next", nullptr},
            {"parent", id},
            {"inputs", json::object()},
            {"fields", {{"field_flipperevents_color-sensor-selector", {"D", nullptr}}}},
            {"shadow", true},
            {"topLevel", false}
        };
        blocks[color_id] = {
            {"opcode", "flipperevents_color-selector"},
            {"next", nullptr},
            {"parent", id},
            {"inputs", json::object()},
            {"fields", {{"field_flipperevents_color-selector", {expected_color, nullptr}}}},
            {"shadow", true},
            {"topLevel", false}
        };
        json& b = blocks[id];
        b["opcode"] = "flipperevents_whenColor";
        b["inputs"] = {{"PORT", {1, port_id}}, {"OPTION", {1, color_id}}};
        b["fields"] = json::object();
    }

    return false;
}

#endif