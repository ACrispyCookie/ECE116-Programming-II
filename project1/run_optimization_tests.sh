all=0
if [ $# -eq 0 ]
then
        echo "Please provide at least one argument"
        exit 1
elif [ "$1" != "a" ] && [ "$1" != "q" ] && [ "$1" != "i" ]
then
        echo "Please provide a valid option: a, q, i"
elif [ "$1" = "a" ]
then
	all=1
fi
gcc -Wall -fsanitize=address -fsanitize=leak -g ./src/project1-with-times.c -o project1-with-times

tests=("names.1000_" "names.10000_" "names.100000_")
all_sorts=("q" "i")
if [ $all -eq 1 ]
then 
	for sort_type in ${all_sorts[@]}
	do
		[[ "$sort_type" = "q" ]] && out="quick" || out="insertion"
		for test in ${tests[@]}
		do
		echo "Running test ${test}sorted.txt with $out sort"
		./project1-with-times 250 250 $sort_type < ./optimization/input/${test}sorted.txt > /dev/null 2> ./optimization/output/$out/${test}sorted.txt
		echo "Running test ${test}sorted_reverse.txt with $out sort"
		./project1-with-times 250 250 $sort_type < ./optimization/input/${test}sorted_reverse.txt > /dev/null 2> ./optimization/output/$out/${test}sorted_reverse.txt
		echo "Running test ${test}unsorted.txt with $out sort"
		./project1-with-times 250 250 $sort_type < ./optimization/input/${test}unsorted.txt > /dev/null 2> ./optimization/output/$out/${test}unsorted.txt
		done
	done
else
	for test in ${tests[@]}
	do
		[[ "$1" = "q" ]] && out="quick" || out="insertion"
		echo "Running test ${test}sorted.txt with $out sort"
		./project1-with-times 250 250 $1 < ./optimization/input/${test}sorted.txt > /dev/null 2> ./optimization/output/$out/${test}sorted.txt
		echo "Running test ${test}sorted_reverse.txt with $out sort"
		./project1-with-times 250 250 $1 < ./optimization/input/${test}sorted_reverse.txt > /dev/null 2> ./optimization/output/$out/${test}sorted_reverse.txt
		echo "Running test ${test}unsorted.txt with $out sort"
		./project1-with-times 250 250 $1 < ./optimization/input/${test}unsorted.txt > /dev/null 2> ./optimization/output/$out/${test}unsorted.txt
	done
fi
