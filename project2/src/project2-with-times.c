/* ONOMATEPWNYMO: NIKAS IOANNIS-IASON
   AEM: 03771
   This program uses dynamic memory allocation to store info about students in
   a database that changes its size dynamically depending on the user's input.
   The user has the options to add a new user, find or remove an existing one,
   modify the data of an existing student, print all the saved students and sort
   the database using insertion sort. There is also the option to register and unregister
   courses from a student and search students by their last name.
*/
#include"project2.h"
#include <stdlib.h>
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <time.h>

struct CourseList {
    unsigned int courseId;
    struct CourseList *next;
};
typedef struct CourseList CourseList;

typedef struct {
    char firstName[NAMESIZE];
    char lastName[NAMESIZE];
} Name;

typedef struct {
    unsigned long int id;
    Name name;
    unsigned short int coursesFailed;
    unsigned short int coursesRegistered;
    CourseList *courses;
} Student;

struct DoublyLinkedList {
    Student *student;
    struct DoublyLinkedList *prev;
    struct DoublyLinkedList *next;
};
typedef struct DoublyLinkedList StudentList;

typedef struct {
    StudentList *list;
    int size;
} StudentBucket;

typedef struct {
    StudentBucket **buckets;
    int largestBucketIndex;
    int totalBuckets;
    int totalElements;
} StudentTable;

typedef struct {
    Student **students;
    StudentTable *studentTable;
    int initialTableSize;
    int totalStudents;
    int size;
    int reallocInterval;
    int sorted;
} Database;

int dbInitialize(Database *db, int initialSize, int reallocInterval);
int dbAdd(Database *db, Student toAdd, unsigned long int *comparisons);
int dbRemove(Database *db, unsigned long int toRemove, unsigned long int *comparisons);
int dbModify(Database *db, unsigned long int toModify, unsigned short int newCourses, unsigned long int *comparisons);
void dbSort(Database *db, unsigned long int *comparisons);
Student* dbFind(Database db, unsigned long int studentId, unsigned long int *comparisons);
void dbPrint(Database db);
void dbClear(Database *db, int destroy);
int csRegister(Database *db, int studentId, int courseId, unsigned long int *comparisons);
int csUnregister(Database *db, int studentId, int courseId, unsigned long int *comparisons);
int csIsRegistered(Database *db, int studentId, int courseId, unsigned long int *comparisons);
CourseList *csGetCourse(CourseList *courses, int courseId, CourseList **previous);
int csContainsCourse(CourseList *courses, int courseId);
int csPrint(Database db, int studentId, unsigned long int *comparisons);
int tbInitialize(Database *db, int initialSize);
int tbAdd(Database *db, Student *student);
int tbRemove(Database *db, Student *student);
int tbRehash(Database *db);
int tbFillBucket(Database *new, StudentList *list, StudentList *element);
StudentList *tbFind(Database *db, char *lastName, unsigned long int *comparisons);
void tbClear(Database *db);
void tbDestroy(Database *db);
int listInit(StudentTable *table, int bucketIndex);
int listAdd(StudentBucket *bucket, Student *student);
int listRemove(StudentBucket *bucket, Student *student);
StudentList *listFindPosition(StudentList *list, Student *student);
StudentList *listFind(StudentList *list, Student *student);
StudentList *listFindAll(StudentList *list, char *lastName, unsigned long int *comparisons);
void listClear(StudentBucket *bucket);
int findByName(Database *db, char *lastName, unsigned long int *comparisons);
void printByName(Database db);
int findIndex(Database db, unsigned long int studentId, unsigned long int *comparisons);
int findWithLinear(Database db, unsigned long int studentId, unsigned long int *comparisons);
int findWithBinary(Database db, unsigned long int studentId, unsigned long int *comparisons, int start, int end);
void clearBuffer();
int processString(char *str);
void toUppercase(char *str);
int trimString(char *str);
unsigned long int hash(char *str);

int main (int argc, char *argv[]) {
    Database db;
    //Initial arguments
    int initialSize;
    int initialTableSize;
    int reallocInterval;
    //Returns
    Student *found;
    int returnCode[2];
    unsigned long int comparisons;
    unsigned long timeNeeded;
    unsigned long programRunTime = (unsigned long) clock();
    //User input
    char userChoice;
    unsigned long int userId;
    unsigned int userCourseId;
    char *userFirstName;
    char *userLastName;
    unsigned short int userCoursesFailed;
    Student newStudent;

    if(argc != 4) {
        return 42;
    }

    //Handle initial input
    initialSize = atoi(argv[1]);
    reallocInterval = atoi(argv[2]);
    initialTableSize = atoi(argv[3]);
    returnCode[0] = dbInitialize(&db, initialSize, reallocInterval);
    returnCode[1] = tbInitialize(&db, initialTableSize);
    if(returnCode[0] == 1 || returnCode[1] == 1) {
        return 43;
    }

    while(1) {
        scanf(" %c", &userChoice);

        switch (userChoice) {
        case 'a':
            //Read student data
            scanf("%lu %ms %ms %hi", &userId, &userFirstName,
                &userLastName, &userCoursesFailed);
            if(!userId || !userCoursesFailed) {
                printf("\nInvalid input.\n");
                free(userFirstName);
                free(userLastName);
                clearBuffer();
                break;
            }

            //Create new student instance
            newStudent.id = userId;
            newStudent.coursesFailed = userCoursesFailed;
            
            returnCode[0] = processString(userFirstName);
            returnCode[1] = processString(userLastName);
            if(!returnCode[0] || !returnCode[1]) 
                printf("\nTrimmed name(s).\n");
            
            strcpy(newStudent.name.firstName, userFirstName);
            strcpy(newStudent.name.lastName, userLastName);
            free(userFirstName);
            free(userLastName);
            
            //Add the student to the database
            returnCode[0] = dbAdd(&db, newStudent, &comparisons);
            if(returnCode[0] == 0) {
                printf("\nA-OK %lu, %d %d\n", userId, db.totalStudents, db.size);
            } else {
                printf("\nA-NOK %lu, %d %d\n", userId, db.totalStudents, db.size);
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
                printf("\nR-OK %lu, %d %d\n", userId, db.totalStudents, db.size);
            } else {
                printf("\nR-NOK %lu, %d %d\n", userId, db.totalStudents, db.size);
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
            dbSort(&db, &comparisons);
            printf("\nS-OK\n");
            timeNeeded = ((unsigned long) clock()) - timeNeeded;
            //fprintf(stderr, "\n$%ld %lfms\n", comparisons, (double) timeNeeded / CLOCKS_PER_SEC * 1000);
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
            //fprintf(stderr, "\n$%ld %lf\n", comparisons, (double) timeNeeded / CLOCKS_PER_SEC * 1000);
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
        case 'g':
            scanf(" %lu", &userId);
            scanf(" %u", &userCourseId);
            if(userId == 0 || userCourseId == 0) {
                printf("\nInvalid input.\n");
                clearBuffer();
                break;
            }

            returnCode[0] = csRegister(&db, userId, userCourseId, &comparisons);
            if(returnCode[0] == -1) {
                printf("\nG-NOK %lu\n", userId);
            } else if(returnCode[0] == 1) {
                printf("\nG-NOK %hi\n", userCourseId);
            } else if(returnCode[0] == 2) {
                printf("\nG-NOK MEM\n");
            } else {
                printf("\nG-OK %lu %hi\n", userId, userCourseId);
            }
            break;
        case 'u':
            scanf(" %lu", &userId);
            scanf(" %u", &userCourseId);
            if(userId == 0 || userCourseId == 0) {
                printf("\nInvalid input.\n");
                clearBuffer();
                break;
            }

            returnCode[0] = csUnregister(&db, userId, userCourseId, &comparisons);
            if(returnCode[0] == -1) {
                printf("\nU-NOK %lu\n", userId);
            } else if(returnCode[0] == 1) {
                printf("\nU-NOK %hi\n", userCourseId);
            } else {
                printf("\nU-OK %lu %hi\n", userId, userCourseId);
            }
            break;
        case 'i':
            scanf(" %lu", &userId);
            scanf(" %u", &userCourseId);
            if(userId == 0 || userCourseId == 0) {
                printf("\nInvalid input.\n");
                clearBuffer();
                break;
            }

            returnCode[0] = csIsRegistered(&db, userId, userCourseId, &comparisons);
            if(returnCode[0] == -1) {
                printf("\nI-NOK %lu\n", userId);
            } else if(returnCode[0] == 1) {
                printf("\nYES\n");
            } else {
                printf("\nNO\n");
            }
            break;
        case 'l':
            scanf(" %lu", &userId);
            if(userId == 0) {
                printf("\nInvalid input.\n");
                clearBuffer();
                break;
            }

            returnCode[0] = csPrint(db, userId, &comparisons);
            if(returnCode[0] == 1) {
                printf("\nL-NOK %lu\n", userId);
            }
            break;
        case 'n':
            scanf(" %ms", &userLastName);
            returnCode[0] = processString(userLastName);
            if(!returnCode[0]) 
                printf("\nTrimmed name(s).\n");

            timeNeeded = (unsigned long) clock();
            returnCode[0] = findByName(&db, userLastName, &comparisons);
            timeNeeded = ((unsigned long) clock()) - timeNeeded;
            fprintf(stderr, "%ld\n", comparisons/*, (double) timeNeeded / CLOCKS_PER_SEC * 1000*/);
            if(returnCode[0] == 1) {
                printf("\nN-NOK %s\n", userLastName);
            }
            free(userLastName);
            break;
        case 't':
            printByName(db);
            break;
        case 'c':
            dbClear(&db, 0);
            printf("\nC-OK\n");
            break;
        case 'q':
            dbClear(&db, 1);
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
int dbInitialize(Database *db, int initialSize, int reallocInterval) {
    Student **firstStudent = (Student **) malloc(initialSize * sizeof(Student *));
    if(firstStudent == NULL) {
        return 1;
    }

    db->students = firstStudent;
    db->studentTable = NULL;
    db->totalStudents = 0;
    db->size = initialSize;
    db->reallocInterval = reallocInterval;
    db->sorted = 1;
    return 0;
}

/* Allocates memory for a new student and adds it to the database. If there
   isn't enough space in the database it allocates more memory based on the 
   amount specified by the arguments given by the user.
   
   Returns 2 if a student with the same ID exists.
   Returns 1 if there isn't enough space to allocate.
   Returns 0 if the addition was successful.
*/
int dbAdd(Database *db, Student newStudent, unsigned long int *comparisons) {
    int index = findIndex(*db, newStudent.id, comparisons);
    int hashTableResult;
    Student **reallocatedStudents;
    Student *studentToAdd;
    
    if(index != -1) 
        return 2;

    studentToAdd = (Student *) malloc(sizeof(newStudent));
    if(studentToAdd == NULL) {
        return 1;
    }
    studentToAdd->name = newStudent.name;
    studentToAdd->coursesFailed = newStudent.coursesFailed;
    studentToAdd->id = newStudent.id;
    studentToAdd->courses = NULL;
    
    if(db->totalStudents == db->size) {
        reallocatedStudents = (Student **) realloc(db->students, 
            (db->size + db->reallocInterval) * sizeof(Student *));
        if(reallocatedStudents == NULL) {
            free(studentToAdd);
            return 1;
        }
        else {
            db->students = reallocatedStudents;
            db->size += db->reallocInterval;
        }
    }

    hashTableResult = tbAdd(db, studentToAdd);
    if(hashTableResult > 0) {
        free(studentToAdd);
        return hashTableResult;
    }

    db->totalStudents++;
    db->students[db->totalStudents - 1] = studentToAdd;
    db->sorted = db->sorted && 
        (db->totalStudents == 1 
        || db->students[db->totalStudents - 2]->id <= studentToAdd->id);

    return 0;
}

/* Finds a student in the database, removes it and frees its memory.
  
   Returns 1 if a student with the given ID doesn't exist.
   Returns 0 if the removal was successful.
*/
int dbRemove(Database *db, unsigned long int studentId, unsigned long int *comparisons) {
    int index = findIndex(*db, studentId, comparisons);

    if(index == -1) 
        return 1;


    CourseList *next;
    for(CourseList *course = db->students[index]->courses; course != NULL; course = next) {
        next = course->next;
        free(course);
    }
    tbRemove(db, db->students[index]);
    free(db->students[index]); 
    db->students[index] = db->students[db->totalStudents - 1];
    db->students[db->totalStudents - 1] = NULL;
    db->sorted = db->sorted && index == db->totalStudents - 1;
    db->totalStudents--;

    if(db->totalStudents + db->reallocInterval <= db->size) {
        db->students = (Student **) realloc(db->students, 
            (db->totalStudents) * sizeof(Student *));
        db->size -= db->reallocInterval;
    }

    return 0;
}

/* Modifies an existing student in the database and changes its failed courses field.
  
   Returns 1 if a student with the given ID doesn't exist.
   Returns 0 if it successfully modified the student.
*/
int dbModify(Database *db, unsigned long int studentId, unsigned short int newCourses, unsigned long int *comparisons) {
    int index = findIndex(*db, studentId, comparisons);

    if(index == -1) 
        return 1;

    db->students[index]->coursesFailed = newCourses;
    return 0;
}

/* Finds an existing student by its ID.
   
   Returns NULL if a student with the given ID doesn't exist.
   Returns a pointer to the student if there is an extry with the given ID.
*/
Student* dbFind(Database db, unsigned long int studentId, unsigned long int *comparisons) {
    int index = findIndex(db, studentId, comparisons);
    return index != -1 ? db.students[index] : NULL;
}

// Sorts the database using insertion sort.
void dbSort(Database *db, unsigned long int *comparisons) {
    *comparisons = 0;
    if(db->sorted) {
        *comparisons = db->totalStudents - 1; // Theoretical comparisons :p
        return;
    }

    for(int studentIndex = 1; studentIndex < db->totalStudents; studentIndex++) {
        Student *currStudent = db->students[studentIndex];
        int prevStudentIndex;
        int correctIndex;

        for(prevStudentIndex = studentIndex - 1; prevStudentIndex >= 0; prevStudentIndex--) {
            *comparisons += 1;
            Student *prevStudent = db->students[prevStudentIndex];
            if(currStudent->id < prevStudent->id) {
                db->students[prevStudentIndex + 1] = prevStudent;
            } else {
                break;
            }
        }

        correctIndex = prevStudentIndex + 1;
        db->students[correctIndex] = currStudent;
    }
    
    db->sorted = 1;
}

// Prints info about every student that is stored in the database.
void dbPrint(Database db) {
    printf("\n##\n");
    for(int i = 0; i < db.totalStudents; i++) {
        printf("%lu %s %s %hi\n", db.students[i]->id, db.students[i]->name.firstName,
            db.students[i]->name.lastName, db.students[i]->coursesFailed);
    }
}

/* Removes all the students from the database, frees the space
   that was previously allocated for them and resets its fields
   to their initial values.
*/
void dbClear(Database *db, int destroy) {
    for(int i = 0; i < db->totalStudents; i++) {
        CourseList *next;
        for(CourseList *course = db->students[i]->courses; course != NULL; course = next) {
            next = course->next;
            free(course);
        }
        free(db->students[i]);
    }
    free(db->students);

    if(destroy) {
        tbDestroy(db);
    } else {
        tbClear(db);
    }

    db->students = NULL;
    db->totalStudents = 0;
    db->size = 0;
    db->sorted = 0;
}

/* Finds a student with the given ID and registers it to the given course.

   Returns -1 if a student with the given ID doesn't exist.
   Returns 1 if the student is already registered to the course.
   Returns 2 there isn't enough memory to allocate for the course
   Returns 0 if it successfully registered the student to the course.
*/
int csRegister(Database *db, int studentId, int courseId, unsigned long int *comparisons) {
    int index = findIndex(*db, studentId, comparisons);
    CourseList *toAdd;
    CourseList *prev = NULL;
    CourseList *course = NULL;

    if(index == -1) {
        return -1;
    }

    course = csGetCourse(db->students[index]->courses, courseId, &prev);
    if(course != NULL) {
        return 1;
    }

    toAdd = (CourseList *) malloc(sizeof(CourseList));
    if(toAdd == NULL) {
        return 2;
    }
    toAdd->courseId = courseId;

    if(prev == NULL) {
        toAdd->next = db->students[index]->courses;
        db->students[index]->courses = toAdd;
    } else {
        toAdd->next = prev->next;
        prev->next = toAdd;
    }
    return 0;
}

/* Finds a student with the given ID and unregisters it from the given course.

   Returns -1 if a student with the given ID doesn't exist.
   Returns 1 if the student is not registered to the course.
   Returns 0 if it successfully unregistered the student to the course.
*/
int csUnregister(Database *db, int studentId, int courseId, unsigned long int *comparisons) {
    int index = findIndex(*db, studentId, comparisons);
    CourseList *course;
    CourseList *previous;

    if(index == -1) {
        return -1;
    }

    course = csGetCourse(db->students[index]->courses, courseId, &previous);
    if(course == NULL) {
        return 1;
    }

    if(previous == NULL) {
        db->students[index]->courses = course->next;
    } else {
        previous->next = course->next;
    }

    db->students[index]->coursesRegistered--;
    free(course);
    return 0;
}

/* Finds a student by the given ID and checks 
   if the given student is registered in the given course.

   Returns -1 if a student with the given ID doesn't exist.
   Returns 0 if they are not.
   Returns 1 if they are registered.
*/
int csIsRegistered(Database *db, int studentId, int courseId, unsigned long int *comparisons) {
    int index = findIndex(*db, studentId, comparisons);

    if(index == -1) {
        return -1;
    }
    
    return csContainsCourse(db->students[index]->courses, courseId);
}

/* Prints all the courses that a student is registered in.

   Returns 0 the print was successfull.
   Returns 1 if a student with the given ID doesn't exist.
*/
int csPrint(Database db, int studentId, unsigned long int *comparisons) {
    int index = findIndex(db, studentId, comparisons);
    Student *student;

    if(index == -1) {
        return 1;
    }
    student = db.students[index];

    printf("\nL-OK %s %ld\n", student->name.lastName, student->id);
    for(CourseList *course = student->courses; course != NULL; course = course->next) {
        printf("%u\n", course->courseId);
    }
    return 0;
}

/* Checks if the given course list contains a course.

   Returns 0 if it doesn't contain the course.
   Returns 1 if it does contain the course.
*/
int csContainsCourse(CourseList *courses, int courseId) {
    return csGetCourse(courses, courseId, NULL) != NULL;
}

/* Returs the course of the given ID and optionally 
   returns the previous course.

   Returns NULL if the course doesn't exist.
   Returns a pointer to the course if it exists.
*/
CourseList *csGetCourse(CourseList *courses, int courseId, CourseList **previous) {
    CourseList *found = NULL;
    CourseList *prev = NULL;
    while(courses != NULL && courses->courseId <= courseId) {
        if(courses->courseId == courseId) {
            if(previous != NULL)
                *previous = prev;
            found = courses;
            return found;
        }
        prev = courses;
        courses = courses->next;
    }
    if(previous != NULL)
        *previous = prev;
    return found;
}

/* Initializes the hash table inside the database 
   for mapping the last names to the students.

   Returns 2 if the table is already initialized.
   Returns 1 if it failed to allocate memory for the hash table.
   Returns 0 if it succeeded.
*/
int tbInitialize(Database *db, int initialSize) {
    StudentTable *studentTable = (StudentTable *) malloc(sizeof(StudentTable));
    StudentBucket **buckets = (StudentBucket **) malloc(initialSize * sizeof(StudentBucket *));
    if(buckets == NULL || studentTable == NULL) {
        free(studentTable);
        free(buckets);
        return 1;
    }

    for(int i = 0; i < initialSize; i++) {
        StudentBucket *bucket = (StudentBucket *) malloc(sizeof(StudentBucket));
        if(bucket == NULL) {
            for(int j = 0; j < i; j++) {
                free(buckets[j]);
            }
            return 1;
        }

        bucket->size = 0;
        buckets[i] = bucket;
    }
    
    studentTable->largestBucketIndex = 0;
    studentTable->buckets = buckets;
    studentTable->totalBuckets = initialSize;
    studentTable->totalElements = 0;
    db->studentTable = studentTable;
    db->initialTableSize = initialSize;
    return 0;
}

/* Adds a student to the correct bucket of the hash table.

   Returns 2 if the student already exists.
   Returns 1 if it couldn't allocate memory for the list element.
   Returns 0 if it succeeded.
*/
int tbAdd(Database *db, Student *student) {
    int bucketIndex = hash(student->name.lastName) % db->studentTable->totalBuckets;
    int initResult;
    int addResult;

    if(db->studentTable->buckets[bucketIndex]->size == 0) {
        initResult = listInit(db->studentTable, bucketIndex);
        if(initResult == 1){
            return 1;
        }
    }
    
    addResult = listAdd(db->studentTable->buckets[bucketIndex], student);
    if(addResult > 0) {
        if(addResult == 1) {
            free(db->studentTable->buckets[bucketIndex]->list->student);
            free(db->studentTable->buckets[bucketIndex]->list);
        }
        return addResult;
    }
    db->studentTable->totalElements++;

    int currentSize = db->studentTable->buckets[bucketIndex]->size;
    int largestSize = db->studentTable->buckets[db->studentTable->largestBucketIndex]->size;
    if(currentSize > largestSize) {
        db->studentTable->largestBucketIndex = bucketIndex;
    }

    tbRehash(db);
    return 0;
}

/* Removes a student from the hash table.

   Returns 1 if the student doesn't exist.
   Returns 0 if it succeeded.
*/
int tbRemove(Database *db, Student *student) {
    int bucketIndex = hash(student->name.lastName) % db->studentTable->totalBuckets;
    int removeResult = listRemove(db->studentTable->buckets[bucketIndex], student);

    if(removeResult == 1) {
        return 1;
    }
    db->studentTable->totalElements--;

    int largestSize = db->studentTable->buckets[db->studentTable->largestBucketIndex]->size;
    for(int i = 0; i < db->studentTable->totalBuckets; i++) {
        int bucketSize = db->studentTable->buckets[i]->size;
        if(bucketSize > largestSize) {
            db->studentTable->largestBucketIndex = i;
        }
    }

    tbRehash(db);
    return 0;
}


/* Rehashes the table if it's needed.

   Returns 2 if creating the new hash table failed.
   Returns 1 if rehashing wasn't needed.
   Returns 0 if it rehashed the table successfully.
*/
int tbRehash(Database *db) {
    int initialSize;
    int result;
    double loadFactor = (double) db->studentTable->totalElements / db->studentTable->totalBuckets;
    if(loadFactor >= HIGH_LOAD) {
        initialSize = db->studentTable->totalBuckets * 2;
    } else if(loadFactor <= LOW_LOAD && db->studentTable->totalBuckets / 2 >= db->initialTableSize) {
        initialSize = db->studentTable->totalBuckets / 2;
    } else {
        return 1;
    }

    Database dummyDatabase;
    dummyDatabase.studentTable = NULL;
    result = tbInitialize(&dummyDatabase, initialSize);
    if(result == 1) {
        return 2;
    }

    for(int bucketIndex = 0; bucketIndex < db->studentTable->totalBuckets; bucketIndex++) {
        StudentBucket *bucket = db->studentTable->buckets[bucketIndex];
        if(bucket->size > 0) {
            result = tbFillBucket(&dummyDatabase, bucket->list, bucket->list->next);
            if(result == 1) {
                tbDestroy(&dummyDatabase);
                return 2;
            }
        }
    }
    tbDestroy(db);
    db->studentTable = dummyDatabase.studentTable;
    return 0;
}

/* Fills a bucket of a new hash table with data from the old hash table.

   Returns 1 if it couldn't allocate enough memory for the new bucket.
   Returns 0 if it filled the bucket successfully.
*/
int tbFillBucket(Database *new, StudentList *list, StudentList *element) {
    if(element == list) {
        return 0;
    }

    int result = tbAdd(new, element->student);
    if(result == 1) {
        return 1;    
    }

    result = tbFillBucket(new, list, element->next);
    if(result == 1) {
        tbRemove(new, element->student);
        return 1;
    }
    return 0;
}

/* Finds a student inside the hash table.

   Returns a pointer to the element of a student list
   that contains the student.
   Returns NULL if it couldn't find the student.
*/
StudentList *tbFind(Database *db, char *lastName, unsigned long int *comparisons) {
    int bucketIndex = hash(lastName) % db->studentTable->totalBuckets;
    StudentList *list = db->studentTable->buckets[bucketIndex]->list;
    if(db->studentTable->buckets[bucketIndex]->size == 0) {
        return NULL;
    }

    return listFindAll(list, lastName, comparisons);
}

/* Removes all the students from the hash 
   table and resets its fields to their initial values.
*/
void tbClear(Database *db) {
    tbDestroy(db);
    tbInitialize(db, db->initialTableSize);
}

/* Removes all the students from the hash table, frees the space
   that was previously allocated for them and resets its fields
   to their initial values.
*/
void tbDestroy(Database *db) {
    for(int i = 0; i < db->studentTable->totalBuckets; i++) {
        StudentBucket *bucket = db->studentTable->buckets[i];
        listClear(bucket);
        free(bucket);
    }
    free(db->studentTable->buckets);
    free(db->studentTable);
}

/* Initializes the given student list.

   Returns 1 if it couldn't allocate memory for the list.
   Returns 0 if it successfully initialized the list.
*/
int listInit(StudentTable *table, int bucketIndex) {
    StudentList *list = (StudentList *) malloc(sizeof(StudentList));
    Student *sentinel = (Student *) malloc(sizeof(Student));
    if(list == NULL || sentinel == NULL) {
        free(list);
        free(sentinel);
        return 1;
    }

    list->next = list;
    list->prev = list;
    list->student = sentinel;
    table->buckets[bucketIndex]->list = list;
    table->buckets[bucketIndex]->size = 0;
    return 0;
}


/* Finds the correct position in which a student must be
   placed inside a list and adds them to the list.

   Returns 2 if the student is already in the list.
   Returns 1 if it couldn't allocate memory for the element.
   Returns 0 if it successfully initialized the list.
*/
int listAdd(StudentBucket *bucket, Student *student) {
    StudentList *previous = listFindPosition(bucket->list, student);

    if(previous != bucket->list && previous->student->id == student->id) {
        return 2;
    }

    StudentList *element = (StudentList *) malloc(sizeof(StudentList));
    if(element == NULL) {
        return 1;
    } 

    element->student = student;
    element->prev = previous;
    element->next = previous->next;

    previous->next->prev = element;
    previous->next = element;
    bucket->size++;
    return 0;
}


/* Finds the student inside the given list and removes them.

   Returns 1 if it couldn't find the student.
   Returns 0 if it successfully removed the student.
*/
int listRemove(StudentBucket *bucket, Student *student) {
    StudentList *element = listFind(bucket->list, student);

    if(element == NULL) {
        return 1;
    }

    element->prev->next = element->next;
    element->next->prev = element->prev;
    free(element);
    bucket->size--;

    if(bucket->size == 0) {
        free(bucket->list->student);
        free(bucket->list);
    }
    return 0;
}

/* Finds the correct position that a new student should be placed in.

   Returns a pointer to the student in the list that the new student should be placed after.
*/
StudentList *listFindPosition(StudentList *list, Student *student) {
    strcpy(list->student->name.lastName, student->name.lastName);
    list->student->id = student->id;
    StudentList *element;

    for(element = list->next; 
        strcmp(element->student->name.lastName, student->name.lastName) < 0;
        element = element->next);

    if(element == list || strcmp(element->student->name.lastName, student->name.lastName) > 0) {
        strcpy(list->student->name.lastName, "\0");
        list->student->id = 0;
        return element->prev;
    }

    for(; strcmp(element->student->name.lastName, student->name.lastName) == 0; element = element->next) {
        if(element->student->id >= student->id) {
            break;
        }
    }
    
    strcpy(list->student->name.lastName, "\0");
    list->student->id = 0;
    return element->prev;
}

/* Finds the student with the given last name and id inside the given list.

   Returns a pointer to the element of a student list
   that contains the student with the given last name and id.
   Returns NULL if it couldn't find a student with the given last name and id.
*/
StudentList *listFind(StudentList *list, Student *student) {
    StudentList *students = listFindAll(list, student->name.lastName, NULL);

    if(students == NULL) {
        return NULL;
    }

    for(StudentList *element = students; 
        strcmp(element->student->name.lastName, student->name.lastName) == 0;
        element = element->next) {
            if(element->student->id == student->id) {
                return element;
            }
    }

    return NULL;
}

/* Finds all the students with the given last name inside the given list.

   Returns a pointer to the element of a student list
   that contains the first student with the given last name.
   Returns NULL if it couldn't find a student with the given last name.
*/
StudentList *listFindAll(StudentList *list, char *lastName, unsigned long int *comparisons) {
    strcpy(list->student->name.lastName, lastName);
    StudentList *element;

    for(element = list->next;
        strcmp(element->student->name.lastName, lastName) < 0;
        element = element->next) {
            if(comparisons != NULL) {
                *comparisons += 1;
            }
    }
    strcpy(list->student->name.lastName, "\0");

    if(comparisons != NULL) {
        *comparisons += 1;
    }
    if(element == list || strcmp(element->student->name.lastName, lastName) > 0) {
        return NULL;
    }
    return element;
}

// Clears the list from the given bucket. 
void listClear(StudentBucket *bucket) {
    if(bucket->size > 0) {
        StudentList *list = bucket->list;

        StudentList *next;
        for(StudentList *element = list->next; element != list; element = next) {
            next = element->next;
            free(element);
        }
        free(list->student);
        free(list);
    }
}

/* Finds all students with the given last name inside the hash table and
   prints info about them.

   Returns 1 if a student with the given last name doesn't exist.
   Returns 0 if it successfully printed all the students. 
*/
int findByName(Database *db, char *lastName, unsigned long int *comparisons) {
    *comparisons = 0;
    StudentList *students = tbFind(db, lastName, comparisons);
    
    if(students == NULL) {
        return 1;
    }

    printf("\nN-OK %s\n", lastName);
    StudentList *element = students;
    do {
        *comparisons += 1;
        Student *student = element->student;
        printf("%s %lu %hi\n", student->name.firstName, student->id, student->coursesFailed);
        element = element->next;
    } while(strcmp(element->student->name.lastName, lastName) == 0);
    return 0;
}

// Prints info about the hash table and its elements.
void printByName(Database db) {
    StudentTable *table = db.studentTable;

    printf("\n##\n");
    printf("%d %d %.2lf %d\n", table->totalBuckets, 
        table->totalElements, 
        (double) table->totalElements / table->totalBuckets, 
        table->totalBuckets > 0 ? table->buckets[table->largestBucketIndex]->size : 0);
    
    for(int i = 0; i < table->totalBuckets; i++) {
        StudentBucket *bucket = table->buckets[i];
        printf("%d %d", i, bucket->size);
        if(bucket->size > 0) {
            for(StudentList *element = bucket->list->next; element != bucket->list; element = element->next) {
                printf(" [ %ld %s %s %d ]", element->student->id, 
                    element->student->name.firstName, 
                    element->student->name.lastName, 
                    element->student->coursesFailed);
            }
        }
        printf("\n\n");
    }
}

/* Finds the index of a student in the database by the given ID.
   It uses binary search if the database is sorted or linear
   search if it's not sorted.

   Returns -1 if a student with the given ID doesn't exist.
   Returns the index of the student in the database if it exists.
*/
int findIndex(Database db, unsigned long int studentId, unsigned long int *comparisons) {
    if (db.sorted) {
        *comparisons = 0;
        return findWithBinary(db, studentId, comparisons, 0, db.totalStudents - 1);
    } else {
        *comparisons = 0;
        return findWithLinear(db, studentId, comparisons);
    }
}

/* Finds the index of a student in the database using linear search.

   Returns -1 if a student with the given ID doesn't exist.
   Returns the index of the student in the database if it exists.
*/
int findWithLinear(Database db, unsigned long studentId, unsigned long int *comparisons) {
    for (int i = 0; i < db.totalStudents; i++) {
        *comparisons += 1;
        if(db.students[i]->id == studentId) {
            return i;
        }
    }
    return -1;
}

/* Finds the index of a student in the database using binary search.
   (Used only when the database is sorted.)

   Returns -1 if a student with the given ID doesn't exist.
   Returns the index of the student in the database if it exists.
*/
int findWithBinary(Database db, unsigned long studentId, unsigned long int *comparisons, int start, int end) {
    if(db.totalStudents == 0) {
        return -1;
    }

    int middle = start + (end - start) / 2;
    int idAtMiddle = db.students[middle]->id;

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
    if(length >= NAMESIZE) {
        str[NAMESIZE - 1] = '\0';
        return 0;
    } else {
        return 1;
    }
}

//Returns the hash of the given string.
unsigned long int hash(char *str) {
    unsigned long int hash = 5381;
    int c;

    while((c = *str++)) {
        hash = ((hash << 5) + hash) + c;
    }

    return hash;
}