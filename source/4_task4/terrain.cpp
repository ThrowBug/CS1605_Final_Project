#include <cassert>
#include "terrain.h"

// Constructor
Terrain::Terrain(): ttype(PLAIN) {}

Terrain::Terrain(TerrainType t): ttype(t){}

std::string Terrain::getSymbol() {
    switch (ttype) {
        case PLAIN:
            return "  ";
        case MOUNTAIN:
            return "/\\";
        case OCEAN:
            return "~~";
        case WOOD:
            return "\\/";
    }

  // assert(false);
    return "";
}

TerrainType Terrain::get_ttype(){
    return ttype;
}
