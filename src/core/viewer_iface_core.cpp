#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include <iostream>
using namespace std;

// Terminal UI and dashboard rendering using primitive parameters

// Shows the player's position, resources, score and inventory
void renderDashboard(int playerFloor, int playerRoom, int energy, int time, int score,
                     const char inventory[MAX_INVENTORY_CAPACITY], int inventoryCount,
                     int emergencyTripsLeft)
{
    // Names of all 20 rooms (floor 1 first)
    const char* roomNames[NUM_FLOORS][ROOMS_PER_FLOOR] =
    {
        {"Entrance Lobby", "Reception", "Waiting Area", "Utility Room"},
        {"Lounge", "Archive", "Lab", "Meeting Room"},
        {"Stairwell Annex", "Security Vestibule", "Animal Room", "Control Room"},
        {"First Aid Station", "Medical Room", "Maintenance Corridor", "Office"},
        {"Security Room", "Train Boarding Platform", "Storage Room", "Observation Deck"}
    };

    cout << endl;
    printHeader("STATUS");

    // Room name (only if the floor and room are valid)
    if (playerFloor >= 1 && playerFloor <= NUM_FLOORS && playerRoom >= 1 && playerRoom <= ROOMS_PER_FLOOR)
    {
        cout << "Location : F" << playerFloor << "-R" << playerRoom
             << " (" << roomNames[playerFloor - 1][playerRoom - 1] << ")" << endl;
    }
    else
    {
        cout << "Location : Unknown" << endl;
    }

    // Energy bar: one # for every 5 points
    cout << "Energy   : " << energy << "/" << MAX_ENERGY << "  [";
    for (int i = 0; i < 20; i++)
    {
        if (i < energy / 5)
        {
            cout << "#";
        }
        else
        {
            cout << ".";
        }
    }
    cout << "]" << endl;

    // Time bar: one # for every 5 points
    cout << "Time     : " << time << "/"<< MAX_TIME<< "  [";
    for (int i = 0; i < 20; i++)
    {
        if (i < time*20 / MAX_TIME)
        {
            cout << "#";
        }
        else
        {
            cout << ".";
        }
    }
    cout << "]" << endl;

    cout << "Score    : " << score << endl;
    cout << "Lift 2 emergency trips left: " << emergencyTripsLeft << endl;

    // Inventory
    cout << "Inventory: ";
    if (inventoryCount == 0)
    {
        cout << "(empty)";
    }
    for (int i = 0; i < inventoryCount; i++)
    {
        cout << inventory[i] << " " << getEntityName(inventory[i]);
        if (i < inventoryCount - 1)
        {
            cout << ", ";
        }
    }
    cout << endl;
    cout << "----------------------------------------" << endl;
}

// Shows the items that are lying in one room
void renderRoomDetails(int floor, int room,
                       const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                       int entityCount)
{
    // Safety check for the array positions
    if (floor < 1 || floor > NUM_FLOORS || room < 1 || room > ROOMS_PER_FLOOR)
    {
        cout << "Invalid room." << endl;
        return;
    }

    cout << endl;
    cout << "--- Room F" << floor << "-R" << room << " ---" << endl;

    if (entityCount == 0)
    {
        cout << "There is nothing here." << endl;
        return;
    }

    cout << "You can see:" << endl;
    for (int i = 0; i < entityCount; i++)
    {
        char symbol = roomEntities[floor - 1][room - 1][i];
        cout << "  " << symbol << "  " << getEntityName(symbol) << endl;
    }
}

// Draws the 5 floors, the player is shown as YOU
void renderAsciiBuilding(int playerFloor, int playerRoom)
{
    cout << endl;
    printHeader("BUILDING MAP");

    // Draw from floor 5 (top) down to floor 1 (bottom)
    for (int f = NUM_FLOORS; f >= 1; f--)
    {
        cout << "Floor " << f << " |";

        for (int r = 1; r <= ROOMS_PER_FLOOR; r++)
        {
            if (f == playerFloor && r == playerRoom)
            {
                cout << " >YOU< |";
            }
            else
            {
                cout << " F" << f << "-R" << r << " |";
            }
        }
        cout << endl;
    }

    cout << endl;
    cout << "Stairs : F1-R1 <-> F2-R1 <-> F3-R1, and F4-R1 <-> F5-R1" << endl;
    cout << "Lift 1 : F1 (R2, R3) <-> F2 (R2, R3)" << endl;
    cout << "Lift 2 : F2-R4, F4-R4, F5-R4" << endl;
}

// Shows every objective with [X] when done and [ ] when not done
void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES])
{
    const char* names[NUM_OBJECTIVES] =
    {
        "Master Key collected",
        "Clue digit 4 found",
        "Clue digit 2 found",
        "Clue digit 7 found",
        "Cabinet unlocked",
        "Train Key acquired",
        "Fuse collected",
        "Fuse installed",
        "Lift Pass collected",
        "Lift 2 active",
        "Passenger rescued",
        "Cat Carrier collected",
        "Cat secured",
        "Train prepared",
        "Mission won",
        "Mission failed"
    };

    cout << endl;
    printHeader("OBJECTIVES");

    for (int i = 0; i < NUM_OBJECTIVES; i++)
    {
        if (objectives[i])
        {
            cout << "[X] ";
        }
        else
        {
            cout << "[ ] ";
        }
        cout << names[i] << endl;
    }
}
