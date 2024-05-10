#include <stdio.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <signal.h>

/*  The function is only run on a child of the main
    process. It redirects the stderr output to a file
    and runs the compiler on the given "sourceName"

    Returns -1 on error.
    Doesn't return on success.
*/
int createExecutable(char *sourceName);

/*  Reads the file that contains the errors of the
    compiler, counts the warnings and calculates the
    total score for compilation.

    Returns the score for the compilation on success.
    Returns -1 on error. 
*/
int checkCompilation(char *sourceName);

/*  The function is only run on a child of the main
    process. It redirects the standard output to the
    write end of a pipe and its standard input to the file
    named "inputName" and runs the compiled program.

    Returns -1 on error.
    Doesn't return on success.
*/ 
int runExecutable(char *sourceName, char *inputName, int pipeFd[2]);

/*  The function is only run on a child of the main
    process. It redirects its standard input to the 
    read end of a pipe and runs the p4diff program 
    to check which calculates the output difference
    and returns the output score on exit.

    Returns -1 on error.
    Doesn't return on success. 
*/
int runOutputChecker(char *expectedOutName, int pipeFd[2]);

//Prints the final scores.
void printFinalScores(int scores[4]);

/*  Creates an array of strings that contains
    the arguments that are in the file named "argsName"

    Returns the array of the strings on success.
    Returns NULL on error.
*/
char **parseArgs(char* progName, char *argsName);

/*  Creates a new string for a file name
    with the given "extension"

    Returns the string on success.
    Returns NULL on error.
*/
char *getFileName(char *sourceName, char *extension);

/*  Reads the file "fd" and stores it as 
    a string.

    Returns the string on success.
    Returns NULL on error.
*/
char *readFile(int fd);

/*  Returns the size of the file "fd" on success
    Returns -1 on error
*/
int getFileSize(int fd);

/*  Reads "count" bytes from the file "fd" and
    saves it in the buffer "buf". It is guaranteed
    to read "count" bytes or less if it reaches the 
    end of file.

    Returns the total bytes read.
    Returns -1 if an error occured.
*/
int readSafe(int fd, void *buf, size_t count);

/*  Sets a non-reapting alarm that fires in "seconds" seconds.

    Returns 0 on success.
    Returns -1 on error.
*/
int setTimer(int seconds);

//Returns the maximum between to integers
int max(int a, int b);
void sigAlrmHandler(int sig);

int main(int argc, char *argv[]) {
    int pids[3];
    int processErrors[3];
    int scores[4] = {0};
    int pipeFd[2];
    char *sourceName = argv[1];
    char *testDirName = argv[2];

    if(argc != 4) {
        fprintf(stderr, "Invalid argument count.\n");
        return 1;
    }
    
    //Compiles the source code
    pids[0] = fork();
    if(pids[0] == -1) {
        perror("Fork failed");
        return 1;
    } else if(!pids[0]) {
        int returnCode = createExecutable(sourceName);
        if(returnCode == -1) {
            perror("Creating executable failed");
            return 1;
        }
    }
    if(waitpid(pids[0], &processErrors[0], 0) == -1) {
        perror("Waiting for P1 failed");
        return 1;
    }
    if(WIFEXITED(processErrors[0]) && WEXITSTATUS(processErrors[0]) == 1) {
        scores[0] = -100;
        printFinalScores(scores);
        return 0;
    }
    if((scores[0] = checkCompilation(sourceName)) == -1) {
        perror("Error checking compilation errors");
        return 1;
    }

    //Creates the pipe for P2 and P3
    if(pipe(pipeFd) == -1) {
        perror("Creating pipe failed");
        return 1;
    }

    //Creates P2 that runs the code
    pids[1] = fork();
    if(pids[1] == -1) {
        perror("Fork failed");
        return 1;
    } else if(!pids[1]) {
        int returnCode = runExecutable(sourceName, argv[3], pipeFd);
        if(returnCode == -1) {
            perror("Running executable failed");
            return 1;
        }
    }

    //Creates P3 that tests P2 output against expected output
    pids[2] = fork();
    if(pids[2] == -1) {
        perror("Fork failed");
        return 1;
    } else if(!pids[2]) {
        int returnCode = runOutputChecker(argv[4], pipeFd);
        if(returnCode == -1) {
            perror("Running p4diff failed");
            return 1;
        }
    }

    //Close pipe ends for parent process
    if(close(pipeFd[0]) == -1 || close(pipeFd[1]) == -1) {
        perror("Closing pipe ends failed");
        return 1;
    }

    //Set SIGALRM action
    struct sigaction action = {{0}};
    action.sa_handler = sigAlrmHandler;
    if(sigaction(SIGALRM, &action, NULL) == -1) {
        perror("Setting sigaction for SIGALRM failed");
        return 1;
    }

    //Create timer for P2
    if(setTimer(atoi(argv[3])) == -1) {
        perror("Setting timer failed");
        return 1;
    }

    //Wait for P2 and P3 to finish
    if(waitpid(pids[1], &processErrors[1], 0) == -1) {
        if(errno != EINTR) {
            perror("Waiting for P2 failed");
            return 1;
        }

        //Kill P2 and wait again
        if(kill(pids[1], SIGKILL) == -1) {
            perror("Failed to kill P2");
            return 1;
        }
        if(waitpid(pids[1], &processErrors[1], 0) == -1) {
            perror("Waiting for P2 after killing failed");
            return 1;
        }
        scores[1] = -100;
    } else {

        //Cancel the alarm
        if(setTimer(0) == -1) {
            perror("Cancelling timer failed");
            return 1;
        }
    }
    if(waitpid(pids[2], &processErrors[2], 0) == -1) {
        perror("Waiting for P3 failed");
        return 1;
    }

    //Check if P3 failed
    if(WIFSIGNALED(processErrors[2])) {
        perror("P3 failed");
        return 1;
    }
    scores[2] = WEXITSTATUS(processErrors[2]);

    //Check for memory access errors
    if(WIFSIGNALED(processErrors[1]) && 
        (WTERMSIG(processErrors[1]) == SIGSEGV 
            || WTERMSIG(processErrors[1]) == SIGABRT 
            || WTERMSIG(processErrors[1]) == SIGBUS)) {
                scores[3] = -15;
    }

    printFinalScores(scores);
    return 0;
}

int createExecutable(char *sourceName) {
    char *errOutName = getFileName(sourceName, ".err");
    int errOutFd = open(errOutName, O_CREAT|O_WRONLY, S_IRUSR|S_IWUSR);
    if(errOutName == NULL || errOutFd == -1 || dup2(errOutFd, STDERR_FILENO) == -1) {
        free(errOutName); 
        return -1;
    }

    char *progName = getFileName(sourceName, "");
    if(progName == NULL) {
        free(errOutName);
        return -1;
    }
    
    return execl("/usr/bin/gcc", "gcc", "-Wall", sourceName, "-o", progName, NULL);
}

int checkCompilation(char *sourceName) {
    char *errOutName = getFileName(sourceName, ".err");
    int errOutFd = open(errOutName, O_CREAT|O_RDONLY, S_IRUSR|S_IWUSR);
    if(errOutName == NULL || errOutFd == -1) {
        free(errOutName);
        return -1;
    }

    char *fileContents = readFile(errOutFd);
    if(fileContents == NULL || close(errOutFd) == -1) {
        free(errOutName);
        free(fileContents);
        return -1;
    } 
    if(!strcmp(fileContents, "")) {
        free(errOutName);
        free(fileContents);
        return 0;
    }
 
    int totalWarnings = 0;
    char *indexFound = fileContents;
    while(1) {
        indexFound = strstr(indexFound + 1, "warning:");
        if(indexFound != NULL) {
            totalWarnings++;
        } else {
            break;
        }
    }

    free(errOutName);
    free(fileContents);
    return -5 * totalWarnings;
}

int runExecutable(char *sourceName, char *inputName, int pipeFd[2]) {
    int inputFd = open(inputName, O_RDONLY);
    if(inputFd == -1 || dup2(inputFd, STDIN_FILENO) == -1 
        || dup2(pipeFd[1], STDOUT_FILENO) == -1 || close(pipeFd[0])) {
            return -1;
    }

    char *progName = getFileName(sourceName, "");
    if(progName == NULL)
        return -1;
    
    char *argsName = getFileName(sourceName, ".args");
    if(argsName == NULL) 
        return -1;

    char **args = parseArgs(progName, argsName);
    if(args == NULL) {
        free(argsName);
        free(progName);
        return -1;
    }

    return execv(progName, args);
}

int runOutputChecker(char *expectedOutName, int pipeFd[2]) {    
    if(dup2(pipeFd[0], STDIN_FILENO) == -1 || close(pipeFd[1]))
        return -1;

    return execl("p4diff", "p4diff", expectedOutName, NULL);
}

void printFinalScores(int scores[4]) {
    int totalScore = 0;
    for(int i = 0; i < 4; i++) {
        totalScore += scores[i];
    }

    printf("\nCompilation: %d\n", scores[0]);
    printf("\nTermination: %d\n", scores[1]);
    printf("\nOutput: %d\n", scores[2]);
    printf("\nMemory access: %d\n", scores[3]);
    printf("\nScore: %d\n", max(0, totalScore));
}

char **parseArgs(char* progName, char *argsName) {
    int argsFd = open(argsName, O_RDONLY);
    if(argsFd == -1)
        return NULL;
    
    char *fileContents = readFile(argsFd);
    int fileSize = getFileSize(argsFd);
    if(fileContents == NULL || fileSize == -1 || close(argsFd) == -1) {
        free(fileContents);
        return NULL;
    }

    int argCount = fileSize > 0 ? 1 : 0;

    for(char *spaceIndex = strstr(fileContents, " "); 
        spaceIndex != NULL;
        spaceIndex = strstr(spaceIndex + 1, " "), argCount++);

    char **args = (char **) malloc((argCount + 2) * sizeof(char *));
    if(args == NULL) {
        free(fileContents);
        return NULL;
    }
    args[0] = progName;

    int previousIndex = 0;
    int argIndex = 1;
    for(int i = 0; i <= fileSize; i++) {
        if(fileContents[i] == ' ' || fileContents[i] == '\n' || fileContents[i] == '\0') {
            args[argIndex] = (char *) malloc((i - previousIndex + 1) * sizeof(char));
            if(args[argIndex] == NULL) {
                free(fileContents);
                return NULL;
            }
            strncpy(args[argIndex], &fileContents[previousIndex], i - previousIndex);
            args[argIndex][i - previousIndex] = '\0';
            previousIndex = i + 1;
            argIndex++;
        }
    }
    args[argCount + 1] = NULL;

    return args;
}

char *getFileName(char *sourceName, char *extension) {
    int sourceLength = strlen(sourceName);
    int extensionLength = strlen(extension);
    int fileLength = sourceLength - 2 + extensionLength;

    char *fileName = (char *) malloc((fileLength + 1) * sizeof(char));
    if(fileName == NULL)
        return NULL;

    strncpy(fileName, sourceName, sourceLength - 2);
    fileName[sourceLength - 2] = '\0';
    strcat(fileName, extension);

    return fileName;
}

char *readFile(int fd) {
    int fileSize = getFileSize(fd);
    if(fileSize == -1)
        return NULL;

    char *fileContents = (char *) malloc((fileSize + 1) * sizeof(char));
    if(fileContents == NULL || readSafe(fd, fileContents, fileSize) == -1) {
        free(fileContents);
        return NULL;
    }
    fileContents[fileSize] = '\0';

    return fileContents;
}

int getFileSize(int fd) {
    int oldFileOffset = lseek(fd, 0, SEEK_CUR);

    int fileSize = lseek(fd, 0, SEEK_END);
    if(fileSize == -1) 
        return -1;
    if(lseek(fd, oldFileOffset, SEEK_SET) == -1)
        return -1;
    
    return fileSize;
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

int setTimer(int seconds) {
    struct itimerval timer;
    timer.it_interval.tv_usec = 0;
    timer.it_interval.tv_sec = 0;
    timer.it_value.tv_usec = 0;
    timer.it_value.tv_sec = seconds;

    return setitimer(ITIMER_REAL, &timer, NULL);
}

int max(int a, int b) {
    return a > b ? a : b;
}

void sigAlrmHandler(int sig) {}