#define FUSE_USE_VERSION 26

#include <fuse.h>
#include <stdio.h>
#include <unistd.h>
#include <cstdlib>
#include <sys/types.h>
#include <time.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>

#include "Wad.h"

using namespace std;
/*

 sudo apt install libfuse-dev fuse 
 sudo chmod 666 /dev/fuse
 g++ -D_FILE_OFFSET_BITS=64 -DFUSE_USE_VERSION=26 myproggy.cpp -o myproggy -lfuse

get_attr, mknod, mkdir, read, write, and readdir
*/



static int getattr_callback(const char *path, struct stat *stbuf) {
    Wad* wad = (Wad*)fuse_get_context()->private_data;
  
    memset(stbuf, 0, sizeof(struct stat));

    if (wad->isDirectory(path)) {
        stbuf->st_mode = S_IFDIR | 0755;
        stbuf->st_nlink = 2;
        return 0;
    } else if (wad->isContent(path)) {
        stbuf->st_mode = S_IFREG | 0777;
        stbuf->st_nlink = 1;
        stbuf->st_size = wad->getSize(path);
        return 0;
    }

    return -ENOENT;
}

static int read_callback(const char *path, char *buf, size_t size, off_t offset, struct fuse_file_info *fi) {
    
    Wad* wad = (Wad*)fuse_get_context()->private_data;

    return wad->getContents(path, buf, size, offset);
}

static int readdir_callback(const char *path, void *buf, fuse_fill_dir_t filler, off_t offset, struct fuse_file_info *fi) {
    //(void) offset;
    //(void) fi;

    Wad* wad = (Wad*)fuse_get_context()->private_data;

    if(!wad->isDirectory(path)){ 
        //Make sure real
        return -ENOENT;
    }

    filler(buf, ".", NULL, 0);
    filler(buf, "..", NULL, 0);

    vector<string> children;
    wad->getDirectory(path, &children);

    for(string temp : children){
        filler(buf, temp.c_str(), NULL, 0);
    }

    return 0;
}

static int open_callback(const char *path, struct fuse_file_info *fi) {
    Wad* wad = (Wad*)fuse_get_context()->private_data;

    if (!wad->isContent(path))
        return -ENOENT;

    return 0;
}



static int mknod_callback(const char *path, mode_t mode, dev_t dev) {
    Wad* wad = (Wad*)fuse_get_context()->private_data;

    wad->createFile(path);

    if (!wad->isContent(path))
        return -EPERM;

    return 0;
}

static int mkdir_callback(const char *path, mode_t mode) {
    Wad* wad = (Wad*)fuse_get_context()->private_data;

    wad->createDirectory(path);

    if (!wad->isDirectory(path))
        return -EPERM;

    return 0;
}



static int write_callback(const char *path, const char *buffer, size_t size, off_t offset, struct fuse_file_info *fi) {

    Wad* wad = (Wad*)fuse_get_context()->private_data;

    return wad->writeToFile(path, buffer, size, offset);
}




static struct fuse_operations operations = {
    
};


int main(int argc, char* argv[]){
    if(argc<3){
        cout << "Not enough args" << endl;
        exit(EXIT_SUCCESS);
    }

    string wadPath = argv[argc-2];

    if(wadPath.at(0) != '/'){
        wadPath = string(get_current_dir_name()) + "/" + wadPath;
    }

    Wad* myWad = Wad::loadWad(wadPath);

    argv[argc - 2] = argv[argc - 1];
    argc --;

    operations.getattr = getattr_callback;
    operations.read = read_callback;
    operations.readdir = readdir_callback;
    operations.open = open_callback;
    operations.mkdir = mkdir_callback;
    operations.mknod = mknod_callback;
    operations.write = write_callback;
    
    return fuse_main(argc, argv, &operations, myWad);
}

