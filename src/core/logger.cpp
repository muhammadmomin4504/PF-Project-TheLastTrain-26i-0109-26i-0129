#include "logger.h"
#include "util.h"
#include<iostream>
#include<fstream>
using namespace std;
// Limits used while checking a loaded save file
const int MAX_SCORE=520;
const int MAX_EMERGENCY_TRIPS=3;
void resetSessionAudit(){
    ofstream file("out/session_audit.txt");
    if(!file){
        cout<<"Unable to reset session audit."<<endl;
        return;
    }
    file.close();
}
void recordSessionAudit(const char* action,int floor,int room,int energy,int time,int score) {
    ofstream file("out/session_audit.txt",ios::app);
    if(!file){
        cout<<"Unable to record session audit."<<endl;
        return;
    }

    file<<action<<" | Location: F"<<floor<<"-R"<<room
        <<" | Energy: "<<energy
        <<" | Time: "<<time
        <<" | Score: "<<score<<endl;

    file.close();
}

void appendSessionAudit(const char* filename){
    if(filename==nullptr)
        return;

    ifstream audit("out/session_audit.txt");
    if(!audit)
        return;

    ofstream file(filename,ios::app);
    if(!file)
        return;

    file<<"\nSESSION AUDIT\n";

    char line[MAX_LINE_LEN];
    while(audit.getline(line,MAX_LINE_LEN)){
        file<<line<<'\n';
    }

    audit.close();
    file.close();
}
// Saves the whole game state into a text file
bool saveGameStateToFile(const char* filename,
 int playerFloor,int playerRoom,
int energy,int time,int score,
 const char inventory[MAX_INVENTORY_CAPACITY],
 int inventoryCount,
 const bool objectives[NUM_OBJECTIVES],
 int emergencyTripsLeft,
 const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    // Stop if no file name was given
    if(filename==nullptr)
        return false;
    
    // Validate the number of items in the inventory
    if(inventoryCount<0||inventoryCount>MAX_INVENTORY_CAPACITY)
        return false;

    // Validate the number of entities in each room
    for(int i=0;i<NUM_FLOORS;i++){
        for(int j=0;j<ROOMS_PER_FLOOR;j++){
            if(entityCounts[i][j]<0||entityCounts[i][j]>MAX_ENTITIES_PER_ROOM)
                return false;
        }
    }    
    // Try to open the file for writing
    ofstream file(filename);
    if(!file){
        cout<<"Unable to save game."<<endl;
        return false;
    }

    // where the player is and how much energy, time, score and trips are left
    file<<playerFloor<<" "<<playerRoom<<'\n';
    file<<energy<<" "<<time<<" "<<score<<'\n';
    file<<emergencyTripsLeft<<'\n';

    //  how many items the player carries, then the items themselves
    file<<inventoryCount<<'\n';
    for(int i=0;i<inventoryCount;i++){
        file<<inventory[i]<<" ";
    }
    file<<'\n';

    // every objective as 1 (done) or 0 (not done)
    for(int i=0;i<NUM_OBJECTIVES;i++){
        file<<(objectives[i]?1:0)<<" ";
    }
    file<<'\n';

    // Last lines: one line per room with item count followed by the items left in it
    for(int i=0;i<NUM_FLOORS;i++){
        for(int j=0;j<ROOMS_PER_FLOOR;j++){
            file<<entityCounts[i][j]<<" ";
            for(int k=0;k<entityCounts[i][j];k++){
                file<<roomEntities[i][j][k]<<" ";
            }
            file<<'\n';
        }
    }
    // Close the file and check whether saving was successful
    file.close();
    if(!file){
        cout<<"Error while writing save file."<<endl;
        return false;
    }
return true;

    
}

// Loads a saved game from a text file and checks that the data is valid
bool loadGameStateFromFile(const char* filename,
                           int& playerFloor,int& playerRoom,
                           int& energy,int& time,int& score,
                           char inventory[MAX_INVENTORY_CAPACITY],
                           int& inventoryCount,
                           bool objectives[NUM_OBJECTIVES],
                           int& emergencyTripsLeft,
                           char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                           int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){
    // Stop if no file name was given
    if(filename==nullptr)
        return false;

    // Try to open the save file
    ifstream file(filename);
    if(!file){
        cout<<"Saved game not found."<<endl;
        return false;
    }

    // Temporary copies, so a broken file never damages the real game data
    int tFloor,tRoom,tEnergy,tTime,tScore,tTrips,tInvCount;
    char tInv[MAX_INVENTORY_CAPACITY];
    bool tObj[NUM_OBJECTIVES];
    char tEnt[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int tCounts[NUM_FLOORS][ROOMS_PER_FLOOR];

    // Read position, resources and trips
    file>>tFloor>>tRoom;
    file>>tEnergy>>tTime>>tScore;
    file>>tTrips;
    if(!file)
        return false;

    // Check that every value is inside its allowed range
    if(tFloor<1||tFloor>NUM_FLOORS)
        return false;
    if(tRoom<1||tRoom>ROOMS_PER_FLOOR)
        return false;
    if(tEnergy<0||tEnergy>MAX_ENERGY)
        return false;
    if(tTime<0||tTime>MAX_TIME)
        return false;
    if(tScore<0||tScore>MAX_SCORE)
        return false;
    if(tTrips<0||tTrips>MAX_EMERGENCY_TRIPS)
        return false;

    // Read how many items are in the inventory and check it
    file>>tInvCount;
    if(!file)
        return false;
    if(tInvCount<0||tInvCount>MAX_INVENTORY_CAPACITY)
        return false;

    // Empty the whole inventory first, then fill the used slots
    for(int i=0;i<MAX_INVENTORY_CAPACITY;i++){
        tInv[i]=' ';
    }
    for(int i=0;i<tInvCount;i++){
        file>>tInv[i];
        if(!file)
            return false;
    }

    // Read the objectives, each one must be only 0 or 1
    for(int i=0;i<NUM_OBJECTIVES;i++){
        int v;
        file>>v;
        if(!file||(v!=0&&v!=1))
            return false;
        tObj[i]=(v==1);
    }

    // Read the items that are left in every room
    for(int i=0;i<NUM_FLOORS;i++){
        for(int j=0;j<ROOMS_PER_FLOOR;j++){
            // Item count of this room, must not be negative or too big
            file>>tCounts[i][j];
            if(!file)
                return false;
            if(tCounts[i][j]<0||tCounts[i][j]>MAX_ENTITIES_PER_ROOM)
                return false;

            // Clear the room first, then fill in the saved items
            for(int k=0;k<MAX_ENTITIES_PER_ROOM;k++){
                tEnt[i][j][k]=' ';
            }
            for(int k=0;k<tCounts[i][j];k++){
                file>>tEnt[i][j][k];
                if(!file)
                    return false;
            }
        }
    }
    file.close();
    // Everything was fine, so now copy the data into the real game variables
    playerFloor=tFloor;
    playerRoom=tRoom;
    energy=tEnergy;
    time=tTime;
    score=tScore;
    emergencyTripsLeft=tTrips;
    inventoryCount=tInvCount;
    for(int i=0;i<MAX_INVENTORY_CAPACITY;i++)
        inventory[i]=tInv[i];
    for(int i=0;i<NUM_OBJECTIVES;i++)
        objectives[i]=tObj[i];
    for(int i=0;i<NUM_FLOORS;i++){
        for(int j=0;j<ROOMS_PER_FLOOR;j++){
            entityCounts[i][j]=tCounts[i][j];
            for(int k=0;k<MAX_ENTITIES_PER_ROOM;k++)
                roomEntities[i][j][k]=tEnt[i][j][k];
        }
    }
    return true;
}
// Writes the final report when the game ends (victory or defeat)
void writeGameSummaryReport(const char* filename,
 int score,int remainingEnergy,int remainingTime,const bool objectives[NUM_OBJECTIVES],bool victory)
 {
    // Stop if no file name was given
    if(filename==nullptr)
        return;

    // Try to open the report file
    ofstream file(filename);
    if(!file){
        cout<<"Unable to write game summary."<<endl;
        return;
    }

    // Title of the report
    file<<"========================================"<<'\n';
    file<<"THE LAST TRAIN - GAME SUMMARY"<<'\n';
    file<<"========================================"<<'\n';

    // Did the player win or lose
    if(victory)
        file<<"Result: VICTORY"<<'\n';
    else
        file<<"Result: DEFEAT"<<'\n';

    // Final numbers of the game
    file<<"Final Score: "<<score<<'\n';
    file<<"Remaining Energy: "<<remainingEnergy<<'\n';
    file<<"Remaining Time: "<<remainingTime<<'\n';
    file<<'\n';
    // Names of all objectives, in the same order as the objectives array
    file<<"OBJECTIVES"<<'\n';
    const char* names[NUM_OBJECTIVES]={
        "Master Key collected",
        "Clue 4 discovered",
        "Clue 2 discovered",
        "Clue 7 discovered",
        "Cabinet unlocked",
        "Train Key collected",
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
 // Print [X] for finished objectives and [ ] for unfinished ones
    for(int i=0;i<NUM_OBJECTIVES;i++){
        if(objectives[i])
            file<<"[X] ";
        else
            file<<"[ ] ";
        file<<names[i]<<'\n';
    }
    file<<"========================================"<<'\n';
    file.close();
    appendSessionAudit(filename);
}
