if [ $# -eq 0 ]
then
	echo "Please provide at least one argument"
	exit 1
elif [ "$1" = "a" ]
then
	tests=("2a" "2d" "3a" "3b" "4a" "4c" "5b" "5c" "6b" "6d" "7b" "8b" "8c")
else
	for i in {1..$#}
	do
		tests=("$@")
	done
fi
mkdir -p output
gcc -Wall -fsanitize=address -fsanitize=leak -g ./project1.c -o project1
for test in ${tests[@]}
do
	echo "Running test $test"
	read line < ./project1_tests/args$test
	./project1 $line < ./project1_tests/in$test > ./output/out$test
done

for test in ${tests[@]}
do
	echo "Testing $test against given output"
	diff ./project1_tests/out$test ./output/out$test
done
