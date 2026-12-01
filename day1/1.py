with open("input.txt") as f:
    nums = [int(line.strip('\n')) for line in f.readlines() if len(line) > 1]



freq = {}
for num in nums:
    if num in freq:
        freq[num] += 1
    else:
        freq[num] = 1

sorted_freqs = [key for key, _ in sorted(freq.items(), key=lambda item: item[1])]
most_common  = sorted_freqs[-1] * sorted_freqs[-2] * sorted_freqs[-3]
least_common = sorted_freqs[0]  * sorted_freqs[1]  * sorted_freqs[2]
print(f"Most common:  {most_common}")
print(f"Least common: {least_common}")
