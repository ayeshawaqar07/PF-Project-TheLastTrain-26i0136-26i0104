#include "logger.h"
#include "util.h"
#include "level.h"
#include <fstream>
#include <cstring>

// File persistence for savegame.txt and game_summary.txt using primitive variables

bool saveGameStateToFile(const char* filename,
                         int playerFloor, int playerRoom,
                         int energy, int time, int score,
                         const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                         const bool objectives[NUM_OBJECTIVES], int emergencyTripsLeft,
                         const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                         const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    std::ofstream out(filename);
    if (!out.is_open())
     return false;

    out << "PLAYER_FLOOR: " << playerFloor << "\n";
    out << "PLAYER_ROOM: " << playerRoom << "\n";
    out << "ENERGY: " << energy << "\n";
    out << "TIME: " << time << "\n";
    out << "SCORE: " << score << "\n";
    out << "EMERGENCY_TRIPS: " << emergencyTripsLeft << "\n";

    out << "INVENTORY: ";
    if (inventoryCount == 0)
     out << "NONE";
    for (int i = 0; i < inventoryCount; i++)
     out << inventory[i];
    out << "\n";

    out << "OBJECTIVES: ";
    for (int i = 0; i < NUM_OBJECTIVES; i++)
     out << (objectives[i] ? '1' : '0');
    out << "\n";

    for (int f = 0; f < NUM_FLOORS; f++) {
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            out << "ROOM_F" << (f + 1) << "_R" << (r + 1) << ": ";
            if (entityCounts[f][r] == 0)
             out << "NONE";
            for (int e = 0; e < entityCounts[f][r]; e++)
             out << roomEntities[f][r][e];
            out << "\n";
        }
    }
    out.flush();
    return out.good();
}

// Reads into temporary copies first, so a damaged file never leaves a half-loaded game
bool loadGameStateFromFile(const char* filename,
                           int& playerFloor, int& playerRoom,
                           int& energy, int& time, int& score,
                           char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]) {
    std::ifstream in(filename);
    if (!in.is_open())
     return false;

    int tFloor = 0, tRoom = 0, tEnergy = -1, tTime = -1, tScore = -1, tTrips = -1;
    char tInv[MAX_INVENTORY_CAPACITY];
    int tInvCount = 0;
    bool tObj[NUM_OBJECTIVES] = { false };
    char tEnt[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int tCnt[NUM_FLOORS][ROOMS_PER_FLOOR];
    bool roomSeen[NUM_FLOORS][ROOMS_PER_FLOOR];
    bool gotInv = false, gotObj = false;
    for (int f = 0; f < NUM_FLOORS; f++)
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            tCnt[f][r] = 0;
            roomSeen[f][r] = false;
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)
             tEnt[f][r][e] = ENT_NONE;
        }

    char line[MAX_LINE_LEN], key[MAX_NAME_LEN], value[MAX_LINE_LEN];
    while (in.getline(line, MAX_LINE_LEN)) {
        if (!readKeyValue(line, key, value))
         continue;
        int n = 0;
        if (stringEquals(key, "PLAYER_FLOOR"))
         { if (!parseInt(value, n))
             return false; tFloor = n; }
        else if (stringEquals(key, "PLAYER_ROOM"))
         { if (!parseInt(value, n))
             return false; tRoom = n; }
        else if (stringEquals(key, "ENERGY"))
          { if (!parseInt(value, n))
             return false; tEnergy = n; }
        else if (stringEquals(key, "TIME"))
         { if (!parseInt(value, n))
             return false; tTime = n; }
        else if (stringEquals(key, "SCORE"))
         { if (!parseInt(value, n))
             return false; tScore = n; }
        else if (stringEquals(key, "EMERGENCY_TRIPS"))
         { if (!parseInt(value, n))
             return false; tTrips = n; }
        else if (stringEquals(key, "INVENTORY")) {
            gotInv = true;
            if (!stringEquals(value, "NONE")) {
                int len = (int)strlen(value);
                if (len > MAX_INVENTORY_CAPACITY)
                 return false;
                for (int i = 0; i < len; i++) {
                    if (stringEquals(getEntityName(value[i]), "Unknown"))
                     return false;
                    tInv[tInvCount++] = value[i];
                }
            }
        } else if (stringEquals(key, "OBJECTIVES")) {
            if ((int)strlen(value) != NUM_OBJECTIVES)
             return false;
            for (int i = 0; i < NUM_OBJECTIVES; i++) {
                if (value[i] != '0' && value[i] != '1')
                 return false;
                tObj[i] = (value[i] == '1');
            }
            gotObj = true;
        } else if (strncmp(key, "ROOM_F", 6) == 0 && strlen(key) == 10 && key[8] == 'R') {
            int f = key[6] - '1', r = key[9] - '1';
            if (f < 0 || f >= NUM_FLOORS || r < 0 || r >= ROOMS_PER_FLOOR)
             return false;
            roomSeen[f][r] = true;
            if (!stringEquals(value, "NONE")) {
                int len = (int)strlen(value);
                if (len > MAX_ENTITIES_PER_ROOM)
                 return false;
                for (int i = 0; i < len; i++) {
                    if (stringEquals(getEntityName(value[i]), "Unknown"))
                     return false;
                    tEnt[f][r][i] = value[i];
                }
                tCnt[f][r] = len;
            }
        }
    }

    // Validate everything before touching the live state
    if (tFloor < 1 || tFloor > NUM_FLOORS || tRoom < 1 || tRoom > ROOMS_PER_FLOOR)
     return false;
    if (tEnergy < 0 || tEnergy > MAX_ENERGY || tTime < 0 || tTime > MAX_TIME)
     return false;
    if (tScore < 0 || tScore > MAX_SCORE)
     return false;
    if (tTrips < 0 || tTrips > EMERGENCY_TRIPS_GRANTED)
     return false;
    if (!gotInv || !gotObj)
     return false;
    for (int f = 0; f < NUM_FLOORS; f++)
        for (int r = 0; r < ROOMS_PER_FLOOR; r++)
            if (!roomSeen[f][r])
             return false;

    playerFloor = tFloor;  playerRoom = tRoom;
    energy = tEnergy;  time = tTime;  score = tScore;
    emergencyTripsLeft = tTrips;
    inventoryCount = tInvCount;
    for (int i = 0; i < MAX_INVENTORY_CAPACITY; i++)
     inventory[i] = (i < tInvCount) ? tInv[i] : ENT_NONE;
    for (int i = 0; i < NUM_OBJECTIVES; i++)
     objectives[i] = tObj[i];
    for (int f = 0; f < NUM_FLOORS; f++)
        for (int r = 0; r < ROOMS_PER_FLOOR; r++) {
            entityCounts[f][r] = tCnt[f][r];
            for (int e = 0; e < MAX_ENTITIES_PER_ROOM; e++)
             roomEntities[f][r][e] = tEnt[f][r][e];
        }
    return true;
}

static void writeCheck(std::ofstream& out, bool done, const char* text, const char* points) {
    out << "  [" << (done ? 'X' : ' ') << "] " << text << " (" << points << ")\n";
}

bool writeGameSummaryReport(const char* filename,
                            int score, int remainingEnergy, int remainingTime,
                            const bool objectives[NUM_OBJECTIVES], bool victory,
                            const char (*actionLog)[MAX_LOG_LEN], int logCount, int totalActions) {
    std::ofstream out(filename);
    if (!out.is_open()) return false;

    out << "=========================================\n";
    out << " THE LAST TRAIN - GAME SUMMARY\n";
    out << "=========================================\n";
    out << "RESULT: " << (victory ? "VICTORY" : "DEFEAT") << "\n";
    if (!victory) {
        if (remainingEnergy <= 0)
         out << "CAUSE: Energy depleted\n";
        else
         out << "CAUSE: Time ran out\n";
    }
    out << "FINAL SCORE: " << score << " / " << MAX_SCORE << "\n";
    out << "REMAINING ENERGY: " << remainingEnergy << "\n";
    out << "REMAINING TIME: " << remainingTime << "\n\n";

    out << "OBJECTIVE CHECKLIST:\n";
    writeCheck(out, objectives[OBJ_MASTER_KEY], "Master Key collected", "+10");
    writeCheck(out, objectives[OBJ_CLUE_4], "Clue digit 4 found", "+10");
    writeCheck(out, objectives[OBJ_CLUE_2], "Clue digit 2 found", "+10");
    writeCheck(out, objectives[OBJ_CLUE_7], "Clue digit 7 found", "+10");
    writeCheck(out, objectives[OBJ_CABINET_UNLOCKED], "Cabinet unlocked (427)", "+30");
    writeCheck(out, objectives[OBJ_TRAIN_KEY], "Train Key acquired", "+10");
    writeCheck(out, objectives[OBJ_PASSENGER_RESCUED], "Passenger rescued", "+100");
    writeCheck(out, objectives[OBJ_CAT_SECURED], "Cat secured", "+100");
    writeCheck(out, objectives[OBJ_FUSE_INSTALLED], "Fuse installed at Control Panel", "+20");
    writeCheck(out, objectives[OBJ_LIFT_PASS], "Lift Pass collected", "+20");
    writeCheck(out, objectives[OBJ_TRAIN_PREPARED], "Train prepared and boarded", "+100");
    writeCheck(out, victory, "Full mission victory bonus", "+100");

    out << "\nSESSION AUDIT (" << totalActions << " successful actions";
    if (logCount < totalActions)
     out << ", first " << logCount << " listed";
    out << "):\n";
    for (int i = 0; i < logCount; i++)
     out << "  " << (i + 1) << ". " << actionLog[i] << "\n";
    out.flush();
    return out.good();
}
