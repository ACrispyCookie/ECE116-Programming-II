#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include "objdb.h"

#define NOT_OPEN "\nNo open db file.\n"
#define OBJECT_NOT_FOUND "\nObject %s not in db.\n"
#define OBJECT_ALREADY_EXISTS "\nObject %s already in db.\n"

void clearBuffer();

int main(int argc, char *argv[]) {
    int currentDb = -1;
    int errorCode;
    char **objects;
    int objectsFound;
    //User input variables
    char userChoice;
    char *userDbName;
    char *userFileName;
    char *userObjectName;

    while(1) {
        scanf(" %c", &userChoice);
        
        switch (userChoice) {
        case 'o':
            scanf("%ms", &userDbName);
            
            if(currentDb != -1) {
                closeDb(currentDb);
                currentDb = -1;
            }
            
            errorCode = openDb(userDbName);
            if(errorCode == -1) {
                fprintf(stderr, "\nError opening %s.\n", userDbName);
            } else if(errorCode == -2) {
                fprintf(stderr, "\nInvalid db file %s.\n", userDbName);
            } else {
                currentDb = errorCode;
            }
            
            free(userDbName);
            break;
        case 'i':
            scanf("%ms %ms", &userFileName, &userObjectName);

            if(currentDb == -1) {
                fprintf(stderr, NOT_OPEN);
                free(userFileName);
                free(userObjectName);
                break;
            }

            errorCode = importObject(currentDb, userFileName, userObjectName);
            if(errorCode == -1) {
                if(errno == 2) {
                    fprintf(stderr, "\nFile %s not found.\n", userFileName);
                } else {
                    perror(NULL);
                }
            } else if(errorCode == 1) {
                fprintf(stderr, OBJECT_ALREADY_EXISTS, userObjectName);
            }

            free(userFileName);
            free(userObjectName);
            break;
        case 'f':
            scanf("%ms", &userObjectName);

            if(currentDb == -1) {
                fprintf(stderr, NOT_OPEN);
                free(userObjectName);
                break;
            }

            objects = (char **) malloc(getTotalObjects(currentDb) * sizeof(char *));
            if(objects == NULL) 
                return 42;

            printf("\n##\n");
            objectsFound = searchObjects(currentDb, userObjectName, objects);
            if(objectsFound == -1) {
                perror(NULL);
                free(userObjectName);
                free(objects);
                break;
            }
            
            for(int i = 0; i < objectsFound; i++) {
                printf("%s\n", objects[i]);
                free(objects[i]);
            }

            free(userObjectName);
            free(objects);
            break;
        case 'e':
            scanf("%ms %ms", &userObjectName, &userFileName);

            if(currentDb == -1) {
                fprintf(stderr, NOT_OPEN);
                free(userFileName);
                free(userObjectName);
                break;
            }

            errorCode = exportObject(currentDb, userObjectName, userFileName);
            if(errorCode == -1) {
                fprintf(stderr, "\nCannot open file %s.\n", userFileName);
            } else if(errorCode == 1) {
                fprintf(stderr, OBJECT_NOT_FOUND, userObjectName);
            }

            free(userFileName);
            free(userObjectName);
            break;
        case 'd':
            scanf("%ms", &userObjectName);

            if(currentDb == -1) {
                fprintf(stderr, NOT_OPEN);
                free(userObjectName);
                break;
            }

            errorCode = removeObject(currentDb, userObjectName);
            if(errorCode == -1) {
                perror(NULL);
            } else if(errorCode == 1) {
                fprintf(stderr, OBJECT_NOT_FOUND, userObjectName);
            }
            
            free(userObjectName);
            break;
        case 'c':
            if(currentDb == -1) {
                fprintf(stderr, NOT_OPEN);
                break;
            }

            closeDb(currentDb);
            currentDb = -1;
            break;
        case 'q':
            return 0;
        default:
            fprintf(stderr, "\nInvalid command.\n");
            clearBuffer();
            break;
        }

    }
    return 0;
}

// Clears the read data until the next line.
void clearBuffer() {
    char tempInput;
    do {
        scanf("%c", &tempInput);
    } while(tempInput != '\n');
}