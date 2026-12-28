#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <utility>
#include <fstream>
#include <algorithm>
#include <functional>
#include <set>
#include <queue>
#include <sstream>

#include "blocks_include.hpp"
#include "motion_simulation.hpp"
#include "radionica_gledanje_koda.hpp"
#include "chechboxes.hpp"
//#include "json_export.hpp"

using namespace std;

using json = nlohmann::json;

using FunctionMap = map<string, function<unique_ptr<Block>(json, string)>>;


void print_robot_state(Robot& robot) {
    cout << robot.time_since_start << endl;
    robot.print_position();
    //robot.print_display();
    //robot.print_sound();
}

// Ovdje je bitno napomenuti da je interference za task 3 samo stiskanje
// gumba nakon 2 sekunde a to je potrebno u zadacima 1, 2, 3, 5 i 6.
void run_interference(Robot& robot, int taskId){
    switch (taskId) {
        case 1: outside_interference_task_3(robot); break;
        case 2: outside_interference_task_3(robot); break;
        case 3:  outside_interference_task_3(robot); break;
        case 4:  outside_interference_task_3(robot); break;
        case 6:  outside_interference_task_3(robot); break;
        case 7:  outside_interference_task_3(robot); break;
        case 11: outside_interference_task_11(robot); break;
        case 12: outside_interference_task_12(robot); break;
        case 13: outside_interference_task_13(robot); break;
        case 131: outside_interference_task_13a(robot); break;
        case 132: outside_interference_task_13b(robot); break;
        case 133: outside_interference_task_13c(robot); break;
        default: return;
    }
}

void start_simulation(Robot& robot, vector<BlockSequence*> sequences, int taskId) {
    bool done = false;
    int debug_step = 0;
    //cerr << "Starting simulation..." << endl;
    while (true){
        if (robot.time_since_start >= 60.0){
            break;
        }
        
        for(auto sequence : sequences){
            sequence->execute(robot);
            if(sequence->get_current_block() != nullptr){
                done = false;
            }
            else {
                sequence->reset(robot);
            }
        }
        run_robot(robot);
        
        //cout << robot.force_states["C"]->value << endl;

        if(taskId != -1){
            adjust_trash_can(robot); // only for workshop
            run_interference(robot, taskId); // only for workshop
        }

        robot.save_state();
        // if (debug_step % 500 == 0) {
        //     cerr << "[DEBUG] t=" << robot.time_since_start
        //         << " force=" << robot.force_states["C"]->value
        //         << " previous_force=" << robot.force_states["C"]->previous_value
        //         << " motor_b_position=" << robot.motor_states["B"]->position
        //         << " motor_A_value=" << robot.motor_states["A"]->value
        //         << " motor_A_current_speed=" << robot.motor_states["A"]->current_speed
        //         << " motor_A_time_left=" << robot.motor_states["A"]->time_left
        //         << "robot x position=" << robot.x
        //         << "robot y position=" << robot.y
        //         << endl;
        // }

        debug_step++;

        robot.time_since_start += robot.discrete_time_interval;
    }
}

TaskResult check_if_correct(Robot& robot, int taskId){
    switch (taskId) {
        case 0:  return check_task_0(robot);
        case 1:  return check_task_1(robot);
        case 2:  return check_task_2(robot);
        case 3:  return check_task_3(robot);
        case 4:  return check_task_4(robot);
        case 5:  return check_task_5(robot);
        case 6:  return check_task_6(robot);
        case 7:  return check_task_7(robot);
        case 8:  return check_task_8(robot);
        case 9:  return check_task_9(robot);
        case 10: return check_task_10(robot);
        case 11: return check_task_11(robot);
        case 12: return check_task_12(robot);
        case 13: return check_task_13(robot);
        case 14: return check_task_14(robot);
        case 15: return check_task_15(robot);
        case 131: return check_task_13a(robot);
        case 132: return check_task_13b(robot);
        case 133: return check_task_13c(robot);
        default: return TaskResult(0, {false});
    }
}

TaskResult check_code_directly(json blocks, int taskId){
    switch (taskId){
        case 1: return check_task_1_code(blocks);
        case 4: return check_task_4_code(blocks);
        case 11: return check_task_11_code(blocks);
        default: return TaskResult(0, {});
    }
}

TaskResult check_and_change_code_directly(json& blocks, int taskId){
    switch (taskId){
        case 2: return TaskResult(0, {check_and_change_event_pressed(blocks)});
        case 3: return TaskResult(0, {check_and_change_event_pressed(blocks)});
        case 6: return TaskResult(0, {check_and_change_event_pressed(blocks)});
        case 7: return TaskResult(0, {check_and_change_event_pressed(blocks)});
        case 12: return TaskResult(0, {check_and_change_event_color(blocks, "blue")});
        default: return TaskResult(0, {});
    }
}


void print_sequences(vector<BlockSequence*> sequences, Robot& robot) {
    for (const auto& sequence : sequences) {
        Block* block = sequence->get_current_block();
        while (block != nullptr) {
            cout << "Block: " << block->name << ", Opcode: " << block->type << endl;
            cout << "Execution: " << block->execute(robot) << endl;
            block = block->next;
        }
        cout << "End of sequence" << endl;
    }
}

vector<BlockSequence*> build_sequences(const json& blocks) {
    vector<BlockSequence*> sequences;
    for (auto it = blocks.begin(); it != blocks.end(); ++it) {
        if (it.value()["topLevel"]) {
            string opcode = it.value()["opcode"].get<string>();
            if (opcode.find("event") != string::npos ||
                opcode.find("Event") != string::npos ||
                opcode.find("when") != string::npos ||
                opcode.find("When") != string::npos) {
                BlockSequence* block_sequence = processBlock(blocks, it.key());
                if (block_sequence != nullptr) {
                    sequences.push_back(block_sequence);
                } else {
                    cerr << "[WARNING] Preskacem sekvencu: " << it.key() << endl;
                }
            }
        }
    }
    return sequences;
}

void free_sequences(vector<BlockSequence*>& sequences) {
    for (auto* seq : sequences) {
        delete seq;
    }
    sequences.clear();
}


int main(int argc, char* argv[]) {
    //cout << "Starting simulation..." << endl;
    //string json_file_path = "C:/Users/amrad/Downloads/radionica/Radionica File(1)/Radionica File/snapshot_data/project.json";
    //string json_file_path = "C:/Users/amrad/OneDrive/Documents/LEGO Education SPIKE/project.json";
    

    if (argc < 3) {
        cerr << "Usage: simulacija.exe <task_id> <project.json>" << endl;
        return 1;
    }

    int taskId = stoi(argv[1]);
    string json_file_path = argv[2];

    ifstream file(json_file_path);
    if (!file.is_open()) {
        std::cerr << "Could not open the file!" << std::endl;
        return -1;
    }

    json j;

    try {
        file >> j;
    } catch (const json::parse_error& error) {
        cerr << "JSON parse error: " << error.what() << endl;
        return 1;
    }

    json& blocks = j["targets"][1]["blocks"];
    TaskResult code_check_result = check_code_directly(blocks, taskId);

    TaskResult code_change_result = check_and_change_code_directly(blocks, taskId);


    vector<BlockSequence*> sequences = build_sequences(blocks);
    

    TaskResult result = TaskResult(0, {false});

    if (taskId != 13){
        Robot robot("robot", 0, 0, sequences);
        robot.addMotorState("A", 75);
        robot.addMotorState("B", 75);
        robot.addForceSensor("C", 0);
        robot.addColorSensor("D", -1);
        
        try {
            start_simulation(robot, sequences, taskId);
        } catch (const ExitProgramException& e) {
            cerr << "Program exited via ControlStop" << endl;
        }
        for (auto& sequence : sequences) {
            delete sequence;
        }
        
        result = check_if_correct(robot, taskId);
    }

    else{
        Robot robot1("robot", 0, 0, sequences);
        robot1.addMotorState("A", 75);
        robot1.addMotorState("B", 75);
        robot1.addForceSensor("C", 0);
        robot1.addColorSensor("D", -1);

        vector<BlockSequence*> sequences2 = build_sequences(blocks);

        Robot robot2("robot", 0, 0, sequences2);
        robot2.addMotorState("A", 75);
        robot2.addMotorState("B", 75);
        robot2.addForceSensor("C", 0);
        robot2.addColorSensor("D", -1);

        vector<BlockSequence*> sequences3 = build_sequences(blocks);

        Robot robot3("robot", 0, 0, sequences3);
        robot3.addMotorState("A", 75);
        robot3.addMotorState("B", 75);
        robot3.addForceSensor("C", 0);
        robot3.addColorSensor("D", -1);

        try {
            start_simulation(robot1, sequences, 131);
            start_simulation(robot2, sequences2, 132);
            start_simulation(robot3, sequences3, 133);
        } catch (const ExitProgramException& e) {
            cerr << "Program exited via ControlStop" << endl;
        }
        result = check_if_correct(robot1, 131);
        TaskResult result2 = check_if_correct(robot2, 132);
        TaskResult result3 = check_if_correct(robot3, 133);
        for(bool b : result2.criteria_met) result.criteria_met.push_back(b);
        for(bool b : result3.criteria_met) result.criteria_met.push_back(b);
    }

    if (code_check_result.criteria_met.size() > 0) {
        for (bool b : code_check_result.criteria_met) result.criteria_met.push_back(b);
    }
    if (code_change_result.criteria_met.size() > 0) {
        for (bool b : code_change_result.criteria_met) result.criteria_met.push_back(b);
    }
    // Exportaj u JSON
    vector<Obstacle> obstacles;  // Za sada prazno — kasnije učitaj iz task.json
    vector<Wall> walls;           // Za sada prazno — kasnije učitaj iz task.json
    //export_simulation_to_json(robot.robot_states, obstacles, walls, "simulation_result.json");

    

    cout << result.score << endl;
    vector<string> checboxes = getCheckboxes(taskId);
    for (size_t i = 0; i < checboxes.size(); i++) {
        //cout << checboxes[i] << ": " << (result.criteria_met[i] ? "true" : "false") << endl;
        cout << (result.criteria_met[i] ? "true" : "false") << endl;
    }

    return 0;

}
