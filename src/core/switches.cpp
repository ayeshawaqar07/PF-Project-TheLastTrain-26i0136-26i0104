#include "switches.h"
#include "physics.h"
#include "util.h"

// Door lock mechanics, lifts, and cabinet verification without structures

// Lift 1 runs between floors 1 and 2 only, always powered
bool canUseLift1(int fromFloor, int toFloor) {
    return (fromFloor == 1 && toFloor == 2) || (fromFloor == 2 && toFloor == 1);
}

// if floor is served by lift 2
static bool isLift2Floor(int f) {
    return f == 2 || f == 4 || f == 5;
}

// Lift 2 stops at floors 2, 4, 5 (skipping 3) requires power or an emergency trip.
bool canUseLift2(int fromFloor, int toFloor, bool lift2Operational, int emergencyTripsLeft) {
    if (!isLift2Floor(fromFloor) || !isLift2Floor(toFloor) || fromFloor == toFloor) 
       return false;

  return lift2Operational || emergencyTripsLeft > 0;
}

//checking if master key in inventory opens door
bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount) {
    return hasItem(inventory, inventoryCount, ENT_MASTER_KEY);
}

//lift 2 fully operational or not
bool isLift2Operational(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                        const bool objectives[NUM_OBJECTIVES]) {
    return objectives[OBJ_FUSE_INSTALLED] && hasItem(inventory, inventoryCount, ENT_LIFT_PASS);
}

bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                             bool objectives[NUM_OBJECTIVES], int& score) {

    if (!hasItem(inventory, inventoryCount, ENT_FUSE)) 
       return false; //if no fuse return false

    removeItem(inventory, inventoryCount, ENT_FUSE); //removes fuse from inventory
    objectives[OBJ_FUSE_INSTALLED] = true;  //marks installation as complete
    applyScoreDelta(score, SCORE_INSTALL_FUSE); //fuse installation bonus score
    objectives[OBJ_LIFT2_ACTIVE] = isLift2Operational(inventory, inventoryCount, objectives); //checking list2 operational or not
    return true; 
}

bool verifyCabinetCode(const char* enteredCode, const bool objectives[NUM_OBJECTIVES]) {
    if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7]) 
       return false;

    return stringEquals(enteredCode, CABINET_CODE); //comparing codes
}
