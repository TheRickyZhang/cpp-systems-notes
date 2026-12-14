# Goal:
Have a set that supports:
O(1) worst-case insertion, deletion, query
O(active) iterate all elements

Sparse set uniquely meets these requirements under a bounded item range, and also provides:
O(1) empty all elements

# Idea
Start with a boolean array, where x present <-> index x = true
To iterate elements effectively, create second dense array for present elements, and store size separately. Upgrade our boolean array with corresponding index in size.

Insert -> push in dense, increment size
Query -> If index >= size or dense value != x, return false
Remove -> If present, swap dense value with dense back while updating index of dense back, decrement size

Iterate -> just iterate over dense array
Empty all elements -> set size to 0

# Note
Sparse = having separate dense array only pays off if items are sparse. Otherwise use bitset.

Used a lot in game engines.

Wikipedia doesn't have article on this data structure - could add in future!
