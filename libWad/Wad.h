#include <string>
#include <vector>
#include <stack>
#include <map>
#include <fstream>
#include <unistd.h>
#include <fcntl.h>
#include <iostream>
#include <cstring>

#include "file.h"

using namespace std;

#ifndef WAD_H
#define WAD_H

class Wad {

        char magic[4];
        string pathName;
        map<string, file*> fileMap; //Key gives file directly
        vector<string> fileList; //List of all files in order of descriptor list. Used for writing to file.
        int wadFile;
	int descOffset;
        int descCount;

        Wad(const string &path);

    public:
        static Wad* loadWad(const string &path);
        /*Object allocator; dynamically creates a Wad object and loads the WAD file data from path into memory. The
        caller is responsible for deallocating the memory using the delete keyword.*/
        string getMagic();
        /*Returns the magic for this WAD data.*/
        bool isContent(const string &path);
        /*Returns true if path represents content (data), and false otherwise.*/
        bool isDirectory(const string &path);
        /*Returns true if path represents a directory, and false otherwise.*/
        int getSize(const string &path);
        /*If path represents content, returns the number of bytes in its data; otherwise, returns -1.*/
        int getContents(const string &path, char *buffer, int length, int offset = 0);
        /*If path represents content, copies as many bytes as are available, up to length, of content's data into the preexisting buffer. If offset is provided, data should be copied starting from that byte in the content. Returns
        number of bytes copied into buffer, or -1 if path does not represent content (e.g., if it represents a directory).*/
        int getDirectory(const string &path, vector<string> *directory);
        /*If path represents a directory, places entries for immediately contained elements into directory. The
        elements should be placed in the vector in the same order as they are found in the WAD file. Returns the
        number of elements in the directory, or -1 if path does not represent a directory (e.g., if it represents content).*/
        void createDirectory(const string &path);
        /*path includes the name of the new directory to be created. If given a valid path, creates a new directory using
        namespace markers at path. The two new namespace markers will be added just before the “_END” marker
        of its parent directory. New directories cannot be created inside map markers.*/
        void createFile(const string &path);
        /*path includes the name of the new file to be created. If given a valid path, creates an empty file at path, with
        an offset and length of 0. The file will be added to the descriptor list just before the “_END” marker of its
        parent directory. New files cannot be created inside map markers.*/
        int writeToFile(const string &path, const char *buffer, int length, int offset = 0);
        /*If given a valid path to an empty file, augments file size and generates a lump offset, then writes length
        number of bytes from the buffer into the file’s lump data. If offset is provided, data should be written
        starting from that byte in the lump content. Returns number of bytes copied from buffer, or -1 if path does
        not represent content (e.g., if it represents a directory).*/
        
};

#endif
