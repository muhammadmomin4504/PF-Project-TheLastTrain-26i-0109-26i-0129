#include "switches.h"
#include "util.h"
#include "physics.h"
using namespace std;

bool canUseLift1(int fromFloor,int toFloor){   // checks if lift can be used or not
    if((fromFloor==1&&toFloor==2)||(fromFloor==2&&toFloor==1))  //lift 1 could only be used between floor 1 and floor 2
        return true;
    else
        return false;
}

bool canUseLift2(int fromFloor,int toFloor,bool lift2Operational,int emergencyTripsLeft){   // checks if lift can be used or not
    if(fromFloor==toFloor)   //lifts cannot be used for same floor
        return false;
    // validation
    if(fromFloor!=2 && fromFloor!=4 && fromFloor!=5)
        return false;
    if(toFloor!=2 && toFloor!=4 && toFloor!=5)
        return false;

    if(lift2Operational==true)//after fuse installation
        return true;
    if(emergencyTripsLeft>0) //checks emergency trips
        return true;
    return false;
}
//weather have master key or not
bool unlockFloor3Door(const char inventory[MAX_INVENTORY_CAPACITY],int inventoryCount){
    return hasItem(inventory,inventoryCount,ENT_MASTER_KEY);
}
//install fuse at control panel and it also activates lift 2
bool installFuseControlPanel(char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,bool objectives[NUM_OBJECTIVES],int& score){
    if(objectives[OBJ_FUSE_INSTALLED]==true)
        return false;   // It Prevents installing the fuse twice
    if(hasItem(inventory,inventoryCount,ENT_FUSE)==false)
        return false;   // checks weather player has required fuse
    if(removeItem(inventory,inventoryCount,ENT_FUSE)==false)
        return false;   // Removes fuse from inventory because it is being installed
    // Activating Lift 2 after installing the fuse
    objectives[OBJ_FUSE_INSTALLED]=true;
    objectives[OBJ_LIFT2_ACTIVE]=true;
    applyScoreDelta(score,SCORE_INSTALL_FUSE); // awarding points after installing fuse
    return true;
}
// it verifies cabinet code after discovering all three clues
bool verifyCabinetCode(const char* enteredCode,const bool objectives[NUM_OBJECTIVES]){
    //ensures player has discovered all clues that are required
    if(objectives[OBJ_CLUE_4]==false)
        return false;
    if(objectives[OBJ_CLUE_2]==false)
        return false;
    if(objectives[OBJ_CLUE_7]==false)
        return false;
    // Checks whether the entered cabinet code is correct
    if(stringEquals(enteredCode,"427"))
        return true;
    return false;
}
// Door lock mechanics, lifts, and cabinet verification without structures
