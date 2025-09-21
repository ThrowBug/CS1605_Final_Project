#include <iomanip>
#include "engine.h"
#include "terrain.h"
#include "unit.h"
#include "actions.h"
#include "algorithms.h"

using namespace std;

// Forward declaration of auxiliary functions
void printHLine(ostream& os, int n);
string getDpSymbol(dp_mode dp);
Grid<int> getFieldCosts(const Field& field, Unit* u);
bool performMove(ostream& os, istream& is, Field& field, Unit* u);
bool performAttack(ostream& os, istream& is, Field& field, Unit* u);
// load terrains and units into field
void loadMap(std::istream& is, Field& field){
    int NT, NU;
    is >> NT >> NU;
    for (int i = 0; i < NT; ++i){
        int R, C;
        char T;
        is >> R >> C >> T;
        field.set_terrains(R,C,T);
    }
    for (int i = 0; i < NU; ++i){
        int R, C;
        char U;
        is >> R >> C >> U;
        field.set_units(R,C,U);
    }
}


// Main loop for playing the game
void play(Field& field, istream& is, ostream& os)
{
    while (is)
    {
        displayField(os, field);
        os << "Please select a unit:" << endl;
        int R, C;
        is >> R >> C;
        while (field.getUnit(R,C) == nullptr || field.getUnit(R,C)->getSide() == 0){
            if (field.getUnit(R,C) == nullptr)
                os << "No unit at (" << R << ", " << C << ")!" << endl;
            else
                os << "Unit at (" << R << ", " << C << ") is an enemy!" << endl;
            os << "Please select a unit:" << endl;
            is >> R >> C;
        }
        os << "1.Move 2.Attack 3.Skip" << endl << "Select your action:" << endl;
        int N;
        is >> N;
        while (N != 1 && N != 2 && N != 3){
            os << "Invalid action!" << endl << "Select your action:" << endl;
            is >> N;
        }
        if (N == 1){
            bool alreadyMoved = performMove(os,is,field,field.getUnit(R,C));
            assert(alreadyMoved);
        }
        else if (N == 2){
            bool alreadyAttacked = performAttack(os,is,field,field.getUnit(R,C));

            assert(alreadyAttacked);
        }

        // perform action
        // A function called performAction is defined below.
        // You can use it or define your own version.

        // The following line is needed in task 1 and task2.
        // It avoids entering the next loop
        // when reaches the end of the input data.
        // Remove it in task 3 and task 4.
        if (is.eof())   break;
    }
}

// Display the field on the out stream os
void displayField(ostream& os, const Field& field, const Grid<bool>& grd, dp_mode dp)
{
    int height = field.getHeight();
    int width = field.getWidth();
    string dp_symbol = getDpSymbol(dp);

    os << endl;
    // Print the x coordinates
    os << "  ";
    for (int i = 0; i < width; i++)
        os << setw(3) << i << " ";
    os << endl;

    printHLine(os, width);
    for (int i = 0; i < height; i++) {
        os << setw(2) << i;
        for (int j = 0; j < width; j++) {
            os << '|';
            const Unit* u = field.getUnit(i,j);
            Terrain t = field.getTerrain(i, j);
            string sym;
            int width = 3;
            if (grd.inBounds(i,j) && grd[i][j]) {
                os << setw(1) << dp_symbol;
                width -= 1;
            }

            if (u != nullptr){
                sym += u->getSymbol() + to_string(u->getHP());
            }
            else sym += t.getSymbol();
            os << setw(width) << sym;
        }
        os << '|' << endl;
        printHLine(os, width);
    }
    os << endl;
}

// Print the horizontal line
void printHLine(ostream& os, int n)
{
    os << "  ";
    for (int i = 0; i < n; i++)
        os << "+---";
    os << "+" << endl;
}

// symbol used in displayField
string getDpSymbol(dp_mode dp) {
    if (dp == DP_MOVE)  return ".";
    else if (dp == DP_ATTACK)   return "*";
    return " ";
}

bool performAction(Field& field, istream& is, ostream& os, Unit* u, Action act) {
    switch(act) {
    case MOVE:
        return performMove(os, is, field, u);

    case SKIP:
        return true;

    default:
        os << "(Action not implemented yet)" << endl;
        return false;
    }
}

// Perform the move action
// The implementation is incomplete
bool performMove(ostream& os, istream& is, Field& field, Unit* u)
{
    // Display the reachable points
    Grid<bool> grd =
        searchReachable(getFieldCosts(field, u), u->getRow(), u->getCol(), u->getMovPoints());
    displayField(os, field, grd, DP_MOVE);
    os << "Please enter your destination:" << endl;
    int R1, C1;
    is >> R1 >> C1;
    while (R1 < 0 || C1 < 0 || R1 >= field.getHeight() || C1 >= field.getWidth() || !grd[R1][C1]){
        os << "Not a valid destination" << endl << "Please enter your destination:" << endl;
        is >> R1 >> C1;
    }
    field.moveUnit(u->getRow(), u->getCol(),R1,C1);
    u->setCoord(R1,C1);
    return true;
}

bool performAttack(ostream& os, istream& is, Field& field, Unit* u){
    int uR = u->getRow(), uC = u->getCol();
    Grid<bool> grd(field.getHeight(),field.getWidth(),0);
    if (u->getSymbol() == "S"){
        if (uR > 0)    grd[uR - 1][uC] = 1;
        if (uR < field.getHeight() - 1)    grd[uR + 1][uC] = 1;
        if (uC > 0)    grd[uR][uC - 1] = 1;
        if (uC < field.getWidth() - 1)    grd[uR][uC + 1] = 1;
    }
    else if (u->getSymbol() == "T"){
        for (int i = uR - 1; i >= 0; --i){
            grd[i][uC] = 1;
            if (field.getUnit(i,uC) != nullptr || field.getTerrain(i,uC).get_ttype() != PLAIN)
                break;
        }
        for (int i = uR + 1; i < field.getHeight(); ++i){
            grd[i][uC] = 1;
            if (field.getUnit(i,uC) != nullptr || field.getTerrain(i,uC).get_ttype() != PLAIN)
                break;
        }
        for (int i = uC - 1; i >= 0; --i){
            grd[uR][i] = 1;
            if (field.getUnit(uR,i) != nullptr || field.getTerrain(uR,i).get_ttype() != PLAIN)
                break;
        }
        for (int i = uC + 1; i < field.getWidth(); ++i){
            grd[uR][i] = 1;
            if (field.getUnit(uR,i) != nullptr || field.getTerrain(uR,i).get_ttype() != PLAIN)
                break;
        }
    }
    displayField(os, field, grd, DP_ATTACK);
    os << "Please enter your target:" << endl;
    int R1, C1;
    is >> R1 >> C1;
    while (R1 < 0 || C1 < 0 || R1 >= field.getHeight() || C1 >= field.getWidth() || !grd[R1][C1]){
        os << "Not a valid target" << endl << "Please enter your target:" << endl;
        is >> R1 >> C1;
    }
    if (u->getSymbol() == "S"){
        if (grd[R1][C1]){
            field.getUnit(R1,C1)->subHP(1);
        }
    }
    else if (u->getSymbol() == "T"){
        if (field.getUnit(R1,C1) != nullptr){
            int adj_r, adj_c;
            if (C1 == uC){
                adj_c = uC;
                if (R1 < uR)    adj_r = R1 - 1;
                else    adj_r = R1 + 1;
            }
            else if (R1 == uR){
                adj_r = uR;
                if (C1 < uC)    adj_c = C1 - 1;
                else    adj_c = C1 + 1;
            }
            if (adj_r < 0 || adj_r >= field.getHeight() || adj_c < 0 || adj_c >= field.getWidth()){
                field.getUnit(R1,C1)->subHP(u->getATK());
                if (field.getUnit(R1,C1)->getHP() <= 0){
                    field.killUnit(R1,C1);
                }
            }
            else{
                if (field.getUnit(adj_r,adj_c) != nullptr){
                    field.getUnit(R1,C1)->subHP(u->getATK() + 1);
                    field.getUnit(adj_r,adj_c)->subHP(1);
                    if (field.getUnit(R1,C1)->getHP() <= 0)    field.killUnit(R1,C1);
                    if (field.getUnit(adj_r,adj_c)->getHP() <= 0)   field.killUnit(adj_r,adj_c);
                }
                else if (field.getTerrain(adj_r,adj_c).get_ttype() == OCEAN){
                    if (!(field.getUnit(R1,C1)->getSymbol() == "b" || field.getUnit(R1,C1)->getSymbol() == "F"))
                        field.killUnit(R1,C1);
                    else{
                        field.getUnit(R1,C1)->subHP(u->getATK());
                        field.moveUnit(R1,C1,adj_r,adj_c);
                        field.getUnit(adj_r,adj_c)->setCoord(adj_r,adj_c);
                        if (field.getUnit(adj_r,adj_c)->getHP() <= 0)   field.killUnit(adj_r,adj_c);
                    }
                }
                else if (field.getTerrain(adj_r,adj_c).get_ttype() == MOUNTAIN){
                    field.set_terrains(adj_r,adj_c,'P');
                    field.getUnit(R1,C1)->subHP(u->getATK() + 1);
                    if (field.getUnit(R1,C1)->getHP() <= 0)   field.killUnit(R1,C1);
                }
                else if (field.getTerrain(adj_r,adj_c).get_ttype() == PLAIN){
                    field.getUnit(R1,C1)->subHP(u->getATK());
                    field.moveUnit(R1,C1,adj_r,adj_c);
                    field.getUnit(adj_r,adj_c)->setCoord(adj_r,adj_c);
                    if (field.getUnit(adj_r,adj_c)->getHP() <= 0)   field.killUnit(adj_r,adj_c);
                }
            }
        }
        else if (field.getTerrain(R1,C1).get_ttype() == MOUNTAIN){
            field.set_terrains(R1,C1,'P');
        }
    }
    return true;
}

// Convert field to costs
// The cost should depend on the terrain type and unit type
Grid<int> getFieldCosts(const Field& field, Unit* u)
{
    int h = field.getHeight();
    int w = field.getWidth();
    Grid<int> costs(h, w);

    for (int i = 0; i < h; i++)
        for (int j = 0; j < w; j++){
            if (field.getTerrain(i,j).get_ttype() == MOUNTAIN || field.getTerrain(i,j).get_ttype() == OCEAN || field.getUnit(i,j) != nullptr)
                costs[i][j] = 100;
            else
                costs[i][j] = 1;
        }
    costs[u->getRow()][u->getCol()] = 0;
    return costs;
}
