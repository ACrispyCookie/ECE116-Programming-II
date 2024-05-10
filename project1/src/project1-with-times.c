/* ONOMATEPWNYMO: NIKAS IOANNIS-IASON
   AEM: 03771
   This program uses dynamic memory allocation to store info about students in
   a database that changes its size dynamically depending on the user's input.
   The user has the options to add a new user, find or remove an existing one,
   modify the data of an existing student, print all the saved students and sort
   the database using insertion sort.
*/
#include"project1.h"
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <time.h>

typedef struct {
    char firstName[NAMESIZE];
    char lastName[NAMESIZE];
} name;

typedef struct {
    unsigned long int studentId;
    name name;
    unsigned short int coursesFailed;
} entry;

typedef struct {
    entry **entries;
    int totalEntries;
    int size;
    int reallocInterval;
    int sorted;
} database;

typedef struct {
    int left;
    int right;
    unsigned long int *comparisons;
} quickSortState;

int dbInitialize(database *db, int initialSize, int reallocInterval);
int dbAdd(database *db, entry toAdd, unsigned long int *comparisons);
int dbRemove(database *db, unsigned long int toRemove, unsigned long int *comparisons);
int dbModify(database *db, unsigned long int toModify, unsigned short int newCourses, unsigned long int *comparisons);
void dbQuickSort(database *db, unsigned long int *comparisons);
int partition(database *db, int left, int right, unsigned long int *comparisons);
void quickSort(database *db, quickSortState *state);
void dbInsertionSort(database *db, unsigned long int *comparisons);
entry* dbFind(database db, unsigned long int studentId, unsigned long int *comparisons);
void dbPrint(database db);
void dbClear(database *db);
int findIndex(database db, unsigned long int studentId, unsigned long int *comparisons);
int findWithLinear(database db, unsigned long int studentId, unsigned long int *comparisons);
int findWithBinary(database db, unsigned long int studentId, unsigned long int *comparisons, int start, int end);
void clearBuffer();
int processString(char *str);
void toUppercase(char *str);
int trimString(char *str);

int main (int argc, char *argv[]) {
    database db;
    //Initial arguments
    int initialSize;
    int reallocInterval;
    char sortType;
    //Returns
    entry *found;
    int returnCode[2];
    unsigned long int comparisons;
    unsigned long timeNeeded;
    unsigned long programRunTime = (unsigned long) clock();
    //User input
    char userChoice;
    unsigned long int userId;
    char *userFirstName;
    char *userLastName;
    unsigned short int userCoursesFailed;
    entry newEntry;

    if(argc != 4) {
        return 42;
    }

    //Handle initial input
    initialSize = atoi(argv[1]);
    reallocInterval = atoi(argv[2]);
    sortType = argv[3][0];
    returnCode[0] = dbInitialize(&db, initialSize, reallocInterval);
    if(returnCode[0] == 1) {
        return 43;
    }

    while(1) {
        scanf(" %c", &userChoice);

        switch (userChoice) {
        case 'a':
            //Read entry data
            scanf("%lu %ms %ms %hi", &userId, &userFirstName,
                &userLastName, &userCoursesFailed);
            if(!userId || !userCoursesFailed) {
                printf("\nInvalid input.\n");
                free(userFirstName);
                free(userLastName);
                clearBuffer();
                break;
            }

            //Create new entry instance
            newEntry.studentId = userId;
            newEntry.coursesFailed = userCoursesFailed;
            
            returnCode[0] = processString(userFirstName);
            returnCode[1] = processString(userLastName);
            if(!returnCode[0] || !returnCode[1]) 
                printf("\nTrimmed name(s).\n");
            
            strcpy(newEntry.name.firstName, userFirstName);
            strcpy(newEntry.name.lastName, userLastName);
            free(userFirstName);
            free(userLastName);
            
            //Add the entry to the database
            returnCode[0] = dbAdd(&db, newEntry, &comparisons);
            if(returnCode[0] == 0) {
                printf("\nA-OK %lu, %d %d\n", userId, db.totalEntries, db.size);
            } else {
                printf("\nA-NOK %lu, %d %d\n", userId, db.totalEntries, db.size);
            }
            break;
        case 'r':
            scanf(" %lu", &userId);
            if(userId == 0) {
                printf("\nInvalid input.\n");
                clearBuffer();
                break;
            }
            
            returnCode[0] = dbRemove(&db, userId, &comparisons);
            if(returnCode[0] == 0) {
                printf("\nR-OK %lu, %d %d\n", userId, db.totalEntries, db.size);
            } else {
                printf("\nR-NOK %lu, %d %d\n", userId, db.totalEntries, db.size);
            }
            break;
        case 'm':
            scanf(" %lu", &userId);
            scanf(" %hi", &userCoursesFailed);
            if(userId == 0 || userCoursesFailed == 0) {
                printf("\nInvalid input.\n");
                clearBuffer();
                break;
            }
            
            returnCode[0] = dbModify(&db, userId, userCoursesFailed, &comparisons);
            if(returnCode[0] == 0) {
                printf("\nM-OK %lu\n", userId);
            } else {
                printf("\nM-NOK %lu\n", userId);
            }
            break;
        case 's':
            timeNeeded = (unsigned long) clock();
            sortType == 'q' ? dbQuickSort(&db, &comparisons) : dbInsertionSort(&db, &comparisons);
            printf("\nS-OK\n");
            timeNeeded = ((unsigned long) clock()) - timeNeeded;
            fprintf(stderr, "\n$%ld %lfms\n", comparisons, (double) timeNeeded / CLOCKS_PER_SEC * 1000);
            break;
        case 'f':
            scanf(" %lu", &userId);
            if(userId == 0) {
                printf("\nInvalid input.\n");
                clearBuffer();
                break;
            }
            
            timeNeeded = (unsigned long) clock();
            found = dbFind(db, userId, &comparisons);
            timeNeeded = ((unsigned long) clock()) - timeNeeded;
            fprintf(stderr, "\n$%ld %lf\n", comparisons, (double) timeNeeded / CLOCKS_PER_SEC * 1000);
            if(found != NULL) {
                printf("\nF-OK %s %s %d\n", found->name.firstName,
                    found->name.lastName, found->coursesFailed);
            } else {
                printf("\nF-NOK %lu\n", userId);
            }
            break;
        case 'p':
            dbPrint(db);
            break;
        case 'c':
            dbClear(&db);
            printf("\nC-OK\n");
            break;
        case 'q':
            dbClear(&db);
            programRunTime = ((unsigned long) clock()) - programRunTime;
            fprintf(stderr, "\n$Total runtime: %lfms\n", (double) programRunTime / CLOCKS_PER_SEC * 1000);
            return 0;
            break;
        default:
            printf("\nInvalid command.\n");
            clearBuffer();
            break;
        }
    }
}

/* Allocates memory for the initial size of a database and set its fields
   to their starting values.

   Returns 1 if there wasn't enough space to allocate for the initial size.
   Returns 0 if the initialization was successfull.
*/
int dbInitialize(database *db, int initialSize, int reallocInterval) {
    entry **firstEntry = (entry **) malloc(initialSize * sizeof(entry *));
    if(firstEntry == NULL) {
        return 1;
    }

    db->entries = firstEntry;
    db->totalEntries = 0;
    db->size = initialSize;
    db->reallocInterval = reallocInterval;
    db->sorted = 1;
    return 0;
}

/* Allocates memory for a new entry and adds it to the database. If there
   isn't enough space in the database it allocates more memory based on the 
   amount specified by the arguments given by the user.
   
   Returns 2 if an entry with the same ID exists.
   Returns 1 if there isn't enough space to allocate.
   Returns 0 if the addition was successful.
*/
int dbAdd(database *db, entry newEntry, unsigned long int *comparisons) {
    int index = findIndex(*db, newEntry.studentId, comparisons);
    entry **reallocatedEntries;
    entry *entryToAdd;
    
    if(index != -1) 
        return 2;

    entryToAdd = (entry *) malloc(sizeof(newEntry));
    if(entryToAdd == NULL) {
        return 1;
    }
    entryToAdd->name = newEntry.name;
    entryToAdd->coursesFailed = newEntry.coursesFailed;
    entryToAdd->studentId = newEntry.studentId;
    
    if(db->totalEntries == db->size) {
        reallocatedEntries = (entry **) realloc(db->entries, (db->size + db->reallocInterval) * sizeof(entry *));
        if(reallocatedEntries == NULL) {
            free(entryToAdd);
            return 1;
        }
        else {
            db->entries = reallocatedEntries;
            db->size += db->reallocInterval;
        }
    }

    db->totalEntries++;
    db->entries[db->totalEntries - 1] = entryToAdd;
    db->sorted = db->sorted && (db->totalEntries == 1 || db->entries[db->totalEntries - 2]->studentId <= entryToAdd->studentId); 

    return 0;
}

/* Finds an entry in the database, removes it and frees its memory.
  
   Returns 1 if an entry with the given ID doesn't exist.
   Returns 0 if the removal was successful.
*/
int dbRemove(database *db, unsigned long int studentId, unsigned long int *comparisons) {
    int index = findIndex(*db, studentId, comparisons);

    if(index == -1) 
        return 1;

    free(db->entries[index]); 
    db->entries[index] = db->entries[db->totalEntries - 1];
    db->entries[db->totalEntries - 1] = NULL;
    db->sorted = db->sorted && index == db->totalEntries - 1;
    db->totalEntries--;

    if(db->totalEntries + db->reallocInterval <= db->size) {
        db->entries = (entry **) realloc(db->entries, (db->totalEntries) * sizeof(entry *));
        db->size -= db->reallocInterval;
    }

    return 0;
}

/* Modifies an existing entry in the database and changes its failed courses field.
  
   Returns 1 if an entry with the given ID doesn't exist.
   Returns 0 if it successfully modified the entry.
*/
int dbModify(database *db, unsigned long int studentId, unsigned short int newCourses, unsigned long int *comparisons) {
    int index = findIndex(*db, studentId, comparisons);

    if(index == -1) 
        return 1;

    db->entries[index]->coursesFailed = newCourses;
    return 0;
}

/* Finds an existing entry by its ID.
   
   Returns NULL if an entry with the given ID doesn't exist.
   Returns a pointer to the entry if there is an extry with the given ID.
*/
entry* dbFind(database db, unsigned long int studentId, unsigned long int *comparisons) {
    int index = findIndex(db, studentId, comparisons);
    return index != -1 ? db.entries[index] : NULL;
}

// Sorts the database using quick sort.
void dbQuickSort(database *db, unsigned long int *comparisons) {
    *comparisons = 0;
    if(db->sorted) {
        return;
    }

    quickSortState *state = malloc(sizeof(quickSortState));
    state->left = 0;
    state->right = db->totalEntries - 1;
    state->comparisons = comparisons;
    quickSort(db, state);
    free(state);
	
    db->sorted = 1;
}

void quickSort(database *db, quickSortState *state) {
    int fromRight;
    if(state->left < state->right) {
        fromRight = partition(db, state->left, state->right, state->comparisons);
        quickSortState *leftState = malloc(sizeof(quickSortState));
        leftState->left = state->left;
        leftState->right = fromRight;
        leftState->comparisons = state->comparisons;
        quickSortState *rightState = malloc(sizeof(quickSortState));
        rightState->left = fromRight + 1;
        rightState->right = state->right;
        rightState->comparisons = state->comparisons;
        quickSort(db, leftState);
        quickSort(db, rightState);
        free(leftState);
        free(rightState);
    }
}

int partition(database *db, int left, int right, unsigned long int *comparisons) {
    entry *pivotEntry = db->entries[right];
    int fromLeft = left;
    int fromRight = right;

    while(fromLeft < fromRight) {
        do {
            *comparisons += 1;
            fromLeft++;
        } while(fromLeft < right && db->entries[fromLeft]->studentId <= pivotEntry->studentId);
        do {
            *comparisons += 1;
            fromRight--;
        } while(fromRight > left && db->entries[fromRight]->studentId > pivotEntry->studentId);

        if(fromLeft < fromRight) {
            entry *entryFromLeft = db->entries[fromLeft];
            db->entries[fromLeft] = db->entries[fromRight];
            db->entries[fromRight] = entryFromLeft;
        }
    }
    entry *entryFromLeft = db->entries[fromLeft];
    db->entries[fromLeft] = pivotEntry;
    db->entries[right] = entryFromLeft;

    return fromRight;
}

// Sorts the database using insertion sort.
void dbInsertionSort(database *db, unsigned long int *comparisons) {
    *comparisons = 0;
    if(db->sorted) {
        *comparisons = db->totalEntries - 1; // Theoretical comparisons :p
        return;
    }

    for(int entryIndex = 1; entryIndex < db->totalEntries; entryIndex++) {
        entry *currEntry = db->entries[entryIndex];
        int prevEntryIndex;
        int correctIndex;

        for(prevEntryIndex = entryIndex - 1; prevEntryIndex >= 0; prevEntryIndex--) {
            *comparisons += 1;
            entry *prevEntry = db->entries[prevEntryIndex];
            if(currEntry->studentId < prevEntry->studentId) {
                db->entries[prevEntryIndex + 1] = prevEntry;
            } else {
                break;
            }
        }

        correctIndex = prevEntryIndex + 1;
        db->entries[correctIndex] = currEntry;
    }
	
    db->sorted = 1;
}

// Prints info about every entry that is stored in the database.
void dbPrint(database db) {
    printf("\n##\n");
    for(int i = 0; i < db.totalEntries; i++) {
        printf("%lu %s %s %hi\n", db.entries[i]->studentId, db.entries[i]->name.firstName,
            db.entries[i]->name.lastName, db.entries[i]->coursesFailed);
    }
}

/* Removes all the entries from the database, frees the space
   that was previously allocated for them and resets its fields
   to their initial values.
*/
void dbClear(database *db) {
    for(int i = 0; i < db->totalEntries; i++) {
        free(db->entries[i]);
    }
    free(db->entries);
    db->entries = NULL;
    db->totalEntries = 0;
    db->size = 0;
    db->sorted = 0;
}

/* Finds the index of an entry in the database by the given ID.
   It uses binary search if the database is sorted or linear
   search if it's not sorted.

   Returns -1 if an entry with the given ID doesn't exist.
   Returns the index of the entry in the database if it exists.
*/
int findIndex(database db, unsigned long int studentId, unsigned long int *comparisons) {
    if (db.sorted) {
        *comparisons = 0;
        return findWithBinary(db, studentId, comparisons, 0, db.totalEntries - 1);
    } else {
        *comparisons = 0;
        return findWithLinear(db, studentId, comparisons);
    }
}

/* Finds the index of an entry in the database using linear search.

   Returns -1 if an entry with the given ID doesn't exist.
   Returns the index of the entry in the database if it exists.
*/
int findWithLinear(database db, unsigned long studentId, unsigned long int *comparisons) {
    for (int i = 0; i < db.totalEntries; i++) {
        *comparisons += 1;
        if(db.entries[i]->studentId == studentId) {
            return i;
        }
    }
    return -1;
}

/* Finds the index of an entry in the database using binary search.
   (Used only when the database is sorted.)

   Returns -1 if an entry with the given ID doesn't exist.
   Returns the index of the entry in the database if it exists.
*/
int findWithBinary(database db, unsigned long studentId, unsigned long int *comparisons, int start, int end) {
    if(db.totalEntries == 0) {
        return -1;
    }

    int middle = start + (end - start) / 2;
    int idAtMiddle = db.entries[middle]->studentId;

    if(start > end) {
        return -1;
    } else if(start == end) {
        *comparisons += 1;
        return idAtMiddle == studentId ? middle : -1;
    }

    if(idAtMiddle == studentId) {
        *comparisons += 1;
        return middle;
    } else if(idAtMiddle > studentId) {
        *comparisons += 2;
        return findWithBinary(db, studentId, comparisons, start, middle - 1);
    } else {
        *comparisons += 2;
        return findWithBinary(db, studentId, comparisons, middle + 1, end);
    }
}

// Clears the read data until the next line.
void clearBuffer() {
    char tempInput;
    do {
        scanf("%c", &tempInput);
    } while(tempInput != '\n');
}

/* Converts a string to uppercase and trims a string if needed.
   
   Returns the return value of trimString.
*/
int processString(char *str) {
    toUppercase(str);
    return trimString(str);
}

// Converts a string to uppercase. 
void toUppercase(char *str) {
    int length = strlen(str);
    for(int i = 0; i < length; i++) {
        str[i] = toupper(str[i]);
    }
}

/* Trims a string if its length is bigger than NAMESIZE.
   
   Returns 0 if it trimmed the string.
   Returns 1 if trimming wasn't needed.
*/
int trimString(char *str) {
    int length = strlen(str);
    if(length > NAMESIZE) {
        str[NAMESIZE - 1] = '\0';
        return 0;
    } else {
        return 1;
    }
}