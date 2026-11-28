#include "physics.h"
#include "switches.h"
#include "util.h"

// Movement validation and resource adjustments without structures

//checking if room is within building limits
static bool inBounds(int f, int r) {
    return f >= 1 && f <= NUM_FLOORS && r >= 1 && r <= ROOMS_PER_FLOOR;
}

//checks if rooms are directly connected or not
bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType) {

    outConnType = CONN_NONE;

    if (!inBounds(fromF, fromR) || !inBounds(toF, toR)) 
       return false;

    if (fromF == toF && fromR == toR) 
       return false;

    if (fromF == toF) {                       // same floor: neighbouring rooms only
        int diff = toR - fromR;

        if (diff != 1 && diff != -1) 
            return false;

        int left = (fromR < toR) ? fromR : toR;
        char c = horizontalConn[fromF - 1][left - 1];
        outConnType = c;

      return c == CONN_DOOR || c == CONN_WINDOW || c == CONN_LOCKED_DOOR;
    }

    int lowF = (fromF < toF) ? fromF : toF;
    int highF = (fromF < toF) ? toF : fromF;

    if (fromR == 1 && toR == 1 && highF == lowF + 1 &&  // staircase S1, S2, S3
        (lowF == 1 || lowF == 2 || lowF == 4)) {

        outConnType = CONN_STAIRS;
        return true;
    }

    if ((fromR == 2 || fromR == 3) && (toR == 2 || toR == 3) && canUseLift1(fromF, toF)) {
        outConnType = CONN_LIFT1;
        return true;
    }
    if (fromR == 4 && toR == 4 && canUseLift2(fromF, toF, true, 0)) {  // lift stops exist
        outConnType = CONN_LIFT2;
        return true;
    }
    return false;
}

//checks item requirements for connection
bool canTraverse(char connType, const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount) {
    if (connType == CONN_LOCKED_DOOR) 
       return unlockFloor3Door(inventory, inventoryCount);

 return true;
}

//checks what is cost of the connection
void getConnectionCost(char connType, int& deltaEnergy, int& deltaTime) {
    if (connType == CONN_WINDOW) 
    {
        deltaEnergy = COST_MOVE_WINDOW_ENERGY;
         deltaTime = COST_MOVE_WINDOW_TIME; }

    else if (connType == CONN_LIFT1 || connType == CONN_LIFT2) {
        deltaEnergy = COST_MOVE_LIFT_ENERGY;
        deltaTime = COST_MOVE_LIFT_TIME;
    }
    else {     // doors, locked door, stairs
        deltaEnergy = COST_MOVE_ORDINARY_ENERGY; deltaTime = COST_MOVE_ORDINARY_TIME;
   }
}

//updates energy time etc
void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime) {

    energy = clampInt(energy + deltaEnergy, 0, MAX_ENERGY);
    time = clampInt(time + deltaTime, 0, MAX_TIME);
}

//updates score
void applyScoreDelta(int& score, int deltaScore) {
    score = clampInt(score + deltaScore, 0, MAX_SCORE);
}

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol) {
    for (int i = 0; i < inventoryCount; i++)
        if (inventory[i] == itemSymbol) 
           return true;
  return false;
}

//adds item to inventory
bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    if (inventoryCount >= MAX_INVENTORY_CAPACITY)
       return false;

    inventory[inventoryCount] = itemSymbol;
    inventoryCount++;

  return true;
}

//removes item from inventory
bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol) {
    for (int i = 0; i < inventoryCount; i++) {

        if (inventory[i] == itemSymbol) {
            for (int j = i; j < inventoryCount - 1; j++) 
               inventory[j] = inventory[j + 1];
             
               inventoryCount--;

            return true;
         }
     }
  return false;
}

//checks if room has entity
bool hasRoomEntity(const char* entities, int count, char symbol) {
    for (int i = 0; i < count; i++)
        if (entities[i] == symbol) return true;
    return false;
}

// Removes only the first matching entity (so if 2 energy packs one stays)
bool removeRoomEntity(char* entities, int& count, char symbol) {
    for (int i = 0; i < count; i++) {
        if (entities[i] == symbol) {
            for (int j = i; j < count - 1; j++) 
               entities[j] = entities[j + 1];

            count--;

            entities[count] = ENT_NONE;
         return true;
        }
    }
    return false;
}
