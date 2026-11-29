#include "physics.h"
#include "util.h"
using namespace std;
// This function Updates the player's energy and time according to the performed action
void applyResourceDelta(int &energy,int &time,int deltaEnergy,int deltaTime){
    energy+=deltaEnergy; //// Keeps energy and time within their minimum and maximum limits
    time+=deltaTime;
    // Keeping the energy and time within limits
    energy=clampInt(energy,0,MAX_ENERGY);
    time=clampInt(time,0,MAX_TIME);
}
// This function updates the player's score according to the performed action
void applyScoreDelta(int &score,int deltaScore){
    score+=deltaScore;
}
// Adds the required item to the player's inventory
bool hasItem(const char inventory[MAX_INVENTORY_CAPACITY],int inventoryCount,char itemSymbol){
    if(inventoryCount<0||inventoryCount>MAX_INVENTORY_CAPACITY)
        return false;
    for(int i=0;i<inventoryCount;i++){ // It only searches Searches the occupied positions of the inventory
        if(inventory[i]==itemSymbol)
            return true;
    }
    return false;
}
// It Adds the item required for player's inventory
bool addItem(char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,char itemSymbol){
    if(inventoryCount<0||inventoryCount>=MAX_INVENTORY_CAPACITY) //when inventory full it prevents adding 
        return false;
    inventory[inventoryCount]=itemSymbol; // It basically stores item at next available index
    inventoryCount++;
    return true;
}
// It removes required item from the player's inventory
bool removeItem(char inventory[MAX_INVENTORY_CAPACITY],int &inventoryCount,char itemSymbol){
    if(inventoryCount<0||inventoryCount>MAX_INVENTORY_CAPACITY)
    return false;
    for(int i=0;i<inventoryCount;i++){    // Here it searches for the item that needs to be removed
        if(inventory[i]==itemSymbol){
            // Shifting the remaining items to the left
            for(int j=i;j<inventoryCount-1;j++)
                inventory[j]=inventory[j+1];
            inventoryCount--;
            inventory[inventoryCount]=' ';  // Here last occupied position is cleared
            return true;
        }
    }
    return false;
}
// Checks whether two rooms are directly connected and identifies their connection type
bool isDirectlyConnected(int fromF,int fromR,int toF,int toR,const char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR-1],char& outConnType){
    outConnType=CONN_NONE;
    if(fromF<1||fromF>NUM_FLOORS||toF<1||toF>NUM_FLOORS)  //It Validates the current and target floor numbers
        return false;
    if(fromR<1||fromR>ROOMS_PER_FLOOR||toR<1||toR>ROOMS_PER_FLOOR)   // It Validates the current and target room numbers
        return false;
    // Checking connections on the same floor
    if(fromF==toF){
        if(toR==fromR+1)
            outConnType=horizontalConn[fromF-1][fromR-1];
        else if(toR==fromR-1)
            outConnType=horizontalConn[fromF-1][toR-1];
        else
            return false;
        if(outConnType==CONN_DOOR||outConnType==CONN_WINDOW||outConnType==CONN_LOCKED_DOOR||outConnType==CONN_LIFT1)
            return true;
        return false;
    }
    // Checking staircase connections
    if(fromR==1 && toR==1){
        // Staircases connect Floors 1 and 2, 2 and 3, and 4 and 5 in both directions
        if((fromF==1&&toF==2)||(fromF==2&&toF==1)||(fromF==2&&toF==3)||(fromF==3&&toF==2)||(fromF==4&&toF==5)||(fromF==5&&toF==4)){
            outConnType=CONN_STAIRCASE;
            return true;
        }
    }
    // Checking Lift 1 connections
    if((fromF==1&&toF==2)||(fromF==2&&toF==1)){
        if(fromR==toR&&(fromR==2 || fromR==3)){
            outConnType=CONN_LIFT1;
            return true;
        }
    }
    // Checking Lift 2 connections
    if(fromR==4&&toR==4){
        if((fromF==2||fromF==4||fromF==5) &&(toF==2||toF==4||toF==5)){
            outConnType=CONN_LIFT2;
            return true;
        }
    }
    return false;
}

// It checks whether the player is allowed to use the given connection
bool canTraverse(int targetFloor,int targetRoom,char connType,const char inventory[MAX_INVENTORY_CAPACITY],int inventoryCount,int emergencyTripsLeft,bool lift2Operational){
    //validation
    if(targetFloor<1||targetFloor>NUM_FLOORS)
        return false;
    if(targetRoom<1||targetRoom>ROOMS_PER_FLOOR)
        return false;
    if(inventoryCount<0||inventoryCount>MAX_INVENTORY_CAPACITY)
        return false;

    if(connType==CONN_DOOR||connType==CONN_WINDOW||connType==CONN_STAIRCASE||connType==CONN_LIFT1){
        return true;// These are the types of connections that do not require any special item
    }

    if(connType==CONN_LOCKED_DOOR){ //if habing master key 
        return hasItem(inventory,inventoryCount,ENT_MASTER_KEY);
    }
    // Checking normal and emergency access for Lift 2
    if(connType==CONN_LIFT2){
        if(lift2Operational==true) //requires lift pass
            return hasItem(inventory,inventoryCount,ENT_LIFT_PASS);
        if(emergencyTripsLeft>0&&hasItem(inventory,inventoryCount,ENT_EMERGENCY_CARD)){
            return true;  // it requires emergency access card and remaining trips
        }
    }
    return false; //if any condition not satisfied movement is not allowed
}
// Movement validation and resource adjustments without structures
