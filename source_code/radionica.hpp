#ifndef RADIONICA_HPP
#define RADIONICA_HPP
#include <iostream>
#include <string>
#include <map>
#include <math.h>
#include <vector>
#include <algorithm>

#include "robot/Robot.hpp"
#include "utils/color_names.hpp"
#include "json_export.hpp"

using namespace std;

#define DELTA_T 2.0 // how long the robot must stay still before we conclude the task is over
#define MARGIN_OF_ERROR_LOWER 0.95
#define MARGIN_OF_ERROR_UPPER 1.05
#define EPSILON 0.01

#define OKRETAJ 17.436
#define ROZA_SPREMNIK 17.436*2
#define PLAVI_SPREMNIK 17.436*3
#define CRNI_SPREMNIK 17.436*3
#define CRVENI_SPREMNIK 17.436*4
#define ZUTI_SPREMNIK 17.436*1

#define KOSARICA_OTVARANJE 40
#define KOSARICA_MAX 50
#define OPENED_A_BIT 7
#define CLOSED 3
#define MIN_TIME_STOPPED 0.5

#define DEFAULT_SPEED 75

#define MOVED_A_BIT 10

struct TaskResult {
    int score;
    vector<bool> criteria_met;

    TaskResult(int score, vector<bool> criteria_met) : score(score), criteria_met(criteria_met) {
    };
};


bool check_if_moved_a_bit(Robot& robot, string motor, int i){
    if((robot.robot_states[i].motor_states.at(motor) > MOVED_A_BIT && robot.robot_states[i].motor_states.at(motor) < 180)
        || (robot.robot_states[i].motor_states.at(motor) < 360 - MOVED_A_BIT && robot.robot_states[i].motor_states.at(motor) > 180)){
        return true;
    }
    return false;
}

TaskResult check_task_0(Robot& robot){
    return TaskResult(0, {true});
}

// Robot mora prijeci jedno okretanje, odnosno 17.436 cm i stati
TaskResult check_task_1(Robot& robot){
    bool reached_target = false;
    bool moved_a_bit = false;
    for(int i = 0; i < robot.robot_states.size(); i++){
        if(check_if_moved_a_bit(robot, "A", i)) {
            moved_a_bit = true;
        }

        if(-robot.robot_states[i].x >= OKRETAJ*MARGIN_OF_ERROR_LOWER && -robot.robot_states[i].x <= OKRETAJ*MARGIN_OF_ERROR_UPPER){
            reached_target = true;
            //cout << "[DEBUG] Robot reached target at time: " << robot.robot_states[i].t << " seconds" << endl;
        }
        else if(reached_target) return TaskResult(0, {moved_a_bit, false});

    }
    //cout << "[DEBUG] Robot final x position: " << -robot.robot_states.back().x << endl;
    // ovdje returnamo samo binarno je li sve tocno napravio
    return TaskResult(0, {reached_target});
}

//Robot mora prijeci 1 okretanje unatrag
TaskResult check_task_2(Robot& robot){
    bool correct_distance = false;
    bool moved_a_bit = false;
    bool correct_direction = false;
    for(int i = 0; i < robot.robot_states.size(); i++){
        if(check_if_moved_a_bit(robot, "A", i)) {
            moved_a_bit = true;
            if (robot.robot_states[i].x > 0) {
                correct_direction = true;
            }
        }
        if(abs(robot.robot_states[i].x) >= OKRETAJ*MARGIN_OF_ERROR_LOWER && abs(robot.robot_states[i].x) <= OKRETAJ*MARGIN_OF_ERROR_UPPER){
            correct_distance = true;
        }
        else if(correct_distance) return TaskResult(0, {moved_a_bit, false, correct_direction});

    }
    return TaskResult(0, {moved_a_bit, correct_distance, correct_direction});
}

//Robot se mora kretati do roza spremnika i nazad nakon pritiska gumba
TaskResult check_task_3(Robot& robot){
    bool moved_a_bit = false;
    bool changed_direction = false;
    bool correct_distance1 = false;
    bool correct_distance2 = false;
    bool correct_direction1 = false;
    bool correct_direction2 = false;
    double previous_x = 0.0;
    int direction_change_idx = -1;

    for(int i = 0; i < robot.robot_states.size(); i++){
        if (i > 0) {
            previous_x = robot.robot_states[i - 1].x;
        }
        if(check_if_moved_a_bit(robot, "A", i)) {
            moved_a_bit = true;
            if (-robot.robot_states[i].x > 0) {
                correct_direction1 = true;
            }
        }
        if(abs(robot.robot_states[i].x) >= ROZA_SPREMNIK*MARGIN_OF_ERROR_LOWER && abs(robot.robot_states[i].x) <= ROZA_SPREMNIK*MARGIN_OF_ERROR_UPPER){
            correct_distance1 = true;
        }
        else correct_distance1 = false;
        if(abs(previous_x) > abs(robot.robot_states[i].x)){
            changed_direction = true;
            direction_change_idx = i;
            break;
        }
    }

    if (changed_direction) correct_direction2 = correct_direction1;

    for (int i = direction_change_idx; i < robot.robot_states.size(); i++){
        if(abs(robot.robot_states[i].x) <= MARGIN_OF_ERROR_LOWER){
            correct_distance2 = true;
        }
        else correct_distance2 = false;
    }

    return TaskResult(0, {moved_a_bit, changed_direction, correct_distance1, correct_distance2, correct_direction1, correct_direction2});
    
}

void outside_interference_task_3(Robot& robot){
    if(robot.time_since_start >= 2.0){
        robot.force_states["C"]->value = 7;
    }
    if(robot.time_since_start >= 2.1){
        robot.force_states["C"]->value = 0;
    }
}

// Robot treba otvoriti i zatvoriti kosaricu
TaskResult check_task_4(Robot& robot){
    bool opened = false;
    bool opened_a_bit = false;
    bool closed = false;
    for (const auto& state : robot.robot_states) {
        // Pretpostavljamo da je motor košarice na portu B
        double pos = state.motor_states.at("B");
        //if (pos >= OPENED_A_BIT) cout << "[DEBUG] Motor position: " << pos << endl;
        if (pos >= OPENED_A_BIT) {
            opened_a_bit = true;
        }
        if (!opened && pos >= KOSARICA_OTVARANJE) {
            opened = true;
        }
        // Nakon što je otvorena, traži zatvaranje
        if (!closed && opened_a_bit && fabs(pos) < CLOSED) {
            closed = true;
        }
    }
    return TaskResult(0, {opened && closed});
}

TaskResult check_task_5(Robot& robot){
    return TaskResult(0, {true, false});
}

TaskResult check_container_movement_flags(double container_position, Robot& robot){
    bool moved_a_bit = false;
    bool changed_direction = false;
    bool correct_distance1 = false;
    bool correct_distance2 = false;
    bool correct_direction1 = false;
    bool correct_direction2 = false;
    double previous_x = 0.0;
    int direction_change_idx = -1;

    bool opened = false;
    bool opened_a_bit = false;
    bool waited = false;
    bool closed = false;

    bool correct_order = true;
    bool stopped = false;

    double time_waited = 0.0;

    double pos = 0.0;
    double previous_pos = 0.0;

    for(int i = 0; i < robot.robot_states.size(); i++){
        if (i > 0) {
            previous_x = robot.robot_states[i - 1].x;
        }
        if(check_if_moved_a_bit(robot, "A", i)) {
            moved_a_bit = true;
            if (-robot.robot_states[i].x > 0) {
                correct_direction1 = true;
            }
        }
        double ax = fabs(robot.robot_states[i].x);
        if(ax >= container_position*MARGIN_OF_ERROR_LOWER && ax <= container_position*MARGIN_OF_ERROR_UPPER){
            correct_distance1 = true;
        }
        else correct_distance1 = false;
        if(i > 0 && fabs(previous_x) > ax){
            changed_direction = true;
            direction_change_idx = i;
            break;
        }

        if (i > 0 && fabs(previous_x - robot.robot_states[i].x) <= 1e-7 && moved_a_bit){
            stopped = true;
        }
        else if (stopped && ax > container_position*MARGIN_OF_ERROR_UPPER){
            correct_order = false;
        }
        previous_pos = pos;
        pos = robot.robot_states[i].motor_states.at("B");
        if (!opened && pos >= KOSARICA_OTVARANJE) {
            opened = true;
            if (!stopped) correct_order = false;
        }
        if (!opened_a_bit && pos >= OPENED_A_BIT) {
            opened_a_bit = true;
        }
        if (i > 0 && fabs(pos - previous_pos) <= 1e-7 && opened_a_bit && !closed){
            time_waited += robot.discrete_time_interval;
            if (time_waited >= MIN_TIME_STOPPED){
                waited = true;
            }
        }
        // Nakon što je otvorena, traži zatvaranje
        if (!closed && opened_a_bit && fabs(pos) < CLOSED) {
            closed = true;
            if (!stopped) correct_order = false;
        }
    }

    if (changed_direction){ 
        if (!closed) correct_order = false;
        correct_direction2 = correct_direction1;
    }
    else direction_change_idx = robot.robot_states.size();

    for (int i = direction_change_idx; i < robot.robot_states.size(); i++){
        if (i > 0) {
            previous_x = robot.robot_states[i - 1].x;
        }
        if(abs(robot.robot_states[i].x) <= MARGIN_OF_ERROR_LOWER){
            correct_distance2 = true;
        }
        else correct_distance2 = false;
        if (!opened_a_bit && robot.robot_states[i].motor_states.at("B") >= OPENED_A_BIT) {
            opened_a_bit = true;
        }

        pos = robot.robot_states[i].motor_states.at("B");
        if (!opened && pos >= KOSARICA_OTVARANJE) {
            opened = true;
            correct_order = false;
        }

        if (!closed && opened_a_bit && fabs(pos) < CLOSED) {
            closed = true;
            correct_order = false;
        }
    }

    return TaskResult(0, {moved_a_bit, changed_direction, correct_distance1, correct_distance2, correct_direction1, correct_direction2, opened, closed, waited, correct_order});
}


// Robot je morao doci do plavog spremnika, otvoriti i zatvoriti kosaricu te se vratiti
TaskResult check_task_6(Robot& robot){
    return check_container_movement_flags(PLAVI_SPREMNIK, robot);
}

// Isto kao prije samo mora doci do rozog spremnika
TaskResult check_task_7(Robot& robot){
    return check_container_movement_flags(ROZA_SPREMNIK, robot);
}

TaskResult check_task_8(Robot& robot){
    return TaskResult(0, {true});
}

TaskResult check_task_9(Robot& robot){
    return TaskResult(0, {true});
}

TaskResult check_task_10(Robot& robot){
    return TaskResult(0, {true});
}

TaskResult check_color_container_task(double container_position, Robot& robot, double start_time = 0.0, double stop_time = -1){
    bool started_moving_only_after_color = false;
    bool waited_before_moving = false;

    // Pronađi prvi indeks nakon pritiska tipke
    int start_idx = -1;
    int end_idx = robot.robot_states.size();
    int starting_index = 0;
    if (start_time > 0) starting_index = static_cast<int>(start_time / robot.discrete_time_interval);
    if (stop_time > 0) end_idx = min(end_idx, static_cast<int>(stop_time / robot.discrete_time_interval));
    for (int i = starting_index; i < end_idx; ++i) {
        if(fabs(robot.robot_states[i].x) >= EPSILON || fabs(robot.robot_states[i].y) >= EPSILON
           || fabs(robot.robot_states[i].motor_states.at("B")) >= EPSILON) {
            if (robot.robot_states[i].t >= 2.0 + starting_index * robot.discrete_time_interval) {
                started_moving_only_after_color = true;
            }
            if (robot.robot_states[i].t >= 2.5 + starting_index * robot.discrete_time_interval) {
                waited_before_moving = true;
            }
            break;
        }
    }
    bool moved_a_bit = false;
    bool changed_direction = false;
    bool correct_distance1 = false;
    bool correct_distance2 = false;
    bool correct_direction1 = false;
    bool correct_direction2 = false;
    double previous_x = 0.0;
    int direction_change_idx = -1;

    bool opened = false;
    bool opened_a_bit = false;
    bool waited = false;
    bool closed = false;

    bool correct_order = true;
    bool stopped = false;

    double time_waited = 0.0;

    double pos = 0.0;
    double previous_pos = 0.0;

    if (start_idx == -1) start_idx = starting_index;

    for(int i = start_idx; i < end_idx; i++){
        if (i > 0) {
            previous_x = robot.robot_states[i - 1].x;
        }
        if(check_if_moved_a_bit(robot, "A", i)) {
            moved_a_bit = true;
            if (-robot.robot_states[i].x > 0) {
                correct_direction1 = true;
            }
        }
        double ax = fabs(robot.robot_states[i].x);
        if(ax >= container_position*MARGIN_OF_ERROR_LOWER && ax <= container_position*MARGIN_OF_ERROR_UPPER){
            correct_distance1 = true;
        }
        else correct_distance1 = false;
        if(i > 0 && fabs(previous_x) > ax){
            changed_direction = true;
            direction_change_idx = i;
            break;
        }

        if (i > 0 && fabs(previous_x - robot.robot_states[i].x) <= 1e-7 && moved_a_bit){
            stopped = true;
        }
        else if (stopped && ax > container_position*MARGIN_OF_ERROR_UPPER){
            correct_order = false;
        }
        previous_pos = pos;
        pos = robot.robot_states[i].motor_states.at("B");
        if (!opened && pos >= KOSARICA_OTVARANJE) {
            opened = true;
            if (!stopped) correct_order = false;
        }
        if (!opened_a_bit && pos >= OPENED_A_BIT) {
            opened_a_bit = true;
        }
        if (i > 0 && fabs(pos - previous_pos) <= 1e-7 && opened_a_bit && !closed){
            time_waited += robot.discrete_time_interval;
            if (time_waited >= MIN_TIME_STOPPED){
                waited = true;
            }
        }
        else time_waited = 0.0;
        // Nakon što je otvorena, traži zatvaranje
        if (!closed && opened_a_bit && fabs(pos) < CLOSED) {
            closed = true;
            if (!stopped) correct_order = false;
        }
    }

    if (changed_direction){ 
        if (!closed) correct_order = false;
        correct_direction2 = correct_direction1;
    }
    else direction_change_idx = robot.robot_states.size();

    for (int i = direction_change_idx; i < end_idx; i++){
        if (i > 0) {
            previous_x = robot.robot_states[i - 1].x;
        }
        if(fabs(robot.robot_states[i].x) <= MARGIN_OF_ERROR_LOWER){
            correct_distance2 = true;
        }
        else correct_distance2 = false;
        if (!opened_a_bit && robot.robot_states[i].motor_states.at("B") >= OPENED_A_BIT) {
            opened_a_bit = true;
        }

        pos = robot.robot_states[i].motor_states.at("B");
        if (!opened && pos >= KOSARICA_OTVARANJE) {
            opened = true;
            correct_order = false;
        }

        if (!closed && opened_a_bit && fabs(pos) < CLOSED) {
            closed = true;
            correct_order = false;
        }
    }

    return TaskResult(0, {started_moving_only_after_color, waited_before_moving, moved_a_bit, changed_direction, correct_distance1, correct_distance2, correct_direction1, correct_direction2, opened, closed, waited, correct_order});
}

// Robot mora doci do zutog spremnika nakon sto vidi zuto, ostavit smece tamo i vratit se
TaskResult check_task_11(Robot& robot){
    TaskResult result = check_color_container_task(ZUTI_SPREMNIK, robot);
    bool final = true;
    for (bool b : result.criteria_met) final = final && b;
    return TaskResult(0, {final});
}

void outside_interference_task_11(Robot& robot){
    if(robot.time_since_start >= 2.0){
        robot.color_states["D"]->value = color_names.at("yellow");
    }
    if(robot.time_since_start >= 2.1){
        robot.color_states["D"]->value = color_names.at("none");
    }
}

// Isto kao prije samo plavi spremnik i boja
TaskResult check_task_12(Robot& robot){
    return check_color_container_task(PLAVI_SPREMNIK, robot);
}


void outside_interference_task_12(Robot& robot){
    if(robot.time_since_start >= 2.0){
        robot.color_states["D"]->value = color_names.at("blue");
    }
    if(robot.time_since_start >= 2.1){
        robot.color_states["D"]->value = color_names.at("none");
    }
}

// Robot mora kad vidi zutu, plavu ili crvenu boju doci do odgovarajuceg spremnika i ispustiti teret te se vratiti u bazu
TaskResult check_task_13(Robot& robot){
    TaskResult result_pink = check_color_container_task(ROZA_SPREMNIK, robot, 0, 20.0);
    TaskResult result_blue = check_color_container_task(PLAVI_SPREMNIK, robot, 20.0, 40.0);
    TaskResult result_yellow = check_color_container_task(ZUTI_SPREMNIK, robot, 40.0, 60.0);

    TaskResult final_result(0, {});
    for (bool b : result_pink.criteria_met) final_result.criteria_met.push_back(b);
    for (bool b : result_blue.criteria_met) final_result.criteria_met.push_back(b);
    for (bool b : result_yellow.criteria_met) final_result.criteria_met.push_back(b);
    return final_result;
}

TaskResult check_task_13a(Robot& robot){
    return check_color_container_task(ROZA_SPREMNIK, robot);
}
TaskResult check_task_13b(Robot& robot){
    return check_color_container_task(PLAVI_SPREMNIK, robot);
}
TaskResult check_task_13c(Robot& robot){
    return check_color_container_task(ZUTI_SPREMNIK, robot);
}

void outside_interference_task_13a(Robot& robot){
    if(robot.time_since_start >= 2.0){
        robot.color_states["D"]->value = color_names.at("violet");
    }
    if(robot.time_since_start >= 2.1){
        robot.color_states["D"]->value = color_names.at("none");
    }
}
void outside_interference_task_13b(Robot& robot){
    if(robot.time_since_start >= 2.0){
        robot.color_states["D"]->value = color_names.at("blue");
    }
    if(robot.time_since_start >= 2.1){
        robot.color_states["D"]->value = color_names.at("none");
    }
}
void outside_interference_task_13c(Robot& robot){
    if(robot.time_since_start >= 2.0){
        robot.color_states["D"]->value = color_names.at("yellow");
    }
    if(robot.time_since_start >= 2.1){
        robot.color_states["D"]->value = color_names.at("none");
    }
}


void outside_interference_task_13(Robot& robot){
    if(robot.time_since_start >= 2.0){
        robot.color_states["D"]->value = color_names.at("violet");
    }
    if(robot.time_since_start >= 2.1){
        robot.color_states["D"]->value = color_names.at("none");
    }
    if(robot.time_since_start >= 22.0){
        robot.color_states["D"]->value = color_names.at("blue");
    }
    if(robot.time_since_start >= 22.1){
        robot.color_states["D"]->value = color_names.at("none");
    }
    if(robot.time_since_start >= 42.0){
        robot.color_states["D"]->value = color_names.at("yellow");
    }
    if(robot.time_since_start >= 42.1){
        robot.color_states["D"]->value = color_names.at("none");
    }
}

TaskResult check_task_14(Robot& robot){
    return TaskResult(0, {true});
}

TaskResult check_task_15(Robot& robot){
    return TaskResult(0, {true});
}

void adjust_trash_can(Robot& robot){
    if(robot.motor_states["B"]->position >= KOSARICA_MAX){
        if(robot.motor_states["B"]->position - KOSARICA_MAX < (360 - KOSARICA_MAX)/2){
            robot.motor_states["B"]->position = KOSARICA_MAX;
        }
        else{
            robot.motor_states["B"]->position = 0;
        }
    }
}

#endif