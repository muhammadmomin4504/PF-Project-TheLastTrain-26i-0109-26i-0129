#include "util.h"
#include <iostream>
using namespace std;

int clampInt(int val,int minVal,int maxVal){ 
    if(val<minVal)
        return minVal;
    if(val>maxVal)
        return maxVal;
    else
        return val;
}

void trimWhitespace(char* str){
    int length=0;
    while(str[length]!='\0'){ //this while is used to measure length of str 
        length++;
    }
    int start=0;
    int end=length-1;
    while(start<length && (str[start]==' ' || str[start]=='\t' || str[start]=='\n' || str[start]=='\r')){ //this loop counts white spaces in str from right side
        start++;
    }
    while(end>=start && (str[end]==' ' || str[end]=='\t' || str[end]=='\n' || str[end]=='\r')){ ////this loop counts white spaces in str from left side
        end--;
    }
    int j=0;
    for(int i=start;i<=end;i++){ // this loop is used to remove white spaces 
        str[j]=str[i];  // it basically shifts remaining characters to the start
        j++;
    }
    str[j]='\0';
}

bool stringEquals(const char* a,const char* b){
    int i=0;
    while(a[i]!='\0' && b[i]!='\0'){ 
        if(a[i]!=b[i]){
            return false;    //it checks weather both arrays are equal or not. if any index value is unequal then it will return false value
        }
        i++;
    }
    if(a[i]==b[i])
        return true;
    else
        return false;
}

void printHeader(const char* title){ // this function prints the header of the game
    cout<<"========================================"<<endl;
    cout<<title<<endl;
    cout<<"========================================"<<endl;
}

void clearScreen(){
    for(int i=0;i<30;i++){ // It prints 30 blank lines to clear the view so it looks like screen is cleared 
        cout<<endl;
    }
}
// Primitive helper utilities, clamping, and screen control
