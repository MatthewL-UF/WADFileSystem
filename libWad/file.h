#include <string>
#include <vector>
#include <algorithm>

using namespace std;


class file {
    string fileName;
    string path;
    vector<file*> children;
    int offset;
    int size;
    int directoryCount;
    int type;
    int order;

    public:
        
        

        file(string n, string origin, int t, int ord, int o = 0, int s = 0, int dirCount = -1){
            fileName = n;
            path = origin; // Parent.
            type = t;
            offset = o;
            size = s;
            order = ord;
            directoryCount = dirCount; //For counting for E#M#.
        };

        int getOrd(){
            return order;
        }

        int getDirC(){
            return directoryCount;
        };

        int isDir(){
            return type;
        };

        string getPath(){
            return path;
        };

        void addOff(int inc){
            offset += inc;
        }

        void addLen(int len){
            size+=len;
        }

        vector<file*> getChildren(){
            return children;
        };

        int getOffset(){
            return offset;
        };

        int getSize(){
            return size;
        };

        void addChild(file* child){
            if(directoryCount > 0){
                directoryCount--;
            } 
            children.push_back(child);
            
        };

        

        string getFileName(){
            return fileName;
        };
        
};

