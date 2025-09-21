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
        while (field.getUnit(R,C) == nullptr){
            os << "No unit at (" << R << ", " << C << ")!" << endl
                << "Please select a unit:" << endl;
            is >> R >> C;
        }
        os << "1.Move 2.Skip" << endl << "Select your action:" << endl;
        int N;
        is >> N;
        while (N != 1 && N != 2){
            os << "Invalid action!" << endl << "Select your action:" << endl;
            is >> N;
        }
        if (N == 1){
            bool alreadyMoved = performMove(os,is,field,field.getUnit(R,C));
            //assert(alreadyMoved);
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

            if (u != nullptr) sym += u->getSymbol();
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
