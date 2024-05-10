#ifndef objdb_project3
#define objdb_project3

#define SIGNATURE 3771
#define SIGNATURE_SIZE sizeof(int)
#define BUFFER_SIZE 512
#define MAX_NAME_SIZE 255
#define OBJECT_NAME_SIZE sizeof(int)
#define DATA_SIZE sizeof(long int)

typedef struct {
    int nameSize;
    char objectName[MAX_NAME_SIZE + 1];
    long int dataSize;
} ObjectMetadata;

/*  Opens a database with the given filename.
    If the a file with this filename doesn't exist
    it is created and initialized.

    Returns the file descriptor if it succeeds.
    Returns -2 if the file is not a valid database.
    Returns -1 if an error occured.
*/
int openDb(char *filename);

/*  Closes an open database.

    Returns 0 if it succeeds.
    Returns -1 if an error occured.
*/
int closeDb(int fd);

/*  Finds objects inside the given database
    using the query "search" which can be
    either a name or "*" and saves their
    names in the given string array.

    Returns the count of results found on success.
    Returns -1 if an error occured.
*/
int searchObjects(int fd, char *search, char **results);

/*  Finds objects inside the given database
    which contain the substring "search" in their
    name and saves their names in the given 
    string array.

    Returns the count of results found on success.
    Returns -1 if an error occured.
*/
int searchObject(int fd, char *search, char **results);

/*  Saves the names of all the objects
    inside the given database.

    Returns the total objects in the database on success.
    Returns -1 if an error occured.
*/
int getAllObjects(int fd, char **results);

/*  Finds an object inside the given database
    with the name "toFind" and moves the file 
    offset of the database to the start of the
    object's metadata.

    Returns 0 if an object was found.
    Returns 1 if an object couldn't be found.
    Returns -1 if an error occured.
*/
int findObject(int fd, char *toFind);

/*  Imports a file into the given database.
    Reads the file with the name "file",
    and saves a new object with the name "name".

    Returns 0 on success.
    Returns 1 if an object with that name already exists.
    Returns -1 if an error occured.
*/
int importObject(int fdToWrite, char *filename, char *objectName);

/*  Exports an object from the database into a file.
    Reads the object from the database and copies
    its contents to a new file named "filename".

    Returns 0 on success.
    Returns 1 if an object with that name doesn't exist.
    Returns -1 if an error occured.
*/
int exportObject(int fdToRead, char *objectName, char *filename);

/*  Removes and object from the database.

    Returns 0 on success.
    Returns 1 if an object with that name doesn't exist.
    Returns -1 if an error occured.
*/
int removeObject(int fd, char *objectName);

/*  Reads the metadata for the object
    at the position of the current file offset
    and saves it in the given "metadata" struct.
    File offset must be set correctly before calling this function.
    The data can be skipped by setting skipData to 1.

    Returns the count of bytes that it read/skipped.
    Returns -1 if an error occured.
*/
int readNextObjectMeta(int fd, ObjectMetadata *metadata, int skipData);

//  Returns the total objects inside the given database.
int getTotalObjects(int fd);

/*  Copies the amount of bytes given from the file
    "fdToRead" to the file "fdToWrite".

    Returns 0 on success.
    Returns -1 if an error occured.
*/
int copyBytes(int fdToRead, int fdToWrite, int count);

// Returns the size of the file given.
int getTotalBytes(int fd);

/*  Saves the metadata of a new object inside
    the database given.

    Returns 0 on success.
    Returns -1 if an error occured.
*/
int saveNewMetadata(int fd, ObjectMetadata metadata);

/*  Reads "count" bytes from the file "fd" and
    saves it in the buffer "buf". It is guaranteed
    to read "count" bytes or less if it reaches the 
    end of file.

    Returns the total bytes read.
    Returns -1 if an error occured.
*/
int readSafe(int fd, void *buf, size_t count);

/*  Writes "count" bytes to the file "fd" from
    the buffer "buf". It is guaranteed to write
    "count" bytes or less if it reaches the end
    of the buffer.

    Returns the total bytes written.
    Returns -1 if an error occured.
*/
int writeSafe(int fd, void *buf, size_t count);

/*  Shifts the bytes of the file "fd",
    "bytesToRemove" bytes to the left starting
    at position "from".

    Returns 0 on success.
    Returns -1 if an error occured.
*/
int shiftBytesLeft(int fd, int from, int bytesToRemove);

#endif