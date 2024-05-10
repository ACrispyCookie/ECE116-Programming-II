#include <stdio.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#define BUFFER_SIZE 64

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

int max(int a, int b) {
    return a > b ? a : b;
}

int min(int a, int b) {
    return a < b ? a : b;
}

int main(int argc, char *argv[]) {
    int expectedOutFd = open(argv[1], O_RDONLY);
    int maxPoints = atoi(argv[2]);
    
    int totalExpectedBytes = lseek(expectedOutFd, 0, SEEK_END);
    int totalBytes = 0;
    int matchingBytes = 0;
    lseek(expectedOutFd, 0, SEEK_SET);

    while(1) {
        char expectedBuf[BUFFER_SIZE];
        char programBuf[BUFFER_SIZE];

        int expectedBytesRead = readSafe(expectedOutFd, &expectedBuf, BUFFER_SIZE);
        if(expectedBytesRead == -1) {
            return -1;
        }

        int bytesRead = readSafe(STDIN_FILENO, &programBuf, BUFFER_SIZE);
        if(bytesRead == -1) {
            return -1;
        } else if(bytesRead == 0) 
            break;
        totalBytes += bytesRead;

        for(int i = 0; i < min(bytesRead, expectedBytesRead); i++) {
            if(expectedBuf[i] == programBuf[i])
                matchingBytes++;
        }
    }

    if(totalBytes == 0 && totalExpectedBytes == 0) {
        return maxPoints;
    } else {
        return matchingBytes * maxPoints / max(totalBytes, totalExpectedBytes);
    }
}