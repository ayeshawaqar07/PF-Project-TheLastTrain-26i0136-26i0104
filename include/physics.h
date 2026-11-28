#ifndef PHYSICS_H
#define PHYSICS_H

#include "state.h"

// Movement validation, connectivity & resource adjustments
bool isDirectlyConnected(int fromF, int fromR, int toF, int toR,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         char& outConnType);

// cgecks Item requirements for a connection (only the locked door will need the Master Key)
bool canTraverse(char connType, const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount);

void getConnectionCost(char connType, int& deltaEnergy, int& deltaTime); //time energy cost for connection
void applyResourceDelta(int& energy, int& time, int deltaEnergy, int deltaTime); //updates energy time
void applyScoreDelta(int& score, int deltaScore); // update player score

bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount, char itemSymbol); //check if has item in inventory
bool addItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol); //add item to inventory
bool removeItem(char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount, char itemSymbol); //removes item from inventory

// checks for items lying in room
bool hasRoomEntity(const char* entities, int count, char symbol);
bool removeRoomEntity(char* entities, int& count, char symbol);

#endif // PHYSICS_H

