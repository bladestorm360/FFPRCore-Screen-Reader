#pragma once
namespace ff3::puzzles {
bool supported(int map);
bool active();
bool repeatable();
void next();
void move();
void field_returned();
void walk_cancelled();
void stop(bool announce);
}
