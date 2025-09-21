#ifndef TERRAIN_H_INCLUDED
#define TERRAIN_H_INCLUDED

#include <string>

// TerrainType
enum TerrainType {PLAIN, MOUNTAIN, OCEAN, WOOD};

class Terrain {
public:
    Terrain();

    Terrain(TerrainType t);

    std::string getSymbol();

    TerrainType get_ttype();
private:
    TerrainType ttype;
};

#endif // TERRAIN_H_INCLUDED
