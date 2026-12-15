#include "Wad.h"

string getDirectoryPath(stack<file*> copy){
    //Using a copy of the stack, rebuild the pathing of the parent directory.
    string path = "";
    while(copy.size()!=0){
        path = copy.top()->getFileName() + "/" + path;
        copy.pop();
    }
    path = path.substr(1);
    return path;
}

int lastIndOf(const string& str, char ch) {
    //Work backwards, find the last character of a type.
    //Made to split given paths.
    for (int i = str.length() - 1; i >= 0; --i) {
        if (str[i] == ch) {
            return i;
        }
    }
    return -1;
}

Wad::Wad(const string &path) {
    //Build the resistance's WAD File Tree!
    //The Lizard govenment won't find it!

    //Save
    pathName = path;

    wadFile = open(path.c_str(), O_RDONLY);
    
    //Get magic, as well as descriptor count and offset
    int descriptorNumber;
    int descriptorOffset;

    read(wadFile, magic, 4);
    read(wadFile, &descriptorNumber, 4);
    read(wadFile, &descriptorOffset, 4);
    descOffset = descriptorOffset;
    descCount = descriptorNumber;

    //Make a stack for tree distribution.
    stack<file*> dirStack = stack<file*>();
    
    //Make the root directory.
    file* rootFile = new file("/", "", 1, -1);
    fileMap["/"] = rootFile;
    fileList.push_back("/_START");
    dirStack.push(rootFile);

    /*
    File Map is used to hold the path as well as the corresponding file.
    Dirstack is for ensuring correct building during this constructor.
    fileList is used to help preserve ordering, since Maps do not.
    */

    
    for (int i = 0; i < descriptorNumber; i++) {
        
        // Find offset for file. Initial offset + 16 bytes per file descriptor
        lseek(wadFile, descriptorOffset + i * 16, SEEK_SET);

        //Data we need to collect to construct file object.
        int fileOffset;
        int fileSize;
        char fileName[8];
        int count = -1;
        int directory = 0;
        bool end = false;

        //"Read em and weep," since they get the descriptor information of each file.
        read(wadFile, &fileOffset, 4);
        read(wadFile, &fileSize, 4);
        read(wadFile, fileName, 8);


        //Create the correct names
        string fileNameStr(fileName, 8);

        string shortPath = fileName;
        
        string tempDirectory = getDirectoryPath(dirStack);
        
        fileNameStr = tempDirectory + shortPath;
        
        fileList.push_back(shortPath);
        


        //Check to see if it's special.
        if(shortPath[0] == 'E' && shortPath[2] == 'M' && shortPath[1] >= '0' && shortPath[1] <= '9' && shortPath[3] >= '0' && shortPath[3] <= '9') {
            //Map marker!
            count = 10;
            directory = 2;
        }
        if(shortPath.find("_START") != string::npos){
            //Namespace Marker Start
            int location = shortPath.find("_START");
            shortPath = shortPath.substr(0, location);
            directory = 1;
        } 
        if(shortPath.find("_END") != string::npos){
            // Namespace Marker END.
            int location = shortPath.find("_END");
            shortPath = shortPath.substr(0, location);
            directory = -1;
        }

        
        /*
        Key:
        directory = 0: file
        directory = 1: start marker
        directory = 2: map marker
        directory = -1: end marker
        */

        
        file* newFile = new file(shortPath, tempDirectory, directory, i, fileOffset, fileSize, count);
        fileMap[fileNameStr] = newFile;
        

        if(directory > 0){
            //Add to previous Directory (Tree)
            dirStack.top()->addChild(newFile);
            
            //Now the new top we will be adding to.
            dirStack.push(newFile);

        } else if (directory == 0 && dirStack.top()->getDirC() == 1){
            //Marker ran out of children it can hold
            dirStack.top()->addChild(newFile);
            dirStack.pop();

        } else if(directory == 0){
            //Not a marker, so we don't need to worry.
            dirStack.top()->addChild(newFile);

        } else if(directory == -1){
            while (dirStack.size() > 2 && (dirStack.top()->getFileName() != shortPath || dirStack.top()->isDir() != 1)) {
                // Pop all E#M# in the way
                dirStack.pop();
            }

            //Pop corresponding Start.
            dirStack.pop();
            
            dirStack.top()->addChild(newFile);
        }

    }

    //For future organizational purposes, add a backside to the root.
    file* rootFileEnd = new file("/", "", -1, -1);
    fileMap["/_END"] = rootFileEnd;
    fileList.push_back("/_END");

    close(wadFile);
}

Wad* Wad::loadWad(const string &path) {
    // Does nothing except call new Wad.

    return new Wad(path);
}

string Wad::getMagic() {
    // Implementation for getting magic
    /*Returns the magic for this WAD data.*/

    return string(magic, 4);
}

bool Wad::isContent(const string &path) {
    // Implementation for checking if path represents content
    /*Returns true if path represents content (data), and false otherwise.*/
    string testPath = path;
    if(path.back() == '/'){
        // if the back is a /, that's not a file.
        return false;
    }
    
    if(fileMap.find(testPath) != fileMap.end()) {
        // Path exists in the map, and then we check according to the key
        return fileMap[testPath]->isDir() == 0;
    }

    return false;
}
bool Wad::isDirectory(const string &path) {
    // Implementation for checking if path represents a directory
    /*Returns true if path represents a directory, and false otherwise.*/
    
    string testPath = path;
    if(path.back() == '/'){
        // Remove trailing slash for directory check
        testPath = path.substr(0, path.length() - 1);
        if(testPath.empty()) {
            return true; //Root edgecase.
        }
    }
    
    string temp = testPath.substr(lastIndOf(testPath, '/') + 1);
    
    if(temp.size() < 3){
        /*
        Since we know namespace markers are at most 2 characters
        If we have more than 3 characters after the last slash,
        we know it is not a map marker. Thus, we only
        add the _START to a directoy marker here
        */
        testPath += "_START";
    }

    if(fileMap.find(testPath) != fileMap.end()) {
        // Path exists in the map
        return fileMap[testPath]->isDir() > 0;
    }

    return false;
}


int Wad::getSize(const string &path) {
    // Implementation for getting size of content
    /*If path represents content, returns the number of bytes in its data; otherwise, returns -1.*/
    
    if (isContent(path)) {
        return fileMap[path]->getSize();
    }

    return -1;
}
int Wad::getContents(const string &path, char *buffer, int length, int offset) {
    // Implementation for getting content
    /*If path represents content, copies as many bytes as are available, up to length,
    of content's data into the preexisting buffer. If offset is provided, data should
    be copied starting from that byte in the content. Returns number of bytes copied
    into buffer, or -1 if path does not represent content (e.g., if it represents a
    directory).*/

    if(!isContent(path)) {
        //No exist
        return -1;
    }

    wadFile = open(pathName.c_str(), O_RDWR);

    file* contentFile = fileMap[path];

    int contentSize = contentFile->getSize();

    if(offset >= contentSize) {
        //Beyond scope
        return 0;
    }

    //Move to spot
    lseek(wadFile, contentFile->getOffset() + offset, SEEK_SET);


    //Make sure no overshooting
    int bytesToRead = min(length, contentSize - offset);

    //Read
    read(wadFile, buffer, bytesToRead);

    close(wadFile);

    return bytesToRead;

}
int Wad::getDirectory(const string &path, vector<string> *directory) {
    // Implementation for getting directory
    /*If path represents a directory, places entries for immediately contained elements
    into directory. The elements should be placed in the vector in the same order as
    they are found in the WAD file. Returns the number of elements in the directory, or
    -1 if path does not represent a directory (e.g., if it represents content).*/
    
    if(!isDirectory(path)) {
        return -1;
    }

    string testPath = path;
    if(path.back() == '/' && path.size()>1){
        // Remove trailing slash for directory check.
        // Again beware the root.
        testPath = path.substr(0, path.length() - 1);
        
    }

    if(testPath.size() > 1){
        string tempPath = testPath.substr(lastIndOf(testPath, '/') + 1);
        if(tempPath.size() < 3){
            //Check for directory
            testPath += "_START";
        }
    }

    // Gets the given file's children.
    vector<file *> temp = fileMap[testPath]->getChildren();
    string childName;
    for (file *child : temp) {
        //Add them.
        childName = child -> getFileName();
        
        if(child->isDir() == -1){
            // Namespace Marker END. Avoid double counting.
            continue;
        }

        directory->push_back(childName);
    }

    return directory->size();

}

void Wad::createDirectory(const string &path){
    // Implementation for creating a directory
    /*path includes the name of the new directory to be created. If given a valid path, creates a new directory using
    namespace markers at path. The two new namespace markers will be added just before the “_END” marker
    of its parent directory. New directories cannot be created inside map markers.*/

    string shortPath = path;
    if(path.back() == '/'){
        // U know the drill.
        shortPath = path.substr(0, path.length() - 1);
    }

    string pathOriginal = shortPath;
    

    

    shortPath = shortPath.substr(0 , lastIndOf(shortPath, '/'));
    if(shortPath == ""){
        shortPath = "/";
    } else {
        shortPath+="_START";
    }
    //From here, parent completed.


    if(fileMap.find(pathOriginal) != fileMap.end()) {
        // Path already exists
        return;
    }

    //Prep name.
    string name = pathOriginal.substr(pathOriginal.find_last_of('/') + 1);
    
    //Check to ensure size is correct.
    if(name.size()>2){
        return;
    }
    
    // Parent directory exists and is a directory
    if(!isDirectory(shortPath) || isContent(shortPath)) {
        return;
    }
    file* parentDir = fileMap[shortPath];
    

    //
    int offset = parentDir->getOrd() + 1;
    while (fileList[offset] != parentDir->getFileName() + "_END") {
        // Find the offset of the parent directory's _END marker in the fileList
        // So we know where reads/writes begin.
        // Make sure to start from the parent directory, in case of other directories with the same name but different pathing.
        
        offset++;
    }
    int opposite = fileList.size() - 1 - offset;
    offset--;

    //Make room.
    char buffer[opposite*16];


    //Make files and add them for access in current instance.
    string start = "_START";
    string end = "_END";

    file* startFile = new file(name, shortPath, 1, offset);
    file* endFile = new file(name, shortPath, -1, offset);

    parentDir->addChild(startFile);
    parentDir->addChild(endFile);

    fileMap[pathOriginal + start] = startFile;
    fileMap[pathOriginal + end] = endFile;

    fileList.insert(fileList.begin() + offset + 1, {name + start, name + end});



    //Writing begins.
    wadFile = open(pathName.c_str(), O_RDWR);

    //Find point to read from.
    lseek(wadFile, descOffset + offset * 16, SEEK_SET);

    //Save original contents. Shifted Later.
    read(wadFile, buffer, opposite*16);
        
    //Location the file will be inserted into.
    lseek(wadFile, descOffset + offset * 16, SEEK_SET);
        
    char startBuffer[16] = {0};
    // Start marker to char buffer
    string tempStart = name + start;
    memcpy(startBuffer+8, tempStart.c_str(), 8);

    char endBuffer[16] = {0};
    // End marker to char buffer
    string tempEnd = name + end;
    memcpy(endBuffer+8, tempEnd.c_str(), 8);

    //Write them.
    write(wadFile, startBuffer, 16);
    write(wadFile, endBuffer, 16);

    //Write original.
    write(wadFile, buffer, opposite*16);

    //Increment the count at the start.
    descCount += 2;
    lseek(wadFile, 4, SEEK_SET);
    write(wadFile, &descCount, 4);




    close(wadFile);

};


void Wad::createFile(const string &path){
    // Implementation for creating a file
    /*path includes the name of the new file to be created. If given a valid path, creates an empty file at path, with
    an offset and length of 0. The file will be added to the descriptor list just before the “_END” marker of its
    parent directory. New files cannot be created inside map markers.*/

    string pathOriginal = path;
    string shortPath = pathOriginal.substr(0, lastIndOf(pathOriginal, '/'));
    if(shortPath == ""){
        shortPath = "/";
    } else {
        shortPath += "_START";
    }
    string name = pathOriginal.substr(lastIndOf(pathOriginal, '/') + 1);

    //Checks to make sure valid
    if(name.size()>8){
        return;
    }
    if(name[0] == 'E' && name[2] == 'M' && name[1] >= '0' && name[1] <= '9' && name[3] >= '0' && name[3] <= '9') {
        return;
    }
    if(name.find("_START") != string::npos){
        return;
    }
    if (name.find("_END") != string::npos){
        return;
    }

    
    //If it exists, no.
    if(fileMap.find(pathOriginal) != fileMap.end()) {
        return;
    }    


    //Parent setup
    if(!isDirectory(shortPath) || isContent(shortPath)) {
        return;
    }
    file* parentDir = fileMap[shortPath];

    //Much of this is the same as in createDirectory.
    int offset = parentDir->getOrd() + 1;
    while (fileList[offset] != parentDir->getFileName() + "_END") {
        offset++;
    }
    int opposite = fileList.size() - 1 - offset;
    offset--;


    //Prep Buffer for shift
    char buffer[opposite*16];

    file* File = new file(name, shortPath, 0, offset);
    
    parentDir->addChild(File);

    fileMap[pathOriginal] = File;

    fileList.insert(fileList.begin() + offset + 1, name);

    wadFile = open(pathName.c_str(), O_RDWR);

    //Readpoint.
    lseek(wadFile, descOffset + offset * 16, SEEK_SET);
    read(wadFile, buffer, opposite*16);

    //File insert.
    lseek(wadFile, descOffset + offset * 16, SEEK_SET);

    char fileBuffer[16] = {0};
    memcpy(fileBuffer+8, name.c_str(), 8);

    
    write(wadFile, fileBuffer, 16);
    write(wadFile, buffer, offset*16);

    descCount += 1;
    lseek(wadFile, 4, SEEK_SET);
    write(wadFile, &descCount, 4);


    close(wadFile);

};



int Wad::writeToFile(const string &path, const char *buffer, int length, int offset){
    // Implementation for writing to a file
    /*If given a valid path to an empty file, augments file size and generates a lump offset, then writes length
    number of bytes from the buffer into the file’s lump data. If offset is provided, data should be written
    starting from that byte in the lump content. Returns number of bytes copied from buffer, or -1 if path does
    not represent content (e.g., if it represents a directory).*/

    if(!isContent(path)) {
        return -1;
    }

    string shortPath = path.substr(0, lastIndOf(path, '/'));
    string name = path.substr(path.find_last_of('/') + 1);
    
    
    

    file* contentFile = fileMap[path];
    if(contentFile->getSize() != 0) {
        // File already has content
        return 0;
    }

    wadFile = open(pathName.c_str(), O_RDWR);

    int l = length;
    if(l > strlen(buffer)){
        //No overshoot.
        l = strlen(buffer);
    }


    for (int i = 0; i < descCount; i++){
        //For each file *after* the new one, we must increment their offset by length, so we don't lose them.
        int tempSizeBuffer;

        lseek(wadFile, descOffset + i*16, SEEK_SET);
        read(wadFile, &tempSizeBuffer, 4);
            
        if (tempSizeBuffer > offset){
            lseek(wadFile, descOffset + i*16, SEEK_SET);
            tempSizeBuffer += l;
            write(wadFile, &tempSizeBuffer, 4);
        }
    }


    //Make the same change to the map (order doesn't matter, just offset stored.)
    for(auto pair : fileMap){
        file* temp = pair.second;
        if(temp->getOffset() > offset){
            temp->addOff(l);
        }
    }


    int newOff = 12 + offset; //Account for header.
    size_t rest = descOffset+descCount*16-newOff; //Account for how much else must be moved.

    //Change curr file.
    contentFile->addOff(newOff);
    contentFile->addLen(l);

    //Get order position.
    int pos = contentFile->getOrd();

    //Change curr file Descriptor.
    lseek(wadFile, descOffset + pos*16, SEEK_SET);
    write(wadFile, &newOff, 4);
    write(wadFile, &l, 4);


    // Change offset.
    descOffset=descOffset+l;
    lseek(wadFile, 8, SEEK_SET);
    write(wadFile, &descOffset, 4);

    // https://www.youtube.com/watch?v=Iyn-0af_hlI
    //Grab everything past offset.
    char ultBuffer[rest];
    lseek(wadFile, newOff, SEEK_SET);
    read(wadFile, ultBuffer, rest);

    //Then write the buffer, as well as everything else.
    lseek(wadFile, newOff, SEEK_SET);
    write(wadFile, buffer, l);
    write(wadFile, ultBuffer, rest);

    close(wadFile);

    return l;

}
