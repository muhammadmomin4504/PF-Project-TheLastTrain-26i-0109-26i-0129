#include "level.h"
#include "util.h"
#include <iostream>
#include <fstream>
using namespace std;

// It Returns the name of an entity according to its character symbol
const char* getEntityName(char entitySymbol){
    if(entitySymbol==ENT_MASTER_KEY) // Here it Compares the received symbol with entity constants defined in state.h(for example Master Key will be equal to <)
        return "Master Key";    // Here it Returns the address of the corresponding entity name   (same logic for rest)
    else if(entitySymbol==ENT_ENERGY_PACK)
        return "Energy Pack";
    else if(entitySymbol==ENT_EMERGENCY_TOOLKIT)
        return "Emergency Toolkit";
    else if(entitySymbol==ENT_CLUE_4)
        return "Clue 4";
    else if(entitySymbol==ENT_FUSE)
        return "Fuse";
    else if(entitySymbol==ENT_CAT)
        return "Cat";
    else if(entitySymbol==ENT_CONTROL_PANEL)
        return "Control Panel";
    else if(entitySymbol==ENT_LIFT_PASS)
        return "Lift Pass";
    else if(entitySymbol==ENT_PASSENGER)
        return "Injured Passenger";
    else if(entitySymbol==ENT_MEDICAL_KIT)
        return "Medical Kit";
    else if(entitySymbol==ENT_EMERGENCY_CARD)
        return "Emergency Access Card";
    else if(entitySymbol==ENT_CLUE_2)
        return "Clue 2";
    else if(entitySymbol==ENT_CLUE_7)
        return "Clue 7";
    else if(entitySymbol==ENT_CABINET_TRAIN_KEY)
        return "Cabinet / Train Key";
    else if(entitySymbol==ENT_CAT_CARRIER)
        return "Cat Carrier";
    else if(entitySymbol==ENT_OBSERVATION_TOKEN)
        return "Observation Token";
    else
        return "Unknown Entity"; //if it does not match with any entity then it will return unknown entity
    
}

bool loadBuildingMap(const char* filename,char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR-1],char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR]){
    ifstream file(filename);
    if(!file){
        cout<<"Building file not found."<<endl;
        return false;
    }
    // Initializing connections, entities and their counts
    for(int i=0;i<NUM_FLOORS;i++){  //outer loop is used for total number of loors which are 5 . here i decides on which floor we are 
        for(int j=0;j<ROOMS_PER_FLOOR-1;j++) //it initillay empty all the connectivity of the floor as outer loop runs for 5 times so all the connectivities are initially empty
            horizontalConn[i][j]=' ';
        for(int j=0;j<ROOMS_PER_FLOOR;j++){ // It Initially set the number of entities in each room to zero
            entityCounts[i][j]=0;
            for(int k=0;k<MAX_ENTITIES_PER_ROOM;k++)  // It Initialize all five entity positions of the current room with empty spaces
                roomEntities[i][j][k]=' ';
        }
    }

    char line[MAX_LINE_LEN]; //max line lentgh is 256
    int floorsRead=0;  //it is used to find how many floors have been read
    bool found[NUM_FLOORS]={false};
    while(file.getline(line,MAX_LINE_LEN)){ //.get line reades entire line not just first string
        int length=0;
        while(line[length]!='\0')
            length++;
        if(length<57)  // Skips short lines that do not have the required map row length
            continue;
        // Identifying the floor row in the building map
        if(line[10]=='F'&&line[12]=='-'&&line[13]=='R'){
            int floor=line[11]-'0'-1;  // to acces the floor number
            if(floor<0||floor>=NUM_FLOORS) //floor validation
                return false;
            if(found[floor]==true) //detects duplicate floor detection
                return false;
            // It Reads the horizontal connections from fixed positions
            for(int j=0;j<ROOMS_PER_FLOOR-1;j++){
                int pos=20+j*12;   // It calculates the position of each connection in the building file
                horizontalConn[floor][j]=line[pos];  // Here it stores the connection symbol in the corresponding array position
            }
            if(!file.getline(line,MAX_LINE_LEN))
                return false;
            length=0; //resets the lentgh
            while(line[length]!='\0')
                length++;       
    
            if(length<57)
                return false;
            // It Extracts the entities from each room
            for(int room=0;room<ROOMS_PER_FLOOR;room++){  //for accessing all rooms
                int start=9+room*12;  //calculation formula according to txt file
                for(int j=start;j<start+11;j++){
                    if(line[j]!=' '){
                        int &count=entityCounts[floor][room];
                        if(count>=MAX_ENTITIES_PER_ROOM)  //check weather it reached its limit
                            return false;
                        roomEntities[floor][room][count]=line[j];
                        count++;
                    }
                }
            }
            found[floor]=true; 
            floorsRead++;
            if(floorsRead==NUM_FLOORS)
                break;
        }
    }
    file.close();
    if(floorsRead!=NUM_FLOORS) //checks weather all floors are loaded or not
        return false;
    // Ensure F1-R4 contains two energy packs
    if(entityCounts[0][3]==1&&roomEntities[0][3][0]==ENT_ENERGY_PACK){
        roomEntities[0][3][1]=ENT_ENERGY_PACK;   // Add the second energy pack to the room
        entityCounts[0][3]=2;
    }
    return true;
}

// It Loads initial resources from the file and initializes the game state
bool loadInitialState(const char* filename,int& playerFloor, int& playerRoom,int& energy, int& time, int& score,char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,bool objectives[NUM_OBJECTIVES],int& emergencyTripsLeft){
    ifstream file(filename);
    if(!file){
        cout<<"Initial state file not found."<<endl;
        return false;
    }
    char name[MAX_NAME_LEN],value[MAX_LINE_LEN];
    bool energyFound=false,timeFound=false,scoreFound=false;
    // It Reads the required initial values
    while(file>>name){
    if(stringEquals(name,"INITIAL_ENERGY:")){
        file>>energy; // It Reads the initial energy from the file
        if(!file) 
            return false;
        energyFound=true;
    }
    else if(stringEquals(name,"INITIAL_TIME:")){
        file>>time; // It Reads the initial time from the file
        if(!file) 
            return false;
        timeFound=true;
    }
    else if(stringEquals(name,"INITIAL_SCORE:")){
        file>>score; // It Reads the initial score from the file
        if(!file) 
            return false;
        scoreFound=true;
    }
    else{
        // Skips the remaining content of unnecessary lines
        file.getline(value,MAX_LINE_LEN);
    }
}
    file.close();
    // Validation
    if(!energyFound||!timeFound||!scoreFound)
        return false;
    if(energy<=0||energy>MAX_ENERGY)
        return false;
    if(time<=0||time>MAX_TIME)
        return false;
    if(score!=0)
        return false;

    playerFloor=1;
    playerRoom=1;
    inventoryCount=0;
    emergencyTripsLeft=0;
    // Clearing the inventory and objective flags
    for(int i=0;i<MAX_INVENTORY_CAPACITY;i++){
        inventory[i]=' ';
    }
    for(int i=0;i<NUM_OBJECTIVES;i++){
        objectives[i]=false;
    }
    return true;
}

// Checks whether all rooms are reachable from the selected starting position
bool validateStartingRoom(int startFloor,int startRoom,const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR-1]){
    // validation
    if(startFloor<1||startFloor>NUM_FLOORS)
        return false;
    if(startRoom<1||startRoom>ROOMS_PER_FLOOR)
        return false;
    // It Dynamically allocates a room connectivity matrix
    bool **connected=new bool*[TOTAL_ROOMS];
    // Allocate each row and initialize all its elements to false
    for(int i=0;i<TOTAL_ROOMS;i++)
        connected[i]=new bool[TOTAL_ROOMS]{false};
    // It Marks horizontal connections in both directions
    for(int i=0;i<NUM_FLOORS;i++){ // Access all floors
        for(int j=0;j<ROOMS_PER_FLOOR-1;j++){
            char c=horizontalConn[i][j];
            if(c=='D'||c=='W'||c=='L'||c=='1'){  // It checks whether a possible connection exists
                int a=i*ROOMS_PER_FLOOR+j;    // Calculates left room index
                int b=a+1;   // calculates the right room index
                connected[a][b]=true;
                connected[b][a]=true;
            }
        }
    }
    // Staircase connections
    connected[0][4]=true; //between floor 1 and 2
    connected[4][0]=true;
    connected[4][8]=true;//between floor 2 and 3
    connected[8][4]=true;
    connected[12][16]=true;//between floor 4 and 5
    connected[16][12]=true;
    // Lift 1 connections
    connected[1][5]=true;  //through room 2 between floor 1 and 2
    connected[5][1]=true;
    connected[2][6]=true;  //through room 3 between floor 1 and 2
    connected[6][2]=true;
    // Lift 2 connections
    connected[7][15]=true; //between floor 2 and 4
    connected[15][7]=true;
    connected[15][19]=true;  //between floor 4 and 5
    connected[19][15]=true;
    connected[7][19]=true;  //between floor 2 and 5
    connected[19][7]=true;

    bool visited[TOTAL_ROOMS]={false};  //initially every room unreachable
    int start=(startFloor-1)*ROOMS_PER_FLOOR+(startRoom-1); 
    visited[start]=true; // Mark starting room as reachable
    // It Repeatedly marks rooms reachable from visited rooms
    for(int k=0;k<TOTAL_ROOMS;k++){
        for(int i=0;i<TOTAL_ROOMS;i++){
            if(visited[i]==true){
                for(int j=0;j<TOTAL_ROOMS;j++){
                    if(connected[i][j]==true)
                        visited[j]=true;
                }
            }
        }
    }
    // It Checks whether every room is reachable
    bool valid=true;
    for(int i=0;i<TOTAL_ROOMS;i++){
        if(visited[i]==false)
            valid=false;
    }
    // It Releases dynamically allocated memory
    for(int i=0;i<TOTAL_ROOMS;i++)
        delete[] connected[i];
    delete[] connected;
    return valid;
}
// Modular implementation using primitive arrays for map parsing and verification