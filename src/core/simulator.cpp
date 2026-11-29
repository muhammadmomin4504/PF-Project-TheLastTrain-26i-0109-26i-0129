#include "simulator.h"
#include "physics.h"
#include "switches.h"
#include "logger.h"
#include "viewer_iface.h"
#include "util.h"
// Modular simulation loop using primitive variables
#include "level.h"
#include <iostream>
using namespace std;

// Moves the player to a neighbouring room if the move is allowed
bool handleMoveCommand(int targetFloor,int targetRoom,int& currentFloor,int& currentRoom,int& energy,int& time,const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR-1],
                       const char inventory[MAX_INVENTORY_CAPACITY],int inventoryCount,int& emergencyTripsLeft,bool lift2Operational){
    // First check that the two rooms are actually connected, and find how (door, window, lift...)
    char connType;
    if(isDirectlyConnected(currentFloor,currentRoom,targetFloor,targetRoom,horizontalConn,connType)==false){
        cout<<"Rooms are not connected."<<endl;
        return false;
    }
    // Then check that the player is allowed to pass (key, lift pass, emergency card...)
    if(canTraverse(targetFloor,targetRoom,connType,inventory,inventoryCount,emergencyTripsLeft,lift2Operational)==false){
        cout<<"Movement not allowed."<<endl;
        return false;
    }
    // Take away energy and time, the amount depends on how the player moved
    if(connType==CONN_WINDOW){
        // Climbing through a window
        applyResourceDelta(energy,time,COST_MOVE_WINDOW_ENERGY,COST_MOVE_WINDOW_TIME);
    }
    else if(connType==CONN_LIFT1 || connType==CONN_LIFT2){
        // Using a lift
        applyResourceDelta(energy,time,COST_MOVE_LIFT_ENERGY,COST_MOVE_LIFT_TIME);
        // A broken Lift 2 works only on emergency trips, so one trip is used up
        if(connType==CONN_LIFT2 && lift2Operational==false){
            emergencyTripsLeft--;
        }
    }
    else{
        // Normal door or staircase
        applyResourceDelta(energy,time,COST_MOVE_ORDINARY_ENERGY,COST_MOVE_ORDINARY_TIME);
    }
    // The move worked, so update the player's position
    currentFloor=targetFloor;
    currentRoom=targetRoom;
    cout<<"Moved to F"<<currentFloor
        <<"-R"<<currentRoom<<endl;
    return true;
}

// Searches the current room, shows what is inside and reveals any clue digits
bool handleInspectCommand(int currentFloor,int currentRoom,int& energy,int& time,const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int entityCount,bool objectives[NUM_OBJECTIVES],int& score){
    // Make sure the position, item count and resources are all valid
    if(currentFloor<1 || currentFloor>NUM_FLOORS)
        return false;
    if(currentRoom<1 || currentRoom>ROOMS_PER_FLOOR)
        return false;
    if(entityCount<0 || entityCount>MAX_ENTITIES_PER_ROOM)
        return false;
    if(energy<=0 || time<=0)
        return false;
    // Searching costs a little energy and time
    applyResourceDelta(energy,time,COST_INSPECT_ENERGY,COST_INSPECT_TIME);
    // Show the room's contents on screen
    renderRoomDetails(currentFloor,currentRoom,roomEntities,entityCount);
    // Look at every item in the room and give points only for clues found for the first time
    for(int i=0;i<entityCount;i++){
        char item=roomEntities[currentFloor-1][currentRoom-1][i];
        if(item==ENT_CLUE_4 && objectives[OBJ_CLUE_4]==false){
            objectives[OBJ_CLUE_4]=true;
            applyScoreDelta(score,SCORE_CLUE_FOUND);
            cout<<"Clue 4 discovered!"<<endl;
        }
        else if(item==ENT_CLUE_2 && objectives[OBJ_CLUE_2]==false){
            objectives[OBJ_CLUE_2]=true;
            applyScoreDelta(score,SCORE_CLUE_FOUND);
            cout<<"Clue 2 discovered!"<<endl;
        }
        else if(item==ENT_CLUE_7 && objectives[OBJ_CLUE_7]==false){
            objectives[OBJ_CLUE_7]=true;
            applyScoreDelta(score,SCORE_CLUE_FOUND);
            cout<<"Clue 7 discovered!"<<endl;
        }
    }
    recordSessionAudit("Room inspected",currentFloor,currentRoom,energy,time,score);
    return true;
}

// Picks up an item from the current room (or uses it at once if it is a bonus item)
bool handleCollectCommand(char itemSymbol,int currentFloor,int currentRoom,int& energy,int& time,int& score,char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int& entityCount,char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,bool objectives[NUM_OBJECTIVES]){
    // Array positions start from 0, so subtract 1 from floor and room
    int f=currentFloor-1;
    int r=currentRoom-1;
    int position=-1; // where the item sits in the room's list (-1 means not found yet)
    // Make sure the position, item count and resources are all valid
    if(f<0 || f>=NUM_FLOORS || r<0 || r>=ROOMS_PER_FLOOR)
        return false;
    if(entityCount<0 || entityCount>MAX_ENTITIES_PER_ROOM)
        return false;
    if(energy<=0 || time<=0)
        return false;
    // Look for the requested item in this room
    for(int i=0;i<entityCount;i++){
        if(roomEntities[f][r][i]==itemSymbol){
            position=i;
            break;
        }
    }
    if(position==-1){
        cout<<"Item not found in this room."<<endl;
        return false;
    }
    // Some things can be seen but never picked up
    if(itemSymbol==ENT_NONE||itemSymbol==ENT_CAT||itemSymbol==ENT_PASSENGER ||itemSymbol==ENT_CONTROL_PANEL ||itemSymbol==ENT_CLUE_4 ||itemSymbol==ENT_CLUE_2 ||itemSymbol==ENT_CLUE_7){
        cout<<"This item cannot be collected."<<endl;
        return false;
    }
    // The train key stays locked in the cabinet until the cabinet is opened
    if(itemSymbol==ENT_CABINET_TRAIN_KEY &&objectives[OBJ_CABINET_UNLOCKED]==false){
        cout<<"Unlock the cabinet first."<<endl;
        return false;
    }
    // Energy packs, toolkits and tokens give their bonus straight away and are not stored
    if(itemSymbol==ENT_ENERGY_PACK){
        applyResourceDelta(energy,time,BONUS_ENERGY_PACK,0);
    }
    else if(itemSymbol==ENT_EMERGENCY_TOOLKIT){
        applyResourceDelta(energy,time,BONUS_EMERGENCY_TOOLKIT,0);
    }
    else if(itemSymbol==ENT_OBSERVATION_TOKEN){
        applyResourceDelta(energy,time,0,BONUS_OBSERVATION_TOKEN);
    }
    else{
        // Every other item goes into the inventory, if there is space
        if(addItem(inventory,inventoryCount,itemSymbol)==false){
            cout<<"Inventory is full."<<endl;
            return false;
        }
        // Picking up an item costs energy and time
        applyResourceDelta(energy,time,COST_ITEM_PICKUP_ENERGY,COST_ITEM_PICKUP_TIME);
        // Mark the matching objective as done and give points where needed
        if(itemSymbol==ENT_MASTER_KEY){
            objectives[OBJ_MASTER_KEY]=true;
            applyScoreDelta(score,SCORE_KEY_COLLECT);
        }
        else if(itemSymbol==ENT_FUSE){
            objectives[OBJ_FUSE_COLLECTED]=true;
        }
        else if(itemSymbol==ENT_LIFT_PASS){
            objectives[OBJ_LIFT_PASS]=true;
            applyScoreDelta(score,SCORE_LIFT_PASS);
        }
        else if(itemSymbol==ENT_CAT_CARRIER){
            objectives[OBJ_CAT_CARRIER]=true;
        }
        else if(itemSymbol==ENT_CABINET_TRAIN_KEY){
            objectives[OBJ_TRAIN_KEY]=true;
            applyScoreDelta(score,SCORE_TRAIN_KEY);
        }
    }
    // Remove the item from the room by shifting the items after it one step to the left
    for(int i=position;i<entityCount-1;i++){
        roomEntities[f][r][i]=roomEntities[f][r][i+1];
    }
    entityCount--;
    roomEntities[f][r][entityCount]=ENT_NONE;
    cout<<getEntityName(itemSymbol)<<" collected."<<endl;
    recordSessionAudit(getEntityName(itemSymbol),currentFloor,currentRoom,energy,time,score);
    return true;
}

// Uses an item from the inventory (fuse, medical kit, cat carrier or train key)
bool handleUseCommand(char itemSymbol,int currentFloor,int currentRoom,int& energy,int& time,int& score,char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,bool objectives[NUM_OBJECTIVES]){
    // The player must still have energy and time
    if(energy<=0 || time<=0)
        return false;
    // The item must really be in the inventory
    if(hasItem(inventory,inventoryCount,itemSymbol)==false){
        cout<<"Required item is not in inventory."<<endl;
        return false;
    }
    if(itemSymbol==ENT_FUSE){
        // The fuse works only at the Control Panel in F3-R4
        if(currentFloor!=3 || currentRoom!=4){
            cout<<"Go to the Control Panel first."<<endl;
            return false;
        }
        if(installFuseControlPanel(inventory,inventoryCount,objectives,score)==false){
            return false;
        }
        cout<<"Fuse installed. Lift 2 repaired."<<endl;
    }
    else if(itemSymbol==ENT_MEDICAL_KIT){
        // The medical kit treats the passenger in F4-R1
        if(currentFloor!=4 || currentRoom!=1){
            cout<<"Passenger is in F4-R1."<<endl;
            return false;
        }
        if(objectives[OBJ_PASSENGER_RESCUED]==true){
            cout<<"Passenger already rescued."<<endl;
            return false;
        }
        // The kit is used up, the passenger is rescued and the player scores
        removeItem(inventory,inventoryCount,ENT_MEDICAL_KIT);
        objectives[OBJ_PASSENGER_RESCUED]=true;
        applyScoreDelta(score,SCORE_RESCUE_PASSENGER);
        cout<<"Passenger rescued successfully."<<endl;
    }
    else if(itemSymbol==ENT_CAT_CARRIER){
        // The carrier secures the cat in F3-R3
        if(currentFloor!=3 || currentRoom!=3){
            cout<<"Cat is in F3-R3."<<endl;
            return false;
        }
        if(objectives[OBJ_CAT_SECURED]==true){
            cout<<"Cat already secured."<<endl;
            return false;
        }
        // The carrier is used up, the cat is secured and the player scores
        removeItem(inventory,inventoryCount,ENT_CAT_CARRIER);
        objectives[OBJ_CAT_SECURED]=true;
        applyScoreDelta(score,SCORE_SECURE_CAT);
        cout<<"Cat secured successfully."<<endl;
    }
    else if(itemSymbol==ENT_CABINET_TRAIN_KEY){
        // The train key prepares the train on the platform in F5-R2
        if(currentFloor!=5 || currentRoom!=2){
            cout<<"Train platform is in F5-R2."<<endl;
            return false;
        }
        if(objectives[OBJ_TRAIN_PREPARED]==true){
            cout<<"Train already prepared."<<endl;
            return false;
        }

        // Everything else must be finished before the train can leave
        if(objectives[OBJ_PASSENGER_RESCUED]==false||objectives[OBJ_CAT_SECURED]==false||objectives[OBJ_FUSE_INSTALLED]==false||objectives[OBJ_LIFT_PASS]==false){
            cout<<"Complete the remaining objectives first."<<endl;
            return false;
        }
        objectives[OBJ_TRAIN_PREPARED]=true;
        applyScoreDelta(score,SCORE_PREPARE_TRAIN);
        cout<<"Train prepared and boarded."<<endl;
    }
    else{
        // Any other item has no use
        cout<<"This item cannot be used here."<<endl;
        return false;
    }
    // Using an item costs energy and time (only charged when the use worked)
    applyResourceDelta(energy,time,COST_ITEM_USE_ENERGY,COST_ITEM_USE_TIME);
    recordSessionAudit(getEntityName(itemSymbol),currentFloor,currentRoom,energy,time,score);
    return true;
}

// Tries to open the cabinet in F5-R1 using the code typed by the player
bool handleUnlockCabinetCommand(const char* code,int currentFloor,int currentRoom,bool objectives[NUM_OBJECTIVES],int& score,char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int& entityCount){
    // The cabinet is only in F5-R1
    if(currentFloor!=5 || currentRoom!=1){
        cout<<"Cabinet is in F5-R1."<<endl;
        return false;
    }
    if(objectives[OBJ_CABINET_UNLOCKED]==true){
        cout<<"Cabinet already unlocked."<<endl;
        return false;
    }
    // Check that the cabinet is still in the room's item list
    if(entityCount<0||entityCount>MAX_ENTITIES_PER_ROOM)
        return false;
    bool cabinetFound=false;
    for(int i=0;i<entityCount;i++){
        if(roomEntities[4][0][i]==ENT_CABINET_TRAIN_KEY){
            cabinetFound=true;
            break;
        }
    }
    if(cabinetFound==false){
        cout<<"Cabinet not found."<<endl;
        return false;
    }
    // Check the code (it also needs all three clues to have been found)
    if(verifyCabinetCode(code,objectives)==false){
        cout<<"Incorrect code or missing clues."<<endl;
        return false;
    }
    // Correct code: unlock the cabinet and give points
    objectives[OBJ_CABINET_UNLOCKED]=true;
    applyScoreDelta(score,SCORE_CABINET_UNLOCK);
    cout<<"Cabinet unlocked successfully."<<endl;
    cout<<"You can now collect the Train Key (^)."<<endl;
    return true;
}

// Says whether the game should stop now (ran out of resources, quit, or finished)
bool checkEndConditions(int energy,int time,const bool objectives[NUM_OBJECTIVES]){
    // Out of energy or time means the game is over
    if(energy<=0 || time<=0){
        return true;
    }
    // The mission was already marked as failed
    if(objectives[OBJ_MISSION_FAILED]==true){
        return true;
    }
    // The mission was already marked as won
    if(objectives[OBJ_MISSION_WON]==true){
        return true;
    }
    // All the objectives needed to win are done
    if(objectives[OBJ_TRAIN_PREPARED]==true&&objectives[OBJ_PASSENGER_RESCUED]==true&&objectives[OBJ_CAT_SECURED]==true&&objectives[OBJ_FUSE_INSTALLED]==true&&objectives[OBJ_TRAIN_KEY]==true&&objectives[OBJ_LIFT_PASS]==true){
        return true;
    }
    return false;
}

// Reads one whole number from the keyboard.
// Returns 1 if a number was read, 0 if the input was not a number (it is cleaned up),
// and -1 if the input has ended completely.
static int readInteger(int& value){
    if(cin>>value)
        return 1;
    if(cin.eof())
        return -1;
    cin.clear();
    cin.ignore(10000,'\n');
    return 0;
}

// Removes one entity (for example the rescued passenger or the secured cat) from a room
// by shifting the entities after it one step to the left
static void removeEntityFromRoom(char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR],int f,int r,char entity){
    if(f<0||f>=NUM_FLOORS||r<0||r>=ROOMS_PER_FLOOR)
        return;
    if(entityCounts[f][r]<0||entityCounts[f][r]>MAX_ENTITIES_PER_ROOM)
        return;
    for(int i=0;i<entityCounts[f][r];i++){
        if(roomEntities[f][r][i]==entity){
            for(int j=i;j<entityCounts[f][r]-1;j++){
                roomEntities[f][r][j]=roomEntities[f][r][j+1];
            }
            entityCounts[f][r]--;
            roomEntities[f][r][entityCounts[f][r]]=ENT_NONE;
            break;
        }
    }
}

// Prints the list of actions the player can choose during the game
static void printGameMenu(){
    cout<<endl;
    cout<<"1. Move"<<endl;
    cout<<"2. Inspect Room"<<endl;
    cout<<"3. Collect Item"<<endl;
    cout<<"4. Use Item"<<endl;
    cout<<"5. Unlock Cabinet"<<endl;
    cout<<"6. View Building Map"<<endl;
    cout<<"7. View Objectives"<<endl;
    cout<<"8. Save and Exit"<<endl;
    cout<<"9. Quit Game"<<endl;
    cout<<"Enter choice: ";
}

// Shows the main menu until the player starts a new game, loads a game or exits.
// Returns true to continue into the game, false to leave the program.
// "loaded" tells the caller whether the game came from a save file.
static bool runMainMenu(bool& loaded,int& playerFloor,int& playerRoom,int& energy,int& time,int& score,char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,
                        bool objectives[NUM_OBJECTIVES],int& emergencyTripsLeft,char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR-1],char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){
    int choice;
    while(true){
        printHeader("THE LAST TRAIN");
        cout<<"1. New Game"<<endl;
        cout<<"2. Load Game"<<endl;
        cout<<"3. Exit"<<endl;
        cout<<"Enter choice: ";
        // If the input is not a number, ask again (stop if the input has ended)
        int status=readInteger(choice);
        if(status==-1)
            return false;
        if(status==0){
            cout<<"Invalid input."<<endl;
            continue;
        }
        if(choice==1){
            // New game: leave the menu and start from the initial state
            resetSessionAudit();
            return true;
        }
        else if(choice==2){
            // Load game: read the saved game from the file
            loaded=loadGameStateFromFile(
                "out/savegame.txt",playerFloor,playerRoom,energy,time,score,inventory,inventoryCount,objectives,emergencyTripsLeft,roomEntities,entityCounts);
            if(loaded==true){
                cout<<"Game loaded successfully."<<endl;
                return true;
            }
            cout<<"Unable to load saved game."<<endl;
            // Loading failed, so reset the game back to its starting state
            if(!loadBuildingMap("data/building.txt",
                                horizontalConn,roomEntities,entityCounts))
                return false;
            if(!loadInitialState("data/initial-state.txt",
                                playerFloor,playerRoom,energy,time,score,inventory,inventoryCount,objectives,emergencyTripsLeft))
                return false;
        }
        else if(choice==3){
            // Exit the program
            return false;
        }
        else{
            cout<<"Invalid choice."<<endl;
        }
    }
}

// Asks for the starting floor and room until a valid one is entered.
// Returns false only if the input has ended.
static bool chooseStartingRoom(int& playerFloor,int& playerRoom,const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR-1]){
    renderAsciiBuilding(playerFloor,playerRoom);
    while(true){
        cout<<"Enter starting floor (1-5): ";
        int status=readInteger(playerFloor);
        if(status==-1)
            return false;
        if(status==0)
            continue;
        cout<<"Enter starting room (1-4): ";
        status=readInteger(playerRoom);
        if(status==-1)
            return false;
        if(status==0)
            continue;
        // Accept the room only if every room can be reached from it
        if(validateStartingRoom(playerFloor,playerRoom,horizontalConn)){
            return true;
        }
        cout<<"Invalid starting room."<<endl;
    }
}

// Move action: asks for the target floor and room, then tries to move there.
// Returns false only if the input has ended.
static bool promptMove(int& playerFloor,int& playerRoom,int& energy,int& time,int score,const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR-1],
                       const char inventory[MAX_INVENTORY_CAPACITY],int inventoryCount,int& emergencyTripsLeft,const bool objectives[NUM_OBJECTIVES]){
    int targetFloor;
    int targetRoom;
    cout<<"Enter target floor: ";
    int status=readInteger(targetFloor);
    if(status==-1)
        return false;
    if(status==0)
        return true; // bad input: go back to the menu
    cout<<"Enter target room: ";
    status=readInteger(targetRoom);
    if(status==-1)
        return false;
    if(status==0)
        return true;
    bool moved=handleMoveCommand(
        targetFloor,targetRoom,
        playerFloor,playerRoom,
        energy,time,horizontalConn,
        inventory,inventoryCount,
        emergencyTripsLeft,
        objectives[OBJ_LIFT2_ACTIVE]);
        if(moved==true){
            recordSessionAudit("Player moved",playerFloor,playerRoom,energy,time,score);
        }
    return true;
}

// Collect action: asks for the item symbol and picks it up.
// Returns false only if the input has ended.
static bool promptCollect(int playerFloor,int playerRoom,int& energy,int& time,int& score,char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                          int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR],char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,bool objectives[NUM_OBJECTIVES],int& emergencyTripsLeft){
    char item;
    cout<<"Enter item symbol: ";
    if(!(cin>>item))
        return false;
    bool collected=handleCollectCommand(
        item,playerFloor,playerRoom,
        energy,time,score,
        roomEntities,
        entityCounts[playerFloor-1][playerRoom-1],
        inventory,inventoryCount,
        objectives);

    // Picking up the Emergency Access Card gives 3 emergency lift trips
    if(collected==true && item==ENT_EMERGENCY_CARD){
        emergencyTripsLeft=3;
    }
    return true;
}

// Use action: asks for the item symbol and uses it.
// Returns false only if the input has ended.
static bool promptUse(int playerFloor,int playerRoom,int& energy,int& time,int& score,char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                      int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR],char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,bool objectives[NUM_OBJECTIVES]){
    char item;
    cout<<"Enter item symbol: ";
    if(!(cin>>item))
        return false;
    bool used=handleUseCommand(
        item,playerFloor,playerRoom,
        energy,time,score,
        inventory,inventoryCount,
        objectives);
    // After a rescue, take the passenger or the cat out of the room
    if(used==true &&(item==ENT_MEDICAL_KIT||item==ENT_CAT_CARRIER)){
        // Medical kit rescues the passenger, cat carrier secures the cat
        char entity;
        if(item==ENT_MEDICAL_KIT)
            entity=ENT_PASSENGER;
        else
            entity=ENT_CAT;
        removeEntityFromRoom(roomEntities,entityCounts,playerFloor-1,playerRoom-1,entity);
    }
    return true;
}

// Unlock cabinet action: reads the code (cin.width stops it from overflowing the array).
// Returns false only if the input has ended.
static bool promptUnlockCabinet(int playerFloor,int playerRoom,int& energy,int& time,int& score,char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                                int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR],bool objectives[NUM_OBJECTIVES]){
    char code[MAX_NAME_LEN];
    cout<<"Enter cabinet code: ";
    cin.width(MAX_NAME_LEN);
    if(!(cin>>code))
        return false;
    cin.ignore(10000,'\n');
    bool unlocked=handleUnlockCabinetCommand(
        code,playerFloor,playerRoom,
        objectives,score,
        roomEntities,
        entityCounts[playerFloor-1][playerRoom-1]);
    // Only a successful unlock costs energy and time
    if(unlocked==true){
        applyResourceDelta(
            energy,time,
            COST_ITEM_USE_ENERGY,
            COST_ITEM_USE_TIME);
        recordSessionAudit("Cabinet unlocked",playerFloor,playerRoom,energy,time,score);
    }
    return true;
}

// Save action: writes the game to the save file. Returns true if it worked.
static bool saveGame(int playerFloor,int playerRoom,int energy,int time,int score,const char inventory[MAX_INVENTORY_CAPACITY],int inventoryCount,
                     const bool objectives[NUM_OBJECTIVES],int emergencyTripsLeft,const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){
    bool saved=saveGameStateToFile(
        "out/savegame.txt",
        playerFloor,playerRoom,
        energy,time,score,
        inventory,inventoryCount,
        objectives,emergencyTripsLeft,
        roomEntities,entityCounts);
    if(saved==true){
        cout<<"Game saved successfully."<<endl;
        recordSessionAudit("Game saved",playerFloor,playerRoom,energy,time,score);
        return true;
    }
    // If saving failed, the caller keeps the game running so progress is not lost
    cout<<"Unable to save game."<<endl;
    return false;
}

// Game over: decides victory or defeat, shows the final screens and writes the summary file
static void showFinalResult(int playerFloor,int playerRoom,int energy,int time,int& score,
                            const char inventory[MAX_INVENTORY_CAPACITY],int inventoryCount,bool objectives[NUM_OBJECTIVES],int emergencyTripsLeft){
    bool victory=false;
    // Victory needs energy and time left, no failure, and the train prepared
    if(energy>0&&time>0&&
        objectives[OBJ_MISSION_FAILED]==false&&
        objectives[OBJ_TRAIN_PREPARED]==true&&
        objectives[OBJ_PASSENGER_RESCUED]==true&&
        objectives[OBJ_CAT_SECURED]==true&&
        objectives[OBJ_FUSE_INSTALLED]==true&&
        objectives[OBJ_TRAIN_KEY]==true&&
        objectives[OBJ_LIFT_PASS]==true){
        victory=true;
        // Give the victory bonus only once
        if(objectives[OBJ_MISSION_WON]==false){
            objectives[OBJ_MISSION_WON]=true;
            applyScoreDelta(score,SCORE_MISSION_VICTORY);
        }
        printHeader("MISSION SUCCESSFUL");
        cout<<"You caught the last train!"<<endl;
        recordSessionAudit("Mission successful",playerFloor,playerRoom,energy,time,score);
    }
    else{
        // Anything else is a defeat
        objectives[OBJ_MISSION_FAILED]=true;
        printHeader("MISSION FAILED");
        cout<<"You missed the last train."<<endl;
        recordSessionAudit("Mission failed",playerFloor,playerRoom,energy,time,score);
    }
    // Show the final status and write the game summary file
    renderDashboard(playerFloor,playerRoom,energy,time,score,inventory,inventoryCount,emergencyTripsLeft);
    renderObjectivesChecklist(objectives);
    writeGameSummaryReport(
        "out/game_summary.txt",
        score,energy,time,objectives,victory);
    cout<<"Game summary generated."<<endl;
}

// Runs the whole game: main menu, starting room, gameplay loop and the final result
void runSimulation(int& playerFloor,int& playerRoom,int& energy,int& time,int& score,char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,bool objectives[NUM_OBJECTIVES],int& emergencyTripsLeft,
                   char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR-1],char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){
    int choice;          // the action the player types
    bool running=true;   // becomes false when the player quits
    bool loaded=false;   // true when the game was loaded from a save file

    // Main menu: new game, load game or exit
    if(runMainMenu(loaded,playerFloor,playerRoom,energy,time,score,inventory,inventoryCount,objectives,emergencyTripsLeft,horizontalConn,roomEntities,entityCounts)==false)
        return;

    // A new game needs a starting room (a loaded game already has the saved position)
    if(loaded==false){
        if(chooseStartingRoom(playerFloor,playerRoom,horizontalConn)==false)
            return;
    }
    if(loaded==false){
        recordSessionAudit("Game started",playerFloor,playerRoom,energy,time,score);
    }
    else{
        recordSessionAudit("Game resumed",playerFloor,playerRoom,energy,time,score);
    }
    // Main gameplay loop: runs until the game ends or the player quits
    while(running==true &&
          checkEndConditions(energy,time,objectives)==false){
        // Show energy, time, score and inventory, then the action menu
        renderDashboard(playerFloor,playerRoom,energy,time,score,inventory,inventoryCount,emergencyTripsLeft);
        printGameMenu();
        int status=readInteger(choice);
        if(status==-1)
            return;
        if(status==0){
            cout<<"Invalid input."<<endl;
            continue;
        }
        if(choice==1){
            // Move to another room
            if(promptMove(playerFloor,playerRoom,energy,time,score,horizontalConn,inventory,inventoryCount,emergencyTripsLeft,objectives)==false)
                return;
        }
        else if(choice==2){
            // Inspect: search the room the player is standing in
            handleInspectCommand(
                playerFloor,playerRoom,
                energy,time,
                roomEntities,
                entityCounts[playerFloor-1][playerRoom-1],
                objectives,score);
        }
        else if(choice==3){
            // Collect an item
            if(promptCollect(playerFloor,playerRoom,energy,time,score,
                             roomEntities,entityCounts,
                             inventory,inventoryCount,
                             objectives,emergencyTripsLeft)==false)
                return;
        }
        else if(choice==4){
            // Use an item
            if(promptUse(playerFloor,playerRoom,energy,time,score,
                         roomEntities,entityCounts,
                         inventory,inventoryCount,objectives)==false)
                return;
        }
        else if(choice==5){
            // Unlock the cabinet
            if(promptUnlockCabinet(playerFloor,playerRoom,energy,time,score,
                                   roomEntities,entityCounts,objectives)==false)
                return;
        }
        else if(choice==6){
            // Show the building map with the player's position
            renderAsciiBuilding(playerFloor,playerRoom);
        }
        else if(choice==7){
            // Show the list of finished and unfinished objectives
            renderObjectivesChecklist(objectives);
        }
        else if(choice==8){
            // Save the game and leave (stay in the game if saving failed)
            if(saveGame(playerFloor,playerRoom,energy,time,score,
                        inventory,inventoryCount,objectives,emergencyTripsLeft,roomEntities,entityCounts)==true)
                return;
        }
        else if(choice==9){
            // Quit the game: this counts as a failed mission
            objectives[OBJ_MISSION_FAILED]=true;
            running=false;
        }
        else{
            cout<<"Invalid choice."<<endl;
        }
    }

    // Game over: show the result and write the summary
    showFinalResult(playerFloor,playerRoom,energy,time,score,inventory,inventoryCount,objectives,emergencyTripsLeft);
}
// Modular simulation loop using primitive variables