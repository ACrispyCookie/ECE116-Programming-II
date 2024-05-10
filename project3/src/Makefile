project3: project3.o objdb.o
			gcc -Wall -g -fsanitize=address project3.o objdb.o -o project3

project3.o: project3.c objdb.h
			gcc -Wall -g -fsanitize=address -c project3.c

objdb.o: objdb.c objdb.h
			gcc -Wall -g -fsanitize=address -c objdb.c
