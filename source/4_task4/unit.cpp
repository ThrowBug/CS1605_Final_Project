#include <string>
#include <cassert>
#include "unit.h"

using namespace std;

// Constructor
Unit::Unit(UnitType t, bool sd, int row, int col)
    : type(t), side(sd), urow(row), ucol(col), canMove(1), canAttack(1){
        if (t == SOLDIER)       {HP = 2; ATK = 1;}
        else if (t == TANK)     {HP = 3; ATK = 1;}
        else if (t == BEE)      {HP = 2; ATK = 3;}
        else if (t == FIGHTER)  {HP = 2; ATK = 2;}
        else if (t = HYDRALISK) {HP = 1; ATK = 2;}
    }

// Get the symbol of the unit
string Unit::getSymbol() const
{
    switch (type){
        case SOLDIER:
            return "S";
            break;
        case TANK:
            return "T";
            break;
        case BEE:
            return "b";
            break;
        case FIGHTER:
            return "F";
            break;
        case HYDRALISK:
            return "h";
            break;
    }
    return "";
}

// Get the coordinate of the current unit
int Unit::getRow() const
{
    return urow;
}

int Unit::getCol() const
{
    return ucol;
}

// Set the coordinates
void Unit::setCoord(int row, int col)
{
    urow = row;
    ucol = col;
}

// unit performs move action
void Unit::move(int row, int col) {
    // setCoord(row, col);

}

bool Unit::getSide() const
{
    return side;
}

// Get movement point
int Unit::getMovPoints() const
{
    switch (type){
        case SOLDIER:
            return 3;
        case TANK:
            return 2;
        case BEE:
            return 3;
        case FIGHTER:
            return 5;
        case HYDRALISK:
            return 3;
    }
}

//Get HP
int Unit::getHP() const{
    return HP;
}

void Unit::subHP(int num){
    HP -= num;
}

int Unit::getATK() const{
    return ATK;
}

void Unit::setCanMove(bool value){
    canMove = value;
}

void Unit::setCanAttack(bool value){
    canAttack = value;
}

bool Unit::getCanMove(){
    return canMove;
}

bool Unit::getCanAttack(){
    return canAttack;
}

bool Unit::inAir(){
    return (type == BEE || type == FIGHTER);
}
