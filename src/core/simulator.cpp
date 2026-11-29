#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "level.h"
#include "util.h"
#include <iostream>
#include <cstring>
using namespace std;
// Modular simulation loop using primitive variables

static void appendRoomLabel(char* msg, int floor, int room) {
    strcat(msg, "F");
    appendInt(msg, floor);
    strcat(msg, "-R");
    appendInt(msg, room);
}

static bool isAtRoom(int f, int r, int wantF, int wantR) {
    return f == wantF && r == wantR;
}

bool handleMoveCommand(int targetFloor, int targetRoom,
                       int& currentFloor, int& currentRoom,
                       int& energy, int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational, char* message) {

    if (targetFloor < 1 || targetFloor > NUM_FLOORS || targetRoom < 1 || targetRoom > ROOMS_PER_FLOOR) {

        strcpy(message, "Floor must be 1-5 and room must be 1-4.");
       return false;

    }

    char type;
    if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom, horizontalConn, type)) {
        if (type == CONN_SOLID_WALL) 
           strcpy(message, "A solid wall blocks the way. There is no passage.");
        else 
           strcpy(message, "That room is not directly connected to this one.");

        return false;
    }

    if (!canTraverse(type, inventory, inventoryCount)) {
        strcpy(message, "The door is locked. You need the Master Key (<) in your inventory.");
        return false;
    }

    if (type == CONN_LIFT2) {
        if (!canUseLift2(currentFloor, targetFloor, lift2Operational, emergencyTripsLeft)) {
            strcpy(message, "Lift 2 is dead. Install the Fuse and carry the Lift Pass, or use the Emergency Access Card.");
            return false;
        }
        if (!lift2Operational) 
           emergencyTripsLeft--;     // emergency trip used up
    }

    int dE, dT;
    getConnectionCost(type, dE, dT);
    applyResourceDelta(energy, time, dE, dT);
    currentFloor = targetFloor;
    currentRoom = targetRoom;

    strcpy(message, "You move to ");
    appendRoomLabel(message, targetFloor, targetRoom);
    strcat(message, " (");
    strcat(message, getRoomName(targetFloor, targetRoom));
    strcat(message, ").");

    if (type == CONN_LIFT2 && !lift2Operational) {
        strcat(message, " Emergency trips left: ");
        appendInt(message, emergencyTripsLeft);
        strcat(message, ".");
    }

  return true;
}

bool handleInspectCommand(int currentFloor, int currentRoom,
                          int& energy, int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,
                          bool objectives[NUM_OBJECTIVES], int& score, char* message) {

    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);
    strcpy(message, "You search the room. Nothing new turns up.");
    const char* ents = roomEntities[currentFloor - 1][currentRoom - 1];

    for (int i = 0; i < entityCount; i++) {
        char s = ents[i];
        int flag = -1;

        if (s == ENT_CLUE_4) 
           flag = OBJ_CLUE_4;
        else if (s == ENT_CLUE_2) 
            flag = OBJ_CLUE_2;
        else if (s == ENT_CLUE_7) 
            flag = OBJ_CLUE_7;

        if (flag >= 0 && !objectives[flag]) {
            objectives[flag] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            strcpy(message, "You discovered a clue digit: ");
            strcat(message, getEntityName(s));
            strcat(message, " (+10 points).");
        }
    }
    return true;
}

bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft, char* message) {

    char* ents = roomEntities[currentFloor - 1][currentRoom - 1];

    if (!hasRoomEntity(ents, entityCount, itemSymbol)) {
        strcpy(message, "That item is not in this room.");
        return false;
    }

    // Consumables are used up immediately and never enter the inventory
    if (itemSymbol == ENT_ENERGY_PACK || itemSymbol == ENT_EMERGENCY_TOOLKIT || itemSymbol == ENT_OBSERVATION_TOKEN) {
        removeRoomEntity(ents, entityCount, itemSymbol);

        if (itemSymbol == ENT_ENERGY_PACK) {
            applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
            strcpy(message, "Energy Pack used: +25 Energy.");
        } 
        else if (itemSymbol == ENT_EMERGENCY_TOOLKIT) {
            applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
            strcpy(message, "Emergency Toolkit used: +15 Energy.");
        }
        else {
            applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
            strcpy(message, "Observation Token used: +15 Time.");
        }
      return true;
    }

    bool carryable = itemSymbol == ENT_MASTER_KEY || itemSymbol == ENT_FUSE || itemSymbol == ENT_LIFT_PASS ||
                     itemSymbol == ENT_MEDICAL_KIT || itemSymbol == ENT_EMERGENCY_CARD || itemSymbol == ENT_CAT_CARRIER;
    
        if (!carryable) {

        if (itemSymbol == ENT_CLUE_4 || itemSymbol == ENT_CLUE_2 || itemSymbol == ENT_CLUE_7)
            strcpy(message, "Clue digits cannot be picked up. Use 'inspect' to discover them.");
        else if (itemSymbol == ENT_CABINET_TRAIN_KEY)
            strcpy(message, "The cabinet is locked. Use 'unlock <code>'.");
        else
            strcpy(message, "You cannot pick that up.");

      return false;
    }

    if (!addItem(inventory, inventoryCount, itemSymbol)) {
        strcpy(message, "Your inventory is full.");
      return false;
    }

    removeRoomEntity(ents, entityCount, itemSymbol);
    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);
    strcpy(message, "Collected: ");
    strcat(message, getEntityName(itemSymbol));
    strcat(message, ".");

    if (itemSymbol == ENT_MASTER_KEY) {
        objectives[OBJ_MASTER_KEY] = true;
        applyScoreDelta(score, SCORE_KEY_COLLECT);
    }
    else if (itemSymbol == ENT_FUSE) {
        objectives[OBJ_FUSE_COLLECTED] = true;
    } 
    else if (itemSymbol == ENT_LIFT_PASS) {
        objectives[OBJ_LIFT_PASS] = true;
        applyScoreDelta(score, SCORE_LIFT_PASS);
        objectives[OBJ_LIFT2_ACTIVE] = isLift2Operational(inventory, inventoryCount, objectives);
    } 
    else if (itemSymbol == ENT_CAT_CARRIER) {
        objectives[OBJ_CAT_CARRIER] = true;
    } 
    else if (itemSymbol == ENT_EMERGENCY_CARD) {
        emergencyTripsLeft = EMERGENCY_TRIPS_GRANTED;
        strcat(message, " Lift 2 emergency trips: 3.");
    }
  return true;
}

bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                      int& entityCount,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES], char* message) {

    char* ents = roomEntities[currentFloor - 1][currentRoom - 1];

    if (!hasItem(inventory, inventoryCount, itemSymbol)) {
        strcpy(message, "You are not carrying that item.");
        return false;  }

    if (itemSymbol == ENT_FUSE) {
        if (!isAtRoom(currentFloor, currentRoom, 3, 4)) {
            strcpy(message, "The Fuse goes into the Control Panel in F3-R4.");
          return false;
        }
        installFuseControlPanel(inventory, inventoryCount, objectives, score);
        strcpy(message, "Fuse installed (+20). Lift 2 works once you also carry the Lift Pass.");
    } 

    else if (itemSymbol == ENT_MEDICAL_KIT) {
        if (!isAtRoom(currentFloor, currentRoom, 4, 1) || !hasRoomEntity(ents, entityCount, ENT_PASSENGER)) {
            strcpy(message, "There is nobody to treat here. The passenger is in F4-R1.");
            return false;
        }

        removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
        removeRoomEntity(ents, entityCount, ENT_PASSENGER);
        objectives[OBJ_PASSENGER_RESCUED] = true;
        applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
        strcpy(message, "You treat the passenger. Passenger rescued (+100).");
    } 

    else if (itemSymbol == ENT_CAT_CARRIER) {
        if (!isAtRoom(currentFloor, currentRoom, 3, 3) || !hasRoomEntity(ents, entityCount, ENT_CAT)) {
            strcpy(message, "There is no cat to secure here. The cat is in F3-R3.");
            return false;
        }

        removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);
        removeRoomEntity(ents, entityCount, ENT_CAT);
        objectives[OBJ_CAT_SECURED] = true;
        applyScoreDelta(score, SCORE_SECURE_CAT);
        strcpy(message, "The cat is safely in the carrier. Cat secured (+100).");
    } 

    else if (itemSymbol == ENT_TRAIN_KEY) {
        if (!isAtRoom(currentFloor, currentRoom, 5, 2)) {
            strcpy(message, "The Train Key is used in F5-R2 (Train Boarding Platform).");
            return false;
        }

        if (!objectives[OBJ_PASSENGER_RESCUED] || !objectives[OBJ_CAT_SECURED]) {
            strcpy(message, "The train cannot leave yet: rescue the passenger AND secure the cat first.");
            return false;
        }

        objectives[OBJ_TRAIN_PREPARED] = true;
        objectives[OBJ_MISSION_WON] = true;
        applyScoreDelta(score, SCORE_PREPARE_TRAIN);
        applyScoreDelta(score, SCORE_MISSION_VICTORY);
        strcpy(message, "Train prepared and boarded! MISSION COMPLETE (+100 +100).");
    } 

    else if (itemSymbol == ENT_MASTER_KEY) {
        strcpy(message, "The Master Key opens the locked door automatically when you walk through it.");
        return false;
    } 

    else {
        strcpy(message, "You cannot use that here.");
        return false;
    }

    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
    return true;
}

bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                int& energy, int& time,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount, char* message) {

    char* ents = roomEntities[currentFloor - 1][currentRoom - 1];

    if (!isAtRoom(currentFloor, currentRoom, 5, 1) || !hasRoomEntity(ents, entityCount, ENT_CABINET_TRAIN_KEY)) {
        strcpy(message, "There is no locked cabinet here. It is in F5-R1.");
        return false; }

    if (!objectives[OBJ_CLUE_4] || !objectives[OBJ_CLUE_2] || !objectives[OBJ_CLUE_7]) {
        strcpy(message, "You have not discovered all three clue digits yet.");
        return false; }

    if (!verifyCabinetCode(code, objectives)) {
        strcpy(message, "Wrong code. The cabinet stays locked.");
        return false; }

    if (!addItem(inventory, inventoryCount, ENT_TRAIN_KEY)) {
        strcpy(message, "Your inventory is full; you cannot carry the Train Key.");
        return false; }

    removeRoomEntity(ents, entityCount, ENT_CABINET_TRAIN_KEY);
    objectives[OBJ_CABINET_UNLOCKED] = true;
    objectives[OBJ_TRAIN_KEY] = true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
    applyScoreDelta(score, SCORE_TRAIN_KEY);
    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
    strcpy(message, "Click! The cabinet opens. You take the Train Key (+30 +10).");
   
  return true;
}

bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES]) {
    if (objectives[OBJ_MISSION_WON]) 
      return true;     // winning beats running out on the last action
   
   return energy <= 0 || time <= 0;
}


// Reads one line; false when the input stream has ended
static bool readLine(char* line) {
    if (!cin.getline(line, MAX_LINE_LEN)) {
        cin.clear();
        return false;
    }

    trimWhitespace(line);
  return true;
}

static void showScreen(int floor, int room, int energy, int time, int score,
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       const bool objectives[NUM_OBJECTIVES], int trips,
                       const char hConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char ents[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       const int counts[NUM_FLOORS][ROOMS_PER_FLOOR], const char* message) {

    clearScreen();
    renderDashboard(floor, room, energy, time, score, inventory, inventoryCount, trips);
    renderAsciiBuilding(floor, room, hConn, ents, counts);
    renderObjectivesChecklist(objectives);
    renderRoomDetails(floor, room, ents, counts[floor - 1][room - 1]);
    cout << "\n >> " << message << "\n";
}

// Asks for a start room (any room is allowed) or 'load'. false = player quit / input ended.
static bool chooseStartRoom(int& floor, int& room, int& energy, int& time, int& score,
                            char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                            bool objectives[NUM_OBJECTIVES], int& trips,
                            const char hConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                            char ents[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                            int counts[NUM_FLOORS][ROOMS_PER_FLOOR]) {

    char line[MAX_LINE_LEN];
    char words[MAX_WORDS][MAX_NAME_LEN];
    cout << "Pick a starting room (any room works, but not every start can win).\n";

    while (true) {
        cout << "Start room as '<floor> <room>' (e.g. 1 1), 'load', or 'quit': ";

        if (!readLine(line)) 
           return false;

        toLowerText(line);
        int n = splitWords(line, words, MAX_WORDS);

        if (n == 1 && stringEquals(words[0], "quit")) 
           return false;

        if (n == 1 && stringEquals(words[0], "load")) {
            if (loadGameStateFromFile(SAVE_FILE, floor, room, energy, time, score, inventory,
                                      inventoryCount, objectives, trips, ents, counts)) 
                return true;

            cout << "Could not load " << SAVE_FILE << " (missing or damaged).\n";
          continue;
        }

        int f = 0, r = 0;

        if (n == 2 && parseInt(words[0], f) && parseInt(words[1], r)) {
            if (validateStartingRoom(f, r, hConn)) { 
                floor = f; 
                room = r; 
                return true; }

            cout << "Invalid room. Floor is 1-5, room is 1-4.\n";
        } 
        else {
            cout << "Please type two numbers, for example: 3 1\n";
        }
    }
}

static void addLogEntry(char (*actionLog)[MAX_LOG_LEN], int& logCount, int& totalActions,
                        const char* command, int energy, int time, int score) {
    totalActions++;

    if (logCount >= MAX_LOG_ENTRIES) 
      return;

    char* entry = actionLog[logCount];
    entry[0] = '\0';
    strncat(entry, command, 36);
    strcat(entry, " | Energy=");
    appendInt(entry, energy);
    strcat(entry, " Time=");
    appendInt(entry, time);
    strcat(entry, " Score=");
    appendInt(entry, score);
    logCount++;
}

void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {

    if (!chooseStartRoom(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount,
                         objectives, emergencyTripsLeft, horizontalConn, roomEntities, entityCounts)) {
        cout << "Goodbye.\n";
        return;
    }

    // Dynamic memory: the action log lives on the heap and released at the end
    char (*actionLog)[MAX_LOG_LEN] = new char[MAX_LOG_ENTRIES][MAX_LOG_LEN];
    int logCount = 0, totalActions = 0;

    char message[MAX_LINE_LEN];
    char line[MAX_LINE_LEN], original[MAX_LINE_LEN];
    char words[MAX_WORDS][MAX_NAME_LEN];
    bool quitEarly = false;

    strcpy(message, "Mission started. Type 'help' for the command list.");

    showScreen(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives,
               emergencyTripsLeft, horizontalConn, roomEntities, entityCounts, message);

    while (!checkEndConditions(energy, time, objectives)) {
        cout << "\n> ";

        if (!readLine(line)) { 
            quitEarly = true; 
            cout << "\nInput ended.\n"; 
            break; }

        strcpy(original, line);
        toLowerText(line);
        int n = splitWords(line, words, MAX_WORDS);

        if (n == 0) 
           continue;

        if (n > 3) {
            cout << "[!] Too many words. Type 'help'.\n"; 
            continue; }

        int& cellCount = entityCounts[playerFloor - 1][playerRoom - 1];
        bool lift2Op = isLift2Operational(inventory, inventoryCount, objectives);
        bool success = false;       // a state-changing action that cost resources
        bool refresh = false;       // redraw the screen (also after load)
        message[0] = '\0';

        if (stringEquals(words[0], "move") || stringEquals(words[0], "go")) {
            int f = 0, r = 0;

            if (n != 3 || !parseInt(words[1], f) || !parseInt(words[2], r))
                strcpy(message, "Usage: move <floor> <room>   e.g. move 1 2");
            else
                success = handleMoveCommand(f, r, playerFloor, playerRoom, energy, time, horizontalConn,
                                            inventory, inventoryCount, emergencyTripsLeft, lift2Op, message);
        } 
        
        else if (stringEquals(words[0], "inspect") && n == 1) {
            success = handleInspectCommand(playerFloor, playerRoom, energy, time, roomEntities, cellCount,
                                           objectives, score, message);
        } 
        else if (stringEquals(words[0], "collect") || stringEquals(words[0], "take")) {
            char sym = (n == 2) ? findSymbolByName(words[1]) : '\0';

            if (sym == '\0') 
              strcpy(message, "Usage: collect <item symbol or name>   e.g. collect key");
            else 
              success = handleCollectCommand(sym, playerFloor, playerRoom, energy, time, score,
                                                roomEntities, cellCount, inventory, inventoryCount,
                                                objectives, emergencyTripsLeft, message);
        } 

        else if (stringEquals(words[0], "use")) {
            char sym = (n == 2) ? findSymbolByName(words[1]) : '\0';
            if (sym == '\0') 
               strcpy(message, "Usage: use <item symbol or name>   e.g. use fuse");
            else 
               success = handleUseCommand(sym, playerFloor, playerRoom, energy, time, score,
                                            roomEntities, cellCount, inventory, inventoryCount,
                                            objectives, message);
        } 
        
        else if (stringEquals(words[0], "unlock")) {
            if (n != 2) 
               strcpy(message, "Usage: unlock <code>");
            else success = handleUnlockCabinetCommand(words[1], playerFloor, playerRoom, energy, time,
                                                      objectives, score, inventory, inventoryCount,
                                                      roomEntities, cellCount, message);
        } 
        
        else if (stringEquals(words[0], "save")) {
            if (saveGameStateToFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score, inventory,
                                    inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts))
                strcpy(message, "Game saved to ./out/savegame.txt");

            else strcpy(message, "Could not write ./out/savegame.txt (does the 'out' folder exist?)");

        } 
        
        else if (stringEquals(words[0], "load")) {
            if (loadGameStateFromFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score, inventory,
                                      inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts)) {
                strcpy(message, "Saved game loaded.");
                refresh = true;
            } 
            else strcpy(message, "Could not load ./out/savegame.txt (missing or damaged). State unchanged.");
        } 
        
        else if (stringEquals(words[0], "help")) {
            renderHelp();
            continue;
        } 
        
        else if (stringEquals(words[0], "quit")) {
            if (saveGameStateToFile(SAVE_FILE, playerFloor, playerRoom, energy, time, score, inventory,
                                    inventoryCount, objectives, emergencyTripsLeft, roomEntities, entityCounts))
                cout << "Progress saved to ./out/savegame.txt. Goodbye.\n";
            else 
                cout << "Could not save progress. Goodbye.\n";

            quitEarly = true;
            break;
        } else {
            strcpy(message, "Unknown command. Type 'help'.");
        }

        if (success) {
            addLogEntry(actionLog, logCount, totalActions, original, energy, time, score);
            showScreen(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives,
                       emergencyTripsLeft, horizontalConn, roomEntities, entityCounts, message);
        } else if (refresh) {
            showScreen(playerFloor, playerRoom, energy, time, score, inventory, inventoryCount, objectives,
                       emergencyTripsLeft, horizontalConn, roomEntities, entityCounts, message);
        } else {
            cout << "[!] " << message << "\n";      // rejected: no cost, screen kept
        }
    }

    if (!quitEarly) {
        bool victory = objectives[OBJ_MISSION_WON];

        if (!victory) 
          objectives[OBJ_MISSION_FAILED] = true;

        cout << "\n=========================================\n";

        if (victory) 
          cout << " VICTORY! The Last Train leaves with everyone aboard.\n";

        else if (energy <= 0) 
           cout << " DEFEAT: you ran out of Energy.\n";

        else 
           cout << " DEFEAT: you ran out of Time.\n";

        cout << " Final score: " << score << "/" << MAX_SCORE << "\n";
        cout << "=========================================\n";

        if (writeGameSummaryReport(SUMMARY_FILE, score, energy, time, objectives, victory,
                                   actionLog, logCount, totalActions))
            cout << "Summary written to " << SUMMARY_FILE << "\n";
        else
            cout << "Could not write " << SUMMARY_FILE << " (does the 'out' folder exist?)\n";
    }

    delete[] actionLog;
}