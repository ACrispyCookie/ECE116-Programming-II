#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "objdb.h"

int openDb(char *filename) {
    int fd = open(filename, O_RDWR|O_CREAT, S_IRUSR|S_IWUSR);
    if(fd == -1) {
        return -1;
    }

    int signature = 0;
    int bytesRead = readSafe(fd, &signature, SIGNATURE_SIZE);
    if(bytesRead == 0) {
        signature = SIGNATURE;
        if(writeSafe(fd, &signature, SIGNATURE_SIZE) == -1) {
            return -1;
        }
        return fd;
    }
    if(signature != SIGNATURE) {
        return -2;
    }

    return fd;
}

int closeDb(int fd) {
    return close(fd);
}

int searchObjects(int fd, char *search, char **results) {
    if(strcmp(search, "*") == 0) {
        return getAllObjects(fd, results);
    } else {
        return searchObject(fd, search, results);
    }
}

int searchObject(int fd, char *search, char **results) {
    if(lseek(fd, SIGNATURE_SIZE, SEEK_SET) == -1)
        return -1;

    int objectsFound = 0;
    int totalObjects = getTotalObjects(fd);
    for(int i = 0; i < totalObjects; i++) {
        ObjectMetadata metadata;
        if(readNextObjectMeta(fd, &metadata, 1) == -1) 
            return -1;
        
        if(strstr(metadata.objectName, search) != NULL) {
            results[objectsFound] = (char *) malloc(MAX_NAME_SIZE + 1 * sizeof(char));
            if(results[objectsFound] == NULL)
                return -1;
            strcpy(results[objectsFound], metadata.objectName);
            objectsFound++;
        }
    }
    return objectsFound;
}

int getAllObjects(int fd, char **results) {
    if(lseek(fd, SIGNATURE_SIZE, SEEK_SET) == -1)
        return -1;

    int totalObjects = getTotalObjects(fd);
    for(int i = 0; i < totalObjects; i++) {
        ObjectMetadata metadata;
        if(readNextObjectMeta(fd, &metadata, 1) == -1) 
            return -1;
        
        results[i] = (char *) malloc(MAX_NAME_SIZE + 1 * sizeof(char));
        if(results[i] == NULL)
            return -1;
        strcpy(results[i], metadata.objectName);
    }
    return totalObjects;
}

int findObject(int fd, char *toFind) {
    if(lseek(fd, SIGNATURE_SIZE, SEEK_SET) == -1)
        return -1;

    int totalObjects = getTotalObjects(fd);
    for(int i = 0; i < totalObjects; i++) {
        ObjectMetadata metadata;
        if(readNextObjectMeta(fd, &metadata, 1) == -1)
            return -1;
        
        if(strcmp(toFind, metadata.objectName) == 0) {
            if(lseek(fd, -(OBJECT_NAME_SIZE + metadata.nameSize + DATA_SIZE + metadata.dataSize), SEEK_CUR) == -1)
                return -1;
            return 0;
        }
    }

    return 1;
}

int importObject(int fdToWrite, char *filename, char *objectName) {
    int objectIndex = findObject(fdToWrite, objectName);
    if(objectIndex == -1) {
        return -1;
    } else if(objectIndex == 0) {
        return 1;
    }

    int fdToRead = open(filename, O_RDONLY);
    if(fdToRead == -1) {
        return -1;
    }
    long int fileSize = getTotalBytes(fdToRead);
    if(fileSize == -1) {
        return -1;
    }
    if(lseek(fdToRead, 0, SEEK_SET) == -1) {
        return -1;
    }

    ObjectMetadata metadata;
    strcpy(metadata.objectName, objectName);
    metadata.nameSize = strlen(objectName);
    metadata.dataSize = fileSize;
    if(saveNewMetadata(fdToWrite, metadata) == -1)
        return -1;
    if(copyBytes(fdToRead, fdToWrite, fileSize) == -1)
        return -1;

    close(fdToRead);
    return 0;
}

int exportObject(int fdToRead, char *objectName, char *filename) {
    int objectIndex = findObject(fdToRead, objectName);
    if(objectIndex == -1) {
        return -1;
    } else if(objectIndex == 1) {
        return 1;
    }

    int fdToWrite = open(filename, O_RDWR|O_EXCL|O_CREAT, S_IRWXU);
    if(fdToWrite == -1)
        return -1;

    ObjectMetadata metadata;
    if(readNextObjectMeta(fdToRead, &metadata, 0) == -1)
        return -1;

    if(copyBytes(fdToRead, fdToWrite, metadata.dataSize) == -1)
        return -1;

    close(fdToWrite);
    return 0;
}

int removeObject(int fd, char *objectName) {
    int objectIndex = findObject(fd, objectName);
    if(objectIndex == -1) {
        return -1;
    } else if(objectIndex == 1) {
        return 1;
    }

    ObjectMetadata metadata;
    if(readNextObjectMeta(fd, &metadata, 1) == -1)
        return -1;
    
    int bytesToRemove = OBJECT_NAME_SIZE + metadata.nameSize + DATA_SIZE + metadata.dataSize;
    if(shiftBytesLeft(fd, lseek(fd, 0, SEEK_CUR), bytesToRemove) == -1)
        return -1;
    if(ftruncate(fd, getTotalBytes(fd) - bytesToRemove) == -1) 
        return -1;

    return 0;
}

int readNextObjectMeta(int fd, ObjectMetadata *metadata, int skipData) {
    ObjectMetadata dummy;
    if(metadata == NULL) {
        metadata = &dummy;
    }
    if(readSafe(fd, &(metadata->nameSize), OBJECT_NAME_SIZE) == -1)
        return -1;
    if(readSafe(fd, metadata->objectName, metadata->nameSize) == -1)
        return -1;
    metadata->objectName[metadata->nameSize] = '\0';
    if(readSafe(fd, &(metadata->dataSize), DATA_SIZE) == -1)
        return -1;
    if(skipData) {
        if(lseek(fd, metadata->dataSize, SEEK_CUR) == -1)
            return -1;
        return OBJECT_NAME_SIZE + metadata->nameSize + DATA_SIZE + metadata->dataSize;
    }
    return OBJECT_NAME_SIZE + metadata->nameSize + DATA_SIZE;
}

int getTotalObjects(int fd) {
    int totalObjects = 0;
    int startPos = lseek(fd, 0, SEEK_CUR);
    if(startPos == -1) 
        return -1;
    int currentBytes = 0;
    int totalBytes = getTotalBytes(fd);
    if(totalBytes == -1)
        return -1;
    if((currentBytes = lseek(fd, SIGNATURE_SIZE, SEEK_SET)) == -1)
        return -1;
    
    while(currentBytes < totalBytes) {
        int skippedBytes = readNextObjectMeta(fd, NULL, 1);
        if(skippedBytes == -1)
            return -1;
        currentBytes += skippedBytes;
        totalObjects++;
    }

    if(lseek(fd, startPos, SEEK_SET) == -1) 
        return -1;
    return totalObjects;
}

int readSafe(int fd, void *buf, size_t count) {
    int bytesRead = 0;
    while(bytesRead != count) {
        int bytes = read(fd, buf + bytesRead, count - bytesRead);
        if(bytes == -1) {
            return -1;
        }
        if(bytes == 0) {
            break;
        }
        bytesRead += bytes;
    }
    return bytesRead;
}

int writeSafe(int fd, void *buf, size_t count) {
    int bytesWritten = 0;
    while(bytesWritten != count) {
        int bytes = write(fd, buf + bytesWritten, count - bytesWritten);
        if(bytes == -1) {
            return -1;
        }
        if(bytes == 0) {
            break;
        }
        bytesWritten += bytes;
    }
    return bytesWritten;
}

int saveNewMetadata(int fd, ObjectMetadata metadata) {
    if(lseek(fd, 0, SEEK_END) == -1) 
        return -1;
    if(writeSafe(fd, &metadata.nameSize, OBJECT_NAME_SIZE) == -1) 
        return -1;
    if(writeSafe(fd, metadata.objectName, metadata.nameSize) == -1)
        return -1;
    if(writeSafe(fd, &metadata.dataSize, DATA_SIZE) == -1)
        return -1;
    return 0;
}

int copyBytes(int fdToRead, int fdToWrite, int count) {
    int bytesWritten;
    do {
        char buf[BUFFER_SIZE];
        int bytesRead = readSafe(fdToRead, buf, count > BUFFER_SIZE ? BUFFER_SIZE : count);
        if(bytesRead == -1)
            return -1;

        bytesWritten = writeSafe(fdToWrite, buf, bytesRead);
        if(bytesWritten == -1)
            return -1;
        count -= bytesWritten;
    } while(bytesWritten != 0);
    return 0;
}

int getTotalBytes(int fd) {
    int current = lseek(fd, 0, SEEK_CUR);
    if(current == -1)
        return -1;
    
    int totalBytes = lseek(fd, 0, SEEK_END);
    if(totalBytes == -1) 
        return -1;

    if(lseek(fd, current, SEEK_SET) == -1)
        return -1;
    return totalBytes;
}

int shiftBytesLeft(int fd, int from, int bytesToRemove) {
    int totalBytes = getTotalBytes(fd);
    int bytesMoved = 0;

    if(lseek(fd, from, SEEK_SET) == -1) 
        return -1;
    do {
        char buf[BUFFER_SIZE];
        int bytesRead = readSafe(fd, buf, BUFFER_SIZE);
        if(bytesRead == -1)
            return -1;
        if(lseek(fd, -(bytesToRemove + bytesRead), SEEK_CUR) == -1)
            return -1;

        int bytesWritten = writeSafe(fd, buf, bytesRead);
        if(bytesWritten == -1)
            return -1;
        if(lseek(fd, bytesToRemove, SEEK_CUR) == -1) 
            return -1;

        bytesMoved += bytesWritten;
    } while(bytesMoved < totalBytes - from);
    return 0;
}