
#include "viewer_iface.h"
#include "level.h"
#include "util.h"
#include <iostream>

using namespace std;

// Terminal UI and dashboard rendering using primitive parameters

static void printBar(int value, int maxValue) {
    const int width = 20;
    int filled = value * width / maxValue;
    cout << "[";
    for (int i = 0; i < width; i++)
     cout << (i < filled ? '#' : '.');
    cout << "]";
}

void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft) {
    printHeader("THE LAST TRAIN");
    cout << " Location : F" << playerFloor << "-R" << playerRoom << " (" << getRoomName(playerFloor, playerRoom) << ")\n";
    cout << " Energy   : " << energy << "/" << MAX_ENERGY << " ";

    printBar(energy, MAX_ENERGY);
    cout << "\n Time     : " << time << "/" << MAX_TIME << " ";

    printBar(time, MAX_TIME);
    cout << "\n Score    : " << score << "/" << MAX_SCORE << "    Emergency lift trips: " << emergencyTripsLeft << "\n";
    cout << " Inventory: ";

    if (inventoryCount == 0)
     cout << "(empty)";
    for (int i = 0; i < inventoryCount; i++) {
        if (i > 0) cout << ", ";
        cout << getEntityName(inventory[i]) << " " << inventory[i];
    }
    cout << "\n\n";
}

void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount) {
    cout << " Here (F" << floor << "-R" << room << "): ";
    if (entityCount == 0)
     cout << "nothing of interest";
    for (int i = 0; i < entityCount; i++) {
        if (i > 0) cout << ", ";
        char s = roomEntities[floor - 1][room - 1][i];
        cout << getEntityName(s) << " " << s;
    }
    cout << "\n";
}

static void printBorder() {
    cout << "      +";
    for (int r = 0; r < ROOMS_PER_FLOOR; r++)
     cout << "-----------+";
    cout << "\n";
}

void renderAsciiBuilding(int playerFloor, int playerRoom,
                         const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    printBorder();
    for (int f = NUM_FLOORS; f >= 1; f--) {
        // Line 1: room labels, [P] marks the player, connectors between rooms
        cout << "  F" << f << "  |";
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
            cout << " F" << f << "-R" << r << " ";
            if (f == playerFloor && r == playerRoom)
             cout << "[P] ";
            else
             cout << "    ";
            if (r < ROOMS_PER_FLOOR) {
                char c = horizontalConn[f - 1][r - 1];
                if (c == CONN_NONE)
                 c = '|';
                if (r == 2 && (f == 1 || f == 2))
                 c = '1';       // Lift 1 shaft (no walk-through)
                cout << c;
            } else {
                cout << "|";
            }
        }
        cout << "\n";
        // Line 2: the entity symbols lying in each room
        cout << "      |";
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
            char cell[12] = "           ";
            for (int e = 0; e < entityCounts[f - 1][r - 1]; e++)
             cell[1 + 2 * e] = roomEntities[f - 1][r - 1][e];
            cout << cell << "|";
        }
        cout << "\n";
        printBorder();
    }
    cout << " D door  W window  L locked door  # wall  1 Lift 1 shaft  [P] you\n";
    cout << " Stairs: F1R1-F2R1, F2R1-F3R1, F4R1-F5R1 | Lift 1: F1/F2 rooms R2,R3\n";
    cout << " Lift 2: F2-R4, F4-R4, F5-R4\n\n";
}

static void box(bool done, const char* text) {
    cout << "[" << (done ? 'x' : ' ') << "]" << text << " ";
}

void renderObjectivesChecklist(const bool o[NUM_OBJECTIVES]) {
    cout << " Objectives: ";
    box(o[OBJ_MASTER_KEY], "Key");
    box(o[OBJ_CLUE_4], "Clue4");
    box(o[OBJ_CLUE_2], "Clue2");
    box(o[OBJ_CLUE_7], "Clue7");
    box(o[OBJ_CABINET_UNLOCKED], "Cabinet");
    box(o[OBJ_TRAIN_KEY], "TrainKey");
    cout << "\n             ";
    box(o[OBJ_FUSE_INSTALLED], "Fuse");
    box(o[OBJ_LIFT_PASS], "LiftPass");
    box(o[OBJ_PASSENGER_RESCUED], "Passenger");
    box(o[OBJ_CAT_SECURED], "Cat");
    box(o[OBJ_TRAIN_PREPARED], "Train");
    cout << "\n";
}

void renderHelp() {
    cout << "Commands:\n"
              << "  move <floor> <room>   go to a connected room        (e.g. move 1 2)\n"
              << "  inspect               search the room (finds clue digits)\n"
              << "  collect <item>        pick up an item by symbol or name (e.g. collect <  or  collect key)\n"
              << "  use <item>            use a carried item here      (e.g. use fuse, use kit, use carrier)\n"
              << "  unlock <code>         enter the cabinet code in F5-R1\n"
              << "  save / load           save or reload ./out/savegame.txt\n"
              << "  quit                  save and exit\n"
              << "  help                  show this list\n"
              << "Names: key pack toolkit fuse pass kit card carrier token trainkey\n"
              << "Final step: stand in F5-R2 and 'use trainkey' with passenger and cat saved.\n";
}
