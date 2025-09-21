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
int checkVictory(const Field& field);
int minDist(const Field& field, int tr, int tc);
int absSub(int n, int m);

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
    while (is){
        displayField(os, field);
        //check victory
        int vicCondition = checkVictory(field);
        if (vicCondition == 1){
            os << "Won" << endl;
            break;
        }
        else if (vicCondition == 2){
            os << "Failed" << endl;
            break;
        }
        //reset actable condition
        for (int i = 0; i < field.getHeight(); ++i){
            for (int j = 0; j < field.getWidth(); ++j){
                if (field.getUnit(i,j) != nullptr){
                    field.getUnit(i,j)->setCanMove(1);
                    field.getUnit(i,j)->setCanAttack(1);
                }
            }
        }
        //player's turn
        while (true){
            bool actable = 0;
            Grid<bool> actableUnit(field.getHeight(),field.getWidth(),0);
            for (int i = 0; i < field.getHeight(); ++i){
                for (int j = 0; j < field.getWidth(); ++j){
                    Unit* up = field.getUnit(i,j);
                    if (up != nullptr && up->getSide() &&
                        (up->getCanMove() || up->getCanAttack()) ){
                        actableUnit[i][j] = 1;
                        actable = 1;
                    }
                }
            }
            if (!actable){
                os << "No more actable units." << endl;
                break;
            }
            else{
                displayField(os,field,actableUnit,DP_ACTABLE);
                os << "End this turn (y,n)?" << endl;
                char endTurn;
                is >> endTurn;
                if (endTurn == 'y')    break;
                else{
                    os << "Please select a unit:" << endl;
                    int R, C;
                    is >> R >> C;
                    Unit* up = field.getUnit(R,C);
                    while (up == nullptr || !up->getSide() ||
                           (!up->getCanMove() && !up->getCanAttack()) ){
                        if (up == nullptr)
                            os << "No unit at (" << R << ", " << C << ")!" << endl;
                        else if (!up->getSide())
                            os << "Unit at (" << R << ", " << C << ") is an enemy!" << endl;
                        else
                            os << "Unit at (" << R << ", " << C << ") is not actable!" << endl;
                        os << "Please select a unit:" << endl;
                        is >> R >> C;
                        up = field.getUnit(R,C);
                    }
                    if (up->getCanMove()){
                        os << "1.Move ";
                        if (up->getCanAttack()){
                            os << "2.Attack 3.Skip" << endl << "Select your action:" << endl;
                            int N;
                            is >> N;
                            while (N != 1 && N != 2 && N != 3){
                                os << "Invalid action!" << endl << "Select your action:" << endl;
                                is >> N;
                            }
                            if (N == 1){
                                bool alreadyMoved = performMove(os,is,field,up);
                                assert(alreadyMoved);
                                up->setCanMove(0);
                            }
                            else if (N == 2){
                                bool alreadyAttacked = performAttack(os,is,field,up);
                                assert(alreadyAttacked);
                                up->setCanAttack(0);
                            }
                        }
                        else{
                            os << "2.Skip" << endl << "Select your action:" << endl;
                            int N;
                            is >> N;
                            while (N != 1 && N != 2){
                                os << "Invalid action!" << endl << "Select your action:" << endl;
                                is >> N;
                            }
                            if (N == 1){
                                bool alreadyMoved = performMove(os,is,field,up);
                                assert(alreadyMoved);
                                up->setCanMove(0);
                            }
                        }
                    }
                    else{
                        assert(up->getCanAttack());
                        os << "1.Attack 2.Skip" << endl << "Select your action:" << endl;
                        int N;
                        is >> N;
                        while (N != 1 && N != 2){
                            os << "Invalid action!" << endl << "Select your action:" << endl;
                            is >> N;
                        }
                        if (N == 1){
                            bool alreadyAttacked = performAttack(os,is,field,up);
                            assert(alreadyAttacked);
                            up->setCanAttack(0);
                        }
                    }
                }
            }
        }
        //enemy's turn
        vicCondition = checkVictory(field);
        if (vicCondition == 0){
            bool cont = 1;
            for (int i = 0; i < field.getHeight(); ++i){
                if (!cont)  break;
                for (int j = 0; j < field.getWidth(); ++j){
                    if (field.getUnit(i,j) != nullptr && !field.getUnit(i,j)->getSide() && field.getUnit(i,j)->getCanMove()){
                        Unit* up = field.getUnit(i,j);
                        Grid<bool> grd = searchReachable(getFieldCosts(field, up),
                                            up->getRow(), up->getCol(), up->getMovPoints());
                        int tr, tc;
                        int preDist = field.getHeight() + field.getWidth() - 1;
                        for (int k = 0; k < field.getHeight(); ++k){
                            for (int l = 0; l < field.getWidth(); ++l){
                                if (grd[k][l] && minDist(field,k,l) < preDist){
                                    preDist = minDist(field,k,l);
                                    tr = k;
                                    tc = l;
                                }
                            }
                        }
                        assert(preDist < field.getHeight() + field.getWidth() - 1);
                        field.moveUnit(i,j,tr,tc);
                        up = field.getUnit(tr,tc);
                        up->setCoord(tr,tc);
                        up->setCanMove(0);
                        bool exuAttack = 0;
                        int direction = 0;
                        int R1, C1;
                        if (tr > 0 && field.getUnit(tr - 1,tc) != nullptr && field.getUnit(tr - 1,tc)->getSide()){
                            exuAttack = 1;
                            R1 = tr - 1;
                            C1 = tc;
                            direction = 1;
                        }
                        else if (tc > 0 && field.getUnit(tr,tc - 1) != nullptr && field.getUnit(tr,tc - 1)->getSide()){
                            exuAttack = 1;
                            R1 = tr;
                            C1 = tc - 1;
                            direction = 2;
                        }
                        else if (tc < field.getWidth() - 1 && field.getUnit(tr,tc + 1) != nullptr && field.getUnit(tr,tc + 1)->getSide()){
                            exuAttack = 1;
                            R1 = tr;
                            C1 = tc + 1;
                            direction = 3;
                        }
                        else if (tr < field.getHeight() - 1 && field.getUnit(tr + 1,tc) != nullptr && field.getUnit(tr + 1,tc)->getSide()){
                            exuAttack = 1;
                            R1 = tr + 1;
                            C1 = tc;
                            direction = 4;
                        }
                        if (exuAttack){
                            field.getUnit(R1,C1)->subHP(up->getATK());
                            if (up->getSymbol() == "h"){
                                if (direction == 1 && R1 >= 1){
                                    if (field.getUnit(R1 - 1,C1) != nullptr){
                                        field.getUnit(R1 - 1,C1)->subHP(1);  if (field.getUnit(R1 - 1,C1)->getHP() <= 0) field.killUnit(R1 - 1,C1);
                                        field.getUnit(R1,C1)->subHP(1);  if (field.getUnit(R1,C1)->getHP() <= 0) field.killUnit(R1,C1);
                                    }
                                    else{
                                        field.moveUnit(R1,C1,R1 - 1,C1);
                                        field.getUnit(R1 - 1,C1)->setCoord(R1 - 1,C1);
                                        if (!field.getUnit(R1 - 1,C1)->inAir() && field.getTerrain(R1 - 1,C1).get_ttype() == OCEAN
                                            || field.getUnit(R1 - 1,C1)->getHP() <= 0)
                                            field.killUnit(R1 - 1,C1);
                                    }
                                }
                                if (direction == 2 && C1 >= 1){
                                    if (field.getUnit(R1,C1 - 1) != nullptr){
                                        field.getUnit(R1,C1 - 1)->subHP(1);  if (field.getUnit(R1,C1 - 1)->getHP() <= 0) field.killUnit(R1,C1 - 1);
                                        field.getUnit(R1,C1)->subHP(1);  if (field.getUnit(R1,C1)->getHP() <= 0) field.killUnit(R1,C1);
                                    }
                                    else{
                                        field.moveUnit(R1,C1,R1,C1 - 1);
                                        field.getUnit(R1,C1 - 1)->setCoord(R1,C1 - 1);
                                        if (!field.getUnit(R1,C1 - 1)->inAir() && field.getTerrain(R1,C1 - 1).get_ttype() == OCEAN
                                            || field.getUnit(R1,C1 - 1)->getHP() <= 0)
                                            field.killUnit(R1,C1 - 1);
                                    }
                                }
                                if (direction == 3 && C1 <= field.getWidth() - 2){
                                    if (field.getUnit(R1,C1 + 1) != nullptr){
                                        field.getUnit(R1,C1 + 1)->subHP(1);  if (field.getUnit(R1,C1 + 1)->getHP() <= 0) field.killUnit(R1,C1 + 1);
                                        field.getUnit(R1,C1)->subHP(1);  if (field.getUnit(R1,C1)->getHP() <= 0) field.killUnit(R1,C1);
                                    }
                                    else{
                                        field.moveUnit(R1,C1,R1,C1 + 1);
                                        field.getUnit(R1,C1 + 1)->setCoord(R1,C1 + 1);
                                        if (!field.getUnit(R1,C1 + 1)->inAir() && field.getTerrain(R1,C1 + 1).get_ttype() == OCEAN
                                            || field.getUnit(R1,C1 + 1)->getHP() <= 0)
                                            field.killUnit(R1,C1 + 1);
                                    }
                                }
                                if (direction == 4 && R1 <= field.getHeight() - 2){
                                    if (field.getUnit(R1 + 1,C1) != nullptr){
                                        field.getUnit(R1 + 1,C1)->subHP(1);  if (field.getUnit(R1 + 1,C1)->getHP() <= 0) field.killUnit(R1 + 1,C1);
                                        field.getUnit(R1,C1)->subHP(1);  if (field.getUnit(R1,C1)->getHP() <= 0) field.killUnit(R1,C1);
                                    }
                                    else{
                                        field.moveUnit(R1,C1,R1 + 1,C1);
                                        field.getUnit(R1 + 1,C1)->setCoord(R1 + 1,C1);
                                        if (!field.getUnit(R1 + 1,C1)->inAir() && field.getTerrain(R1 + 1,C1).get_ttype() == OCEAN
                                            || field.getUnit(R1 + 1,C1)->getHP() <= 0)
                                            field.killUnit(R1 + 1,C1);
                                    }
                                }
                            }
                            if (field.getUnit(R1,C1) != nullptr && field.getUnit(R1,C1)->getHP() <= 0) field.killUnit(R1,C1);
                        }
                    }
                    vicCondition = checkVictory(field);
                    if (vicCondition == 1){
                        cont = 0;
                        break;
                    }
                    else if (vicCondition == 2){
                        cont = 0;
                        break;
                    }
                }
            }
        }
        //Wood effect
        for (int i = 0; i < field.getHeight(); ++i){
            for (int j = 0; j < field.getWidth(); ++j){
                if (field.getTerrain(i,j).get_ttype() == WOOD){
                    int up, down, left, right;
                    if (i - 2 >= 0)         up = i - 2;
                    else if (i - 1 == 0)    up = i - 1;
                    else                    up = i;
                    if (i + 2 <= field.getHeight() - 1)         down = i + 2;
                    else if (i + 1 == field.getHeight() - 1)    down = i + 1;
                    else                                        down = i;
                    if (j - 2 >= 0)         left = j - 2;
                    else if (j - 1 == 0)    left = j - 1;
                    else                    left = j;
                    if (j + 2 <= field.getWidth() - 1)         right = j + 2;
                    else if (j + 1 == field.getHeight() - 1)    right = j + 1;
                    else                                        right = j;
                    for (int k = up; k <= down; ++k){
                        for (int l = left; l <= right; ++l){
                            if (field.getUnit(k,l) != nullptr){
                                field.getUnit(k,l)->subHP(-1);
                            }
                        }
                    }
                }
            }
        }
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
    else if (dp == DP_ACTABLE)  return "+";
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
    else if (u->getSymbol() == "F"){
        if (uR >= 2)                        grd[uR - 2][uC] = 1;
        if (uR <= field.getHeight() - 3)    grd[uR + 2][uC] = 1;
        if (uC >= 2)                        grd[uR][uC - 2] = 1;
        if (uC <= field.getWidth() - 3)     grd[uR][uC + 2] = 1;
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
        if (field.getUnit(R1,C1) != nullptr){
            field.getUnit(R1,C1)->subHP(u->getATK());
            if (field.getUnit(R1,C1)->getHP() <= 0)
                field.killUnit(R1,C1);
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
    else if (u->getSymbol() == "F"){
        if (field.getUnit(R1,C1) != nullptr){
            field.getUnit(R1,C1)->subHP(u->getATK());
            if (field.getUnit(R1,C1)->getHP() <= 0)     field.killUnit(R1,C1);
        }
        if (R1 >= 1 && field.getUnit(R1 - 1,C1) != nullptr){
            if (R1 >= 2 && field.getUnit(R1 - 2,C1) != nullptr){
                field.getUnit(R1 - 1,C1)->subHP(1); if (field.getUnit(R1 - 1,C1)->getHP() <= 0) field.killUnit(R1 - 1,C1);
                field.getUnit(R1 - 2,C1)->subHP(1); if (field.getUnit(R1 - 2,C1)->getHP() <= 0) field.killUnit(R1 - 2,C1);
            }
            else if (field.getUnit(R1 - 1,C1)->inAir() && field.getTerrain(R1 - 2,C1).get_ttype() == OCEAN ||
                     field.getTerrain(R1 - 2,C1).get_ttype() == PLAIN){
                field.moveUnit(R1 - 1,C1,R1 - 2,C1);
                field.getUnit(R1 - 2,C1)->setCoord(R1 - 2,C1);
            }
            else if (R1 >= 2 && field.getTerrain(R1 - 2,C1).get_ttype() == OCEAN && !field.getUnit(R1 - 1,C1)->inAir()){
                field.killUnit(R1 - 1,C1);
            }
            else if (R1 >= 2 && field.getTerrain(R1 - 2,C1).get_ttype() == MOUNTAIN){
                field.getUnit(R1 - 1,C1)->subHP(1);
                field.set_terrains(R1 - 2,C1,'P');
            }
        }
        if (R1 <= field.getHeight() - 2 && field.getUnit(R1 + 1,C1) != nullptr){
            if (R1 <= field.getHeight() - 3 && field.getUnit(R1 + 2,C1) != nullptr){
                field.getUnit(R1 + 1,C1)->subHP(1); if (field.getUnit(R1 + 1,C1)->getHP() <= 0) field.killUnit(R1 + 1,C1);
                field.getUnit(R1 + 2,C1)->subHP(1); if (field.getUnit(R1 + 2,C1)->getHP() <= 0) field.killUnit(R1 + 2,C1);
            }
            else if (field.getUnit(R1 + 1,C1)->inAir() && field.getTerrain(R1 + 2,C1).get_ttype() == OCEAN ||
                     field.getTerrain(R1 + 2,C1).get_ttype() == PLAIN){
                field.moveUnit(R1 + 1,C1,R1 + 2,C1);
                field.getUnit(R1 + 2,C1)->setCoord(R1 + 2,C1);
            }
            else if (R1 <= field.getHeight() - 3 && field.getTerrain(R1 + 2,C1).get_ttype() == OCEAN && !field.getUnit(R1 + 1,C1)->inAir()){
                field.killUnit(R1 + 1,C1);
            }
            else if (R1 <= field.getHeight() - 3 && field.getTerrain(R1 + 2,C1).get_ttype() == MOUNTAIN){
                field.getUnit(R1 + 1,C1)->subHP(1);
                field.set_terrains(R1 + 2,C1,'P');
            }
        }
        if (C1 >= 1 && field.getUnit(R1,C1 - 1) != nullptr){
            if (C1 >= 2 && field.getUnit(R1,C1 - 2) != nullptr){
                field.getUnit(R1,C1 - 1)->subHP(1); if (field.getUnit(R1,C1 - 1)->getHP() <= 0) field.killUnit(R1,C1 - 1);
                field.getUnit(R1,C1 - 2)->subHP(1); if (field.getUnit(R1,C1 - 2)->getHP() <= 0) field.killUnit(R1,C1 - 2);
            }
            else if (field.getUnit(R1,C1 - 1)->inAir() && field.getTerrain(R1,C1 - 2).get_ttype() == OCEAN ||
                     field.getTerrain(R1,C1 - 2).get_ttype() == PLAIN){
                field.moveUnit(R1,C1 - 1,R1,C1 - 2);
                field.getUnit(R1,C1 - 2)->setCoord(R1,C1 - 2);
            }
            else if (C1 >= 2 && field.getTerrain(R1,C1 - 2).get_ttype() == OCEAN && !field.getUnit(R1,C1 - 1)->inAir()){
                field.killUnit(R1,C1 - 1);
            }
            else if (C1 >= 2 && field.getTerrain(R1,C1 - 2).get_ttype() == MOUNTAIN){
                field.getUnit(R1,C1 - 1)->subHP(1);
                field.set_terrains(R1,C1 - 2,'P');
            }
        }
        if (C1 <= field.getHeight() - 2 && field.getUnit(R1,C1 + 1) != nullptr){
            if (C1 <= field.getHeight() - 3 && field.getUnit(R1,C1 + 2) != nullptr){
                field.getUnit(R1,C1 + 1)->subHP(1); if (field.getUnit(R1,C1 + 1)->getHP() <= 0) field.killUnit(R1,C1 + 1);
                field.getUnit(R1,C1 + 2)->subHP(1); if (field.getUnit(R1,C1 + 2)->getHP() <= 0) field.killUnit(R1,C1 + 2);
            }
            else if (field.getUnit(R1,C1 + 1)->inAir() && field.getTerrain(R1,C1 + 2).get_ttype() == OCEAN ||
                     field.getTerrain(R1,C1 + 2).get_ttype() == PLAIN){
                field.moveUnit(R1,C1 + 1,R1,C1 + 2);
                field.getUnit(R1,C1 + 2)->setCoord(R1,C1 + 2);
            }
            else if (C1 <= field.getWidth() - 3 && field.getTerrain(R1,C1 + 2).get_ttype() == OCEAN && !field.getUnit(R1,C1 + 1)->inAir()){
                field.killUnit(R1,C1 + 1);
            }
            else if (C1 <= field.getWidth() - 3 && field.getTerrain(R1,C1 + 2).get_ttype() == MOUNTAIN){
                field.getUnit(R1,C1 + 1)->subHP(1);
                field.set_terrains(R1,C1 + 2,'P');
            }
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
            if (field.getTerrain(i,j).get_ttype() == MOUNTAIN ||
                (field.getTerrain(i,j).get_ttype() == OCEAN && !u->inAir()) ||
                field.getTerrain(i,j).get_ttype() == WOOD && u->inAir() ||
                field.getUnit(i,j) != nullptr)
                costs[i][j] = 100;
            else
                costs[i][j] = 1;
        }
    costs[u->getRow()][u->getCol()] = 0;
    return costs;
}

int checkVictory(const Field& field){
    bool enemyExist = 0, playerExist = 0;
    for (int i = 0; i < field.getHeight(); ++i){
        for (int j = 0; j < field.getWidth(); ++j){
            if (field.getUnit(i,j) != nullptr){
                if (field.getUnit(i,j)->getSide())    playerExist = 1;
                else    enemyExist = 1;
            }
        }
    }
    if (!enemyExist)    return 1;
    if (!playerExist)   return 2;
    return 0;
}

int minDist(const Field& field, int tr, int tc){
    int result = field.getHeight() + field.getWidth() - 1;
    for (int i = 0; i < field.getHeight(); ++i){
        for (int j = 0; j < field.getWidth(); ++j){
            if (field.getUnit(i,j) != nullptr && field.getUnit(i,j)->getSide()){
                if (absSub(i,tr) + absSub(j,tc) < result){
                    result = absSub(i,tr) + absSub(j,tc);
                }
            }
        }
    }
    return result;
}

int absSub(int n, int m){
    if (n >= m) return n - m;
    return m - n;
}
