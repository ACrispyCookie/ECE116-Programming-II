def findnth(haystack, needle, n):
    parts= haystack.split(needle, n+1)
    if len(parts)<=n+1:
        return -1
    return len(haystack)-len(parts[-1])-len(needle)

file = open('input/names.100000_unsorted.txt', 'r')
lines = file.readlines()
for line in lines:
    print("n " + line[findnth(line, " ", 2) + 1 : findnth(line, " ", 3)])