#include "level.h"
#include "physics.h"
#include "util.h"
#include <fstream>
#include <cstring>
#include <cctype>

// Modular implementation using primitive arrays for map parsing and verification

const char* getEntityName(char s) {
    switch (s) {
        case ENT_MASTER_KEY:        
         return "Master Key";
        case ENT_ENERGY_PACK:      
         return "Energy Pack";
        case ENT_EMERGENCY_TOOLKIT: 
         return "Emergency Toolkit";
        case ENT_CLUE_4:           
         return "Clue Digit 4";
        case ENT_FUSE:             
         return "Fuse";
        case ENT_CAT:              
         return "Cat";
        case ENT_CONTROL_PANEL:    
         return "Control Panel";
        case ENT_LIFT_PASS:        
         return "Lift Pass";
        case ENT_PASSENGER:        
         return "Injured Passenger";
        case ENT_MEDICAL_KIT:      
         return "Medical Kit";
        case ENT_EMERGENCY_CARD:   
         return "Emergency Access Card";
        case ENT_CLUE_2:           
         return "Clue Digit 2";
        case ENT_CLUE_7:           
         return "Clue Digit 7";
        case ENT_CABINET_TRAIN_KEY:
         return "Cabinet / Train Key";
        case ENT_CAT_CARRIER:      
         return "Cat Carrier";
        case ENT_OBSERVATION_TOKEN:
         return "Observation Token";
        default:                   
         return "Unknown";
    }
}

const char* getRoomName(int floor, int room) {
    static const char* names[NUM_FLOORS][ROOMS_PER_FLOOR] = {
        {"Entrance Lobby", "Reception", "Waiting Area", "Utility Room"},
        {"Lounge", "Archive", "Lab", "Meeting Room"},
        {"Stairwell Annex", "Security Vestibule", "Animal Room", "Control Room"},
        {"First Aid Station", "Medical Room", "Maintenance Corridor", "Office"},
        {"Security Room", "Train Boarding Platform", "Storage Room", "Observation Deck"}};
    if (floor < 1 || floor > NUM_FLOORS || room < 1 || room > ROOMS_PER_FLOOR)
     return "Unknown";
    return names[floor - 1][room - 1];
}

// Accepts the symbol itself ("<") or a friendly word ("key")
char findSymbolByName(const char* word) {
    if (word[0] != '\0' && word[1] == '\0')
     return word[0];
    if (stringEquals(word, "key") || stringEquals(word, "masterkey"))
     return ENT_MASTER_KEY;
    if (stringEquals(word, "pack") || stringEquals(word, "energy"))
     return ENT_ENERGY_PACK;
    if (stringEquals(word, "toolkit"))
     return ENT_EMERGENCY_TOOLKIT;
    if (stringEquals(word, "fuse"))
     return ENT_FUSE;
    if (stringEquals(word, "pass") || stringEquals(word, "liftpass"))
     return ENT_LIFT_PASS;
    if (stringEquals(word, "kit") || stringEquals(word, "medkit"))
     return ENT_MEDICAL_KIT;
    if (stringEquals(word, "card"))
     return ENT_EMERGENCY_CARD;
    if (stringEquals(word, "carrier"))
     return ENT_CAT_CARRIER;
    if (stringEquals(word, "token"))
     return ENT_OBSERVATION_TOKEN;
    if (stringEquals(word, "trainkey"))
     return ENT_TRAIN_KEY;
    return '\0';
}

static bool isValidEntity(char c) {
    return !stringEquals(getEntityName(c), "Unknown");
}

// Column layout of building.txt: room cells start at column 9 and are 12 apart,
// separators (door / window / wall markers) sit at columns 20, 32, 44.
static const int MAP_SEPARATOR_COL0 = 20;
static const int MAP_CELL_COL0 = 9;
static const int MAP_STEP = 12;

static bool parseConnectorLine(const char* line, int len, int floor,
                               char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    for (int i = 0; i < ROOMS_PER_FLOOR - 1; i++) {
        int col = MAP_SEPARATOR_COL0 + MAP_STEP * i;
        char c = (col < len) ? line[col] : ' ';
        char type;
        if (c == '1' || (c == 'L' && col + 1 < len && line[col + 1] == '1'))
         type = CONN_NONE; // lift marker
        else if (c == 'D' || c == 'W' || c == 'L' || c == '#')
         type = c;
        else if (c == ' ' || c == '|')
         type = CONN_NONE;
        else
         return false;
        horizontalConn[floor - 1][i] = type;
    }
    return true;
}

static bool parseEntityLine(const char* line, int len, int floor,
                            char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                            int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
        int start = MAP_CELL_COL0 + MAP_STEP * r;
        for (int col = start; col < start + 11 && col < len; col++) {
            char c = line[col];
            if (c == ' ' || c == '|')
             continue;
            if (!isValidEntity(c))
             return false;
            int& cnt = entityCounts[floor - 1][r];
            if (cnt >= MAX_ENTITIES_PER_ROOM)
             return false;
            roomEntities[floor - 1][r][cnt] = c;
            cnt++;
        }
    }
    return true;
}

bool loadBuildingMap(const char* filename,
                     char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                     char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int c = 0; c < ROOMS_PER_FLOOR - 1; c++)
         horizontalConn[f][c] = CONN_NONE;
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            entityCounts[f][r] = 0;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)
             roomEntities[f][r][e] = ENT_NONE;
        }
    }
    std::ifstream
     in(filename);
    if (!in.is_open())
     return false;

    char line[MAX_LINE_LEN];
    bool floorFound[NUM_FLOORS] = { false };
    int pendingFloor = 0;                       // floor whose entity line comes next

    while (in.getline(line, MAX_LINE_LEN)) {
        int len = (int)strlen(line);
        if (len > 0 && line[len - 1] == '\r') { 
            line[len - 1] = '\0'; len--;
         }

        if (pendingFloor > 0) {
            if (!parseEntityLine(line, len, pendingFloor, roomEntities, entityCounts))
             return false;
            pendingFloor = 0;
        } else if (len >= 14 && line[8] == '|' && line[10] == 'F' && isdigit((unsigned char)line[11]) &&
                   line[12] == '-' && line[13] == 'R') {
            int floor = line[11] - '0';
            if (floor < 1 || floor > NUM_FLOORS || floorFound[floor - 1])
             return false;
            if (!parseConnectorLine(line, len, floor, horizontalConn))
             return false;
            floorFound[floor - 1] = true;
            pendingFloor = floor;
        }
    }
    if (pendingFloor > 0)
     return false;
    for (int f = 0; f < NUM_FLOORS; f++)
        if (!floorFound[f])
         return false;
    return true;
}

bool loadInitialState(const char* filename,
                      int& playerFloor, int& playerRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft) {
    std::ifstream 
     in(filename);
    if (!in.is_open())
     return false;

    playerFloor = 1;  playerRoom = 1;
    energy = INITIAL_ENERGY;  time = INITIAL_TIME;  score = INITIAL_SCORE;
    inventoryCount = 0;  emergencyTripsLeft = 0;
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)
     inventory[i] = ENT_NONE;
    for (int i = 0; i < NUM_OBJECTIVES; i++)
     objectives[i] = false;

    char line[MAX_LINE_LEN], key[MAX_NAME_LEN], value[MAX_LINE_LEN];
    while (in.getline(line, MAX_LINE_LEN)) {
        if (!readKeyValue(line, key, value))
         continue;
        int number = 0;
        if (!parseInt(value, number))
         continue;         // non-numeric lines (NO / NONE ...) = defaults
        if (stringEquals(key, "INITIAL_ENERGY"))
         energy = clampInt(number, 0, MAX_ENERGY);
        else if (stringEquals(key, "INITIAL_TIME"))
         time = clampInt(number, 0, MAX_TIME);
        else if (stringEquals(key, "INITIAL_SCORE"))
         score = clampInt(number, 0, MAX_SCORE);
    }
    return true;
}

bool validateStartingRoom(int startFloor, int startRoom,
                          const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    if (startFloor < 1 || startFloor > NUM_FLOORS)
     return false;
    if (startRoom < 1 || startRoom > ROOMS_PER_FLOOR)
     return false;
    // The room must have at least one exit, otherwise the player would be trapped
    for (int f = 1; f <= NUM_FLOORS; f++) {
        for (int r = 1; r <= ROOMS_PER_FLOOR; r++) {
            char type;
            if (isDirectlyConnected(startFloor, startRoom, f, r, horizontalConn, type))
             return true;
        }
    }
    return false;
}

// Breadth-first search over room indices (floor*4 + room), ignoring items
int countReachableRooms(const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1]) {
    bool seen[TOTAL_ROOMS] = { false };
    int queue[TOTAL_ROOMS];
    int head = 0, tail = 0;
    queue[tail++] = 0;                          // F1-R1
    seen[0] = true;
    while (head < tail) {
        int cur = queue[head++];
        int cf = cur / ROOMS_PER_FLOOR + 1, cr = cur % ROOMS_PER_FLOOR + 1;
        for (int next = 0; next < TOTAL_ROOMS; next++) {
            if (seen[next]) continue;
            char type;
            if (isDirectlyConnected(cf, cr, next / ROOMS_PER_FLOOR + 1, next % ROOMS_PER_FLOOR + 1,
                                    horizontalConn, type)) {
                seen[next] = true;
                queue[tail++] = next;
            }
        }
    }
    return tail;
}

