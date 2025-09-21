#include <cassert>
#include "field.h"

// Constructor
Field::Field(int h, int w)
    : units(h, w), terrains(h, w) {}


// Destructor
// Reclaim all the units
Field::~Field()
{
    for (size_t i = 0; i < units.numRows(); i++)
    for (size_t j = 0; j < units.numCols(); j++)
        if (units[i][j] != nullptr)
            delete units[i][j];
}

// Get the height of the field
size_t Field::getHeight() const
{
    return units.numRows();
}

// Get the width of the field
size_t Field::getWidth() const
{
    return units.numCols();
}

// Get the unit at row and col
Unit* Field::getUnit(int row, int col) const
{
    assert (units.inBounds(row, col));

    return units[row][col];
}

// Get the terrain at row and col
Terrain Field::getTerrain(int row, int col) const
{
    return terrains[row][col];
}


bool Field::moveUnit(int srow, int scol, int trow, int tcol)
{
    assert (units.inBounds(srow, scol));
    assert (units.inBounds(trow, tcol));
    if (units[trow][tcol] != nullptr) return false;
    units[trow][tcol] = units[srow][scol];
    units[srow][scol] = nullptr;
    return true;
}

void Field::set_terrains(int row, int col, const char T){
    switch (T){
        case 'O':
            terrains.set_value(row,col,Terrain(OCEAN));
            break;
        case 'M':
            terrains.set_value(row,col,Terrain(MOUNTAIN));
            break;
        case 'P':
            terrains.set_value(row,col,Terrain(PLAIN));
            break;
        case 'W':
            terrains.set_value(row,col,Terrain(WOOD));
            break;
    }
}

void Field::set_units(int row, int col, const char U){
    switch (U){
        case 'S':
            units.set_value(row,col,new Unit(SOLDIER,true,row,col));
            break;
        case 'T':
            units.set_value(row,col,new Unit(TANK,true,row,col));
            break;
        case 'B':
            units.set_value(row,col,new Unit(BEE,false,row,col));
            break;
        case 'F':
            units.set_value(row,col,new Unit(FIGHTER,true,row,col));
            break;
        case 'H':
            units.set_value(row,col,new Unit(HYDRALISK,false,row,col));
            break;
    }
}

void Field::killUnit(int row, int col){
    delete units[row][col];
    units[row][col] = nullptr;
}
