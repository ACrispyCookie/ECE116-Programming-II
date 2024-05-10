if [ $# -eq 0 ]
then
        echo "Please provide at least one argument"
        exit 1
elif [ "$1" = "a" ]
then
        tests=("A" "B" "C")
else
        for i in {1..$#}
        do
                tests=("$@")
        done
fi
gcc -Wall -fsanitize=address -fsanitize=leak -g ./src/project2.c -o project2
for test in ${tests[@]}
do
	echo "Running test $test"
	read line < ./tests/args$test
	./project2 $line < ./tests/in$test > ./output/out$test 2> ./output/err$test
done

for test in ${tests[@]}
do
	echo "Testing $test against given output"
	diff ./tests/out$test ./output/out$test
done
