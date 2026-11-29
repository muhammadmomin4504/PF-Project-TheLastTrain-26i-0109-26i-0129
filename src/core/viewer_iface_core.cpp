#include "viewer_iface.h"
#include "util.h"
#include "level.h"
#include <iostream>
#include <fstream>
using namespace std;
// Display player's current location, resources, score and inventory
void renderDashboard(int playerFloor,int playerRoom,int energy,int time,int score,const char inventory[MAX_INVENTORY_CAPACITY],int inventoryCount,int emergencyTripsLeft){
    // Validates inventory count before accessing the inventory array
    if(inventoryCount<0||inventoryCount>MAX_INVENTORY_CAPACITY)
        return;
    printHeader("THE LAST TRAIN");
    cout<<"Location: F"<<playerFloor<<"-R"<<playerRoom<<endl;
    cout<<"Energy: "<<energy<<"/"<<MAX_ENERGY<<endl;
    cout<<"Time: "<<time<<"/"<<MAX_TIME<<endl;
    cout<<"Score: "<<score<<endl;
    cout<<"Emergency trips left: "<<emergencyTripsLeft<<endl;
    cout<<"Inventory: ";
    if(inventoryCount==0){ //checks if player has any collected items
        cout<<"Empty";
    }
    else{
        for(int i=0;i<inventoryCount;i++){  //it displays the name of all the collected item instead of their symbol
            cout<<getEntityName(inventory[i]);
            if(i<inventoryCount-1)
                cout<<", "; //separates item names with commas
        }
    }
    cout<<endl;
    cout<<"========================================"<<endl;
}
// It displays all available entities in selected room
void renderRoomDetails(int floor,int room,const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],int entityCount){
    if(floor<1||floor>NUM_FLOORS||room<1||room>ROOMS_PER_FLOOR){
        cout<<"Invalid room."<<endl; //validation for floor number and room number
        return;
    }
    if(entityCount<0||entityCount>MAX_ENTITIES_PER_ROOM)
        return; //entities validation
    cout<<"Room: F"<<floor<<"-R"<<room<<endl;
    
    if(entityCount==0){
        cout<<"No entities in this room."<<endl;
        return;
    }
    cout<<"Available entities:"<<endl;
    // display names and symbol of all the available entities
    for(int i=0;i<entityCount;i++){
        char item=roomEntities[floor-1][room-1][i];
        if(item!=ENT_NONE)
            cout<<item<<" : "<<getEntityName(item)<<endl;
    }
}
// It displays the ASCII building map and tells player's current position
void renderAsciiBuilding(int playerFloor,int playerRoom){
    ifstream file("data/building.txt");
    if(!file){  //checks if file is loaded successfully or not
        cout<<"Building map not found."<<endl;
        return;  
    }
    char line[MAX_LINE_LEN];
    while(file.getline(line,MAX_LINE_LEN)){  //it reads one line at a time
        if(stringEquals(line,"D = Ordinary door"))
            break;
        int length=0;
        while(line[length]!='\0'){
            length++;  //calculates the length of cuurent line
        }
        // Here it searches room label matching with player's current location
        for(int i=0;i<length-4;i++){
            if(line[i]=='F'&&line[i+1]==playerFloor+'0'&&line[i+2]=='-'&&line[i+3]=='R'&&line[i+4]==playerRoom+'0'){
                if(i+5<length && line[i+5]==' ')
                    line[i+5]='P';
            }
        }
        cout<<line<<endl;
    }
    file.close();
    cout<<"P = Player"<<endl;
}
// Displays the completion status of all game objectives
void renderObjectivesChecklist(const bool objectives[NUM_OBJECTIVES]){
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
    printHeader("OBJECTIVES");
    // Displays a checked box for completed objectives and an empty box for incomplete ones
    for(int i=0;i<NUM_OBJECTIVES;i++){
        if(objectives[i]==true)
            cout<<"[X] ";
        else
            cout<<"[ ] ";
        cout<<names[i]<<endl;
    }
}
// Terminal UI and dashboard rendering using primitive parameters
