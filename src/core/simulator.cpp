#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include <iostream>
using namespace std;

// Modular simulation loop using primitive variables

// Checks that a floor and room number are inside the building
bool isValidRoom(int floor, int room)
{
    if (floor < 1 || floor > NUM_FLOORS)
        return false;

    if (room < 1 || room > ROOMS_PER_FLOOR)
        return false;

    return true;
}

// Checks whether the player is allowed to pick this symbol up
bool isCollectibleItem(char symbol)
{
    return symbol == ENT_MASTER_KEY || symbol == ENT_ENERGY_PACK ||
           symbol == ENT_EMERGENCY_TOOLKIT || symbol == ENT_FUSE ||
           symbol == ENT_LIFT_PASS || symbol == ENT_MEDICAL_KIT ||
           symbol == ENT_EMERGENCY_CARD || symbol == ENT_CAT_CARRIER ||
           symbol == ENT_OBSERVATION_TOKEN || symbol == ENT_CABINET_TRAIN_KEY;
}

// Finds an item inside a room, returns -1 if it is not there
int findEntityInRoom(const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                     int floorIndex, int roomIndex, int entityCount, char symbol)
{
    for (int i = 0; i < entityCount; i++)
    {
        if (roomEntities[floorIndex][roomIndex][i] == symbol)
        {
            return i;
        }
    }
    return -1;
}

// Removes the item at one position of a room and shifts the others left
void removeEntityFromRoom(char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int floorIndex, int roomIndex, int& entityCount, int position)
{
    for (int i = position; i < entityCount - 1; i++)
    {
        roomEntities[floorIndex][roomIndex][i] = roomEntities[floorIndex][roomIndex][i + 1];
    }
    entityCount--;
    roomEntities[floorIndex][roomIndex][entityCount] = '\0';
}

// Prints the list of commands
void showHelp()
{
    cout << "Commands:\n";
    cout << "  move <floor> <room>   example: move 1 2\n";
    cout << "  inspect               search the room\n";
    cout << "  collect <symbol>      example: collect <\n";
    cout << "  use <symbol>          example: use %\n";
    cout << "  unlock <code>         open the cabinet, example: unlock 427\n";
    cout << "  room                  show items in this room\n";
    cout << "  map                   show the building\n";
    cout << "  objectives            show the checklist\n";
    cout << "  save                  save the game\n";
    cout << "  quit                  save and leave\n";
}

// Move the player to a neighbouring room
bool handleMoveCommand(int targetFloor, int targetRoom,
                       int& currentFloor, int& currentRoom,
                       int& energy, int& time,
                       const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                       const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                       int& emergencyTripsLeft, bool lift2Operational)
{
    if (!isValidRoom(targetFloor, targetRoom))
    {
        cout << "That room does not exist.\n";
        return false;
    }

    char connType;

    // Are the two rooms connected at all ?
    if (!isDirectlyConnected(currentFloor, currentRoom, targetFloor, targetRoom,
                             horizontalConn, connType))
    {
        cout << "You cannot go directly to that room from here.\n";
        return false;
    }

    // Is the player allowed to use this connection ?
    if (!canTraverse(targetFloor, targetRoom, connType, inventory, inventoryCount,
                     emergencyTripsLeft, lift2Operational))
    {
        if (connType == CONN_LOCKED_DOOR)
        {
            cout << "The door is locked. You need the Master Key.\n";
        }
        else if (connType == CONN_LIFT2)
        {
            if (lift2Operational)
            {
                cout << "Lift 2 needs the Lift Pass.\n";
            }
            else
            {
                cout << "Lift 2 is not working. You need the Emergency Access Card with trips left.\n";
            }
        }
        else
        {
            cout << "You cannot go that way.\n";
        }
        return false;
    }

    // Take the cost of the move
    if (connType == CONN_WINDOW)
    {
        applyResourceDelta(energy, time, COST_MOVE_WINDOW_ENERGY, COST_MOVE_WINDOW_TIME);
    }
    else if (connType == CONN_LIFT1 || connType == CONN_LIFT2)
    {
        applyResourceDelta(energy, time, COST_MOVE_LIFT_ENERGY, COST_MOVE_LIFT_TIME);
    }
    else
    {
        applyResourceDelta(energy, time, COST_MOVE_ORDINARY_ENERGY, COST_MOVE_ORDINARY_TIME);
    }

    // An emergency trip is used when Lift 2 is not repaired yet
    if (connType == CONN_LIFT2 && !lift2Operational)
    {
        emergencyTripsLeft--;
        cout << "Emergency trip used. Trips left: " << emergencyTripsLeft << "\n";
    }

    currentFloor = targetFloor;
    currentRoom = targetRoom;
    cout << "You moved to F" << currentFloor << "-R" << currentRoom << ".\n";
    return true;
}

// Search the room, clue digits are found here
bool handleInspectCommand(int currentFloor, int currentRoom,
                          int& energy, int& time,
                          const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCount,
                          bool objectives[NUM_OBJECTIVES], int& score)
{
    if (!isValidRoom(currentFloor, currentRoom))
    {
        return false;
    }

    applyResourceDelta(energy, time, COST_INSPECT_ENERGY, COST_INSPECT_TIME);

    for (int i = 0; i < entityCount; i++)
    {
        char symbol = roomEntities[currentFloor - 1][currentRoom - 1][i];

        if (symbol == ENT_CLUE_4 && !objectives[OBJ_CLUE_4])
        {
            objectives[OBJ_CLUE_4] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "You found a clue digit: 4\n";
        }
        else if (symbol == ENT_CLUE_2 && !objectives[OBJ_CLUE_2])
        {
            objectives[OBJ_CLUE_2] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "You found a clue digit: 2\n";
        }
        else if (symbol == ENT_CLUE_7 && !objectives[OBJ_CLUE_7])
        {
            objectives[OBJ_CLUE_7] = true;
            applyScoreDelta(score, SCORE_CLUE_FOUND);
            cout << "You found a clue digit: 7\n";
        }
    }

    cout << "You searched the room.\n";
    return true;
}

// Pick an item up from the room
bool handleCollectCommand(char itemSymbol, int currentFloor, int currentRoom,
                          int& energy, int& time, int& score,
                          char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,
                          char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                          bool objectives[NUM_OBJECTIVES])
{
    if (!isValidRoom(currentFloor, currentRoom))
    {
        return false;
    }

    int f = currentFloor - 1;
    int r = currentRoom - 1;

    int position = findEntityInRoom(roomEntities, f, r, entityCount, itemSymbol);

    if (position == -1)
    {
        cout << "That item is not in this room.\n";
        return false;
    }

    if (!isCollectibleItem(itemSymbol))
    {
        cout << "You cannot pick that up.\n";
        return false;
    }

    // The Train Key is inside the cabinet
    if (itemSymbol == ENT_CABINET_TRAIN_KEY && !objectives[OBJ_CABINET_UNLOCKED])
    {
        cout << "The cabinet is locked. Unlock it with the code first.\n";
        return false;
    }

    // These three are used up at once, so they do not need inventory space
    bool usedAtOnce = (itemSymbol == ENT_ENERGY_PACK ||
                       itemSymbol == ENT_EMERGENCY_TOOLKIT ||
                       itemSymbol == ENT_OBSERVATION_TOKEN);

    if (!usedAtOnce && inventoryCount >= MAX_INVENTORY_CAPACITY)
    {
        cout << "Your inventory is full.\n";
        return false;
    }

    // The action is valid now, so take the cost
    applyResourceDelta(energy, time, COST_ITEM_PICKUP_ENERGY, COST_ITEM_PICKUP_TIME);

    removeEntityFromRoom(roomEntities, f, r, entityCount, position);

    if (itemSymbol == ENT_ENERGY_PACK)
    {
        applyResourceDelta(energy, time, BONUS_ENERGY_PACK, 0);
        cout << "Energy Pack used: +" << BONUS_ENERGY_PACK << " Energy.\n";
    }
    else if (itemSymbol == ENT_EMERGENCY_TOOLKIT)
    {
        applyResourceDelta(energy, time, BONUS_EMERGENCY_TOOLKIT, 0);
        cout << "Emergency Toolkit used: +" << BONUS_EMERGENCY_TOOLKIT << " Energy.\n";
    }
    else if (itemSymbol == ENT_OBSERVATION_TOKEN)
    {
        applyResourceDelta(energy, time, 0, BONUS_OBSERVATION_TOKEN);
        cout << "Observation Token used: +" << BONUS_OBSERVATION_TOKEN << " Time.\n";
    }
    else
    {
        addItem(inventory, inventoryCount, itemSymbol);
        cout << "You collected: " << getEntityName(itemSymbol) << "\n";

        if (itemSymbol == ENT_MASTER_KEY)
        {
            objectives[OBJ_MASTER_KEY] = true;
            applyScoreDelta(score, SCORE_KEY_COLLECT);
        }
        else if (itemSymbol == ENT_FUSE)
        {
            objectives[OBJ_FUSE_COLLECTED] = true;
        }
        else if (itemSymbol == ENT_LIFT_PASS)
        {
            objectives[OBJ_LIFT_PASS] = true;
            applyScoreDelta(score, SCORE_LIFT_PASS);
        }
        else if (itemSymbol == ENT_CAT_CARRIER)
        {
            objectives[OBJ_CAT_CARRIER] = true;
        }
        else if (itemSymbol == ENT_CABINET_TRAIN_KEY)
        {
            objectives[OBJ_TRAIN_KEY] = true;
            applyScoreDelta(score, SCORE_TRAIN_KEY);
        }
    }

    return true;
}

// Use an item from the inventory
bool handleUseCommand(char itemSymbol, int currentFloor, int currentRoom,
                      int& energy, int& time, int& score,
                      char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                      bool objectives[NUM_OBJECTIVES])
{
    if (!hasItem(inventory, inventoryCount, itemSymbol))
    {
        cout << "You do not have that item.\n";
        return false;
    }

    // Medical Kit saves the passenger in F4-R1
    if (itemSymbol == ENT_MEDICAL_KIT)
    {
        if (currentFloor != 4 || currentRoom != 1)
        {
            cout << "The injured passenger is in F4-R1. Use the kit there.\n";
            return false;
        }
        if (objectives[OBJ_PASSENGER_RESCUED])
        {
            cout << "The passenger is already rescued.\n";
            return false;
        }

        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        removeItem(inventory, inventoryCount, ENT_MEDICAL_KIT);
        objectives[OBJ_PASSENGER_RESCUED] = true;
        applyScoreDelta(score, SCORE_RESCUE_PASSENGER);
        cout << "You treated the passenger. Passenger rescued!\n";
        return true;
    }

    // Cat Carrier secures the cat in F3-R3
    if (itemSymbol == ENT_CAT_CARRIER)
    {
        if (currentFloor != 3 || currentRoom != 3)
        {
            cout << "The cat is in F3-R3. Use the carrier there.\n";
            return false;
        }
        if (objectives[OBJ_CAT_SECURED])
        {
            cout << "The cat is already secured.\n";
            return false;
        }

        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        removeItem(inventory, inventoryCount, ENT_CAT_CARRIER);
        objectives[OBJ_CAT_SECURED] = true;
        applyScoreDelta(score, SCORE_SECURE_CAT);
        cout << "You put the cat in the carrier. Cat secured!\n";
        return true;
    }

    // Fuse goes into the Control Panel in F3-R4
    if (itemSymbol == ENT_FUSE)
    {
        if (currentFloor != 3 || currentRoom != 4)
        {
            cout << "The Control Panel is in F3-R4. Use the fuse there.\n";
            return false;
        }
        if (objectives[OBJ_FUSE_INSTALLED])
        {
            cout << "The fuse is already installed.\n";
            return false;
        }

        if (!installFuseControlPanel(inventory, inventoryCount, objectives, score))
        {
            cout << "The fuse could not be installed.\n";
            return false;
        }

        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        objectives[OBJ_LIFT2_ACTIVE] = true;
        cout << "Fuse installed. Lift 2 is working now.\n";
        return true;
    }

    // Train Key prepares the train in F5-R2
    if (itemSymbol == ENT_CABINET_TRAIN_KEY)
    {
        if (currentFloor != 5 || currentRoom != 2)
        {
            cout << "The train is in F5-R2. Use the Train Key there.\n";
            return false;
        }
        if (!objectives[OBJ_PASSENGER_RESCUED])
        {
            cout << "You must rescue the passenger first.\n";
            return false;
        }
        if (!objectives[OBJ_CAT_SECURED])
        {
            cout << "You must secure the cat first.\n";
            return false;
        }

        applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
        objectives[OBJ_TRAIN_PREPARED] = true;
        applyScoreDelta(score, SCORE_PREPARE_TRAIN);
        objectives[OBJ_MISSION_WON] = true;
        applyScoreDelta(score, SCORE_MISSION_VICTORY);
        cout << "The train is ready and everyone is on board!\n";
        return true;
    }

    if (itemSymbol == ENT_MASTER_KEY)
    {
        cout << "The Master Key works by itself when you walk through the locked door.\n";
        return false;
    }

    cout << "That item cannot be used like this.\n";
    return false;
}

// Enter the code on the cabinet in F5-R1
bool handleUnlockCabinetCommand(const char* code, int currentFloor, int currentRoom,
                                bool objectives[NUM_OBJECTIVES], int& score,
                                char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int& entityCount)
{
    if (!isValidRoom(currentFloor, currentRoom))
    {
        return false;
    }

    if (currentFloor != 5 || currentRoom != 1)
    {
        cout << "The cabinet is in F5-R1.\n";
        return false;
    }

    if (objectives[OBJ_CABINET_UNLOCKED])
    {
        cout << "The cabinet is already open.\n";
        return false;
    }

    if (findEntityInRoom(roomEntities, currentFloor - 1, currentRoom - 1,
                         entityCount, ENT_CABINET_TRAIN_KEY) == -1)
    {
        cout << "There is no cabinet here.\n";
        return false;
    }

    if (!verifyCabinetCode(code, objectives))
    {
        cout << "Wrong code, or you have not found all the clue digits.\n";
        return false;
    }

    objectives[OBJ_CABINET_UNLOCKED] = true;
    applyScoreDelta(score, SCORE_CABINET_UNLOCK);
    cout << "The cabinet is open. The Train Key is inside, collect it with ^\n";
    return true;
}

// Returns true when the game must stop
bool checkEndConditions(int energy, int time, const bool objectives[NUM_OBJECTIVES])
{
    if (objectives[OBJ_MISSION_WON])
    {
        return true;
    }

    if (energy <= 0 || time <= 0)
    {
        return true;
    }

    return false;
}

// Main game loop
void runSimulation(int& playerFloor, int& playerRoom,
                   int& energy, int& time, int& score,
                   char inventory[MAX_INVENTORY_CAPACITY], int& inventoryCount,
                   bool objectives[NUM_OBJECTIVES], int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1],
                   char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                   int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    const char* saveFile = "./out/savegame.txt";
    const char* summaryFile = "./out/game_summary.txt";

    char command[MAX_NAME_LEN];
    char answer;
    bool gameOver = false;
    bool quitGame = false;
    bool loaded = false;

    // Ask if the player wants to continue a saved game
    cout << "Load saved game? (y/n): ";
    if (!(cin >> answer))
    {
        return;
    }
    cin.ignore(1000, '\n');

    if (answer == 'y' || answer == 'Y')
    {
        loaded = loadGameStateFromFile(saveFile, playerFloor, playerRoom,
                                       energy, time, score,
                                       inventory, inventoryCount,
                                       objectives, emergencyTripsLeft,
                                       roomEntities, entityCounts);
        if (loaded)
        {
            cout << "Saved game loaded.\n";
        }
        else
        {
            cout << "No valid saved game found. Starting a new game.\n";

            // A failed load may have changed some values, so reset everything
            loadBuildingMap("data/building.txt", horizontalConn, roomEntities, entityCounts);
            loadInitialState("data/initial-state.txt", playerFloor, playerRoom,
                             energy, time, score, inventory, inventoryCount,
                             objectives, emergencyTripsLeft);
        }
    }

    // New game: the player chooses the starting room
    if (!loaded)
    {
        bool validStart = false;

        while (!validStart)
        {
            int startFloor;
            int startRoom;

            cout << "Choose starting floor (1-" << NUM_FLOORS << ") and room (1-"
                 << ROOMS_PER_FLOOR << "): ";

            if (!(cin >> startFloor >> startRoom))
            {
                if (cin.eof())
                {
                    return;
                }
                cin.clear();
                cin.ignore(1000, '\n');
                cout << "Please enter two numbers.\n";
            }
            else if (validateStartingRoom(startFloor, startRoom, horizontalConn))
            {
                playerFloor = startFloor;
                playerRoom = startRoom;
                validStart = true;
            }
            else
            {
                cout << "You cannot start in that room.\n";
            }
        }
        cin.ignore(1000, '\n');
    }

    printHeader("THE LAST TRAIN");
    showHelp();

    while (!gameOver && !quitGame)
    {
        renderDashboard(playerFloor, playerRoom, energy, time, score,
                        inventory, inventoryCount, emergencyTripsLeft);

        cout << "Command: ";
        if (!(cin >> command))
        {
            cout << "\nInput ended.\n";
            quitGame = true;
        }
        else if (stringEquals(command, "move"))
        {
            int targetFloor;
            int targetRoom;

            if (!(cin >> targetFloor >> targetRoom))
            {
                cin.clear();
                cout << "Use: move <floor> <room>\n";
            }
            else
            {
                handleMoveCommand(targetFloor, targetRoom, playerFloor, playerRoom,
                                  energy, time, horizontalConn,
                                  inventory, inventoryCount,
                                  emergencyTripsLeft, objectives[OBJ_FUSE_INSTALLED]);
            }
        }
        else if (stringEquals(command, "inspect"))
        {
            int f = playerFloor - 1;
            int r = playerRoom - 1;

            if (handleInspectCommand(playerFloor, playerRoom, energy, time,
                                     roomEntities, entityCounts[f][r],
                                     objectives, score))
            {
                renderRoomDetails(playerFloor, playerRoom, roomEntities, entityCounts[f][r]);
            }
        }
        else if (stringEquals(command, "collect"))
        {
            char symbol;

            if (!(cin >> symbol))
            {
                cin.clear();
                cout << "Use: collect <symbol>\n";
            }
            else
            {
                int f = playerFloor - 1;
                int r = playerRoom - 1;

                bool collected = handleCollectCommand(symbol, playerFloor, playerRoom,
                                                      energy, time, score,
                                                      roomEntities, entityCounts[f][r],
                                                      inventory, inventoryCount, objectives);

                // The Emergency Access Card gives 3 trips on Lift 2
                if (collected && symbol == ENT_EMERGENCY_CARD)
                {
                    emergencyTripsLeft = 3;
                    cout << "You can make 3 emergency trips on Lift 2.\n";
                }
            }
        }
        else if (stringEquals(command, "use"))
        {
            char symbol;

            if (!(cin >> symbol))
            {
                cin.clear();
                cout << "Use: use <symbol>\n";
            }
            else
            {
                handleUseCommand(symbol, playerFloor, playerRoom,
                                 energy, time, score,
                                 inventory, inventoryCount, objectives);
            }
        }
        else if (stringEquals(command, "unlock"))
        {
            char code[MAX_NAME_LEN];

            if (!(cin >> code))
            {
                cin.clear();
                cout << "Use: unlock <code>\n";
            }
            else
            {
                int f = playerFloor - 1;
                int r = playerRoom - 1;

                if (handleUnlockCabinetCommand(code, playerFloor, playerRoom,
                                               objectives, score,
                                               roomEntities, entityCounts[f][r]))
                {
                    applyResourceDelta(energy, time, COST_ITEM_USE_ENERGY, COST_ITEM_USE_TIME);
                }
            }
        }
        else if (stringEquals(command, "room"))
        {
            renderRoomDetails(playerFloor, playerRoom, roomEntities,
                              entityCounts[playerFloor - 1][playerRoom - 1]);
        }
        else if (stringEquals(command, "map"))
        {
            renderAsciiBuilding(playerFloor, playerRoom);
        }
        else if (stringEquals(command, "objectives"))
        {
            renderObjectivesChecklist(objectives);
        }
        else if (stringEquals(command, "help"))
        {
            showHelp();
        }
        else if (stringEquals(command, "save"))
        {
            if (saveGameStateToFile(saveFile, playerFloor, playerRoom,
                                    energy, time, score,
                                    inventory, inventoryCount,
                                    objectives, emergencyTripsLeft,
                                    roomEntities, entityCounts))
            {
                cout << "Game saved.\n";
            }
            else
            {
                cout << "Could not save the game. Does the out folder exist?\n";
            }
        }
        else if (stringEquals(command, "quit"))
        {
            if (saveGameStateToFile(saveFile, playerFloor, playerRoom,
                                    energy, time, score,
                                    inventory, inventoryCount,
                                    objectives, emergencyTripsLeft,
                                    roomEntities, entityCounts))
            {
                cout << "Game saved.\n";
            }
            quitGame = true;
        }
        else
        {
            cout << "Unknown command. Type help to see the commands.\n";
        }

        // Throw away anything left on the line
        cin.ignore(1000, '\n');

        if (checkEndConditions(energy, time, objectives))
        {
            gameOver = true;
        }
    }

    // The game ended by winning or losing
    if (gameOver)
    {
        bool victory = objectives[OBJ_MISSION_WON];

        if (!victory)
        {
            objectives[OBJ_MISSION_FAILED] = true;
        }

        writeGameSummaryReport(summaryFile, score, energy, time, objectives, victory);

        if (victory)
        {
            printHeader("MISSION COMPLETE");
        }
        else
        {
            printHeader("MISSION FAILED");
        }
        cout << "Final score: " << score << "\n";
        cout << "Summary written to " << summaryFile << "\n";
    }
}