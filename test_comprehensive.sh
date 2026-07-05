#!/bin/bash

echo "Running comprehensive tests..."

# Test 1: Sample from README
echo "Test 1: Sample input..."
rm -f data.db
cat << 'EOF' | ./code > /tmp/test1.out
8
insert FlowersForAlgernon 1966
insert CppPrimer 2012
insert Dune 2021
insert CppPrimer 2001
find CppPrimer
find Java
delete Dune 2021
find Dune
EOF

expected="2001 2012
null
null"
actual=$(cat /tmp/test1.out)
if [ "$actual" = "$expected" ]; then
    echo "✓ Test 1 passed"
else
    echo "✗ Test 1 failed"
    echo "Expected: $expected"
    echo "Actual: $actual"
fi

# Test 2: Persistence
echo "Test 2: Persistence..."
rm -f data.db
echo "3
insert key1 100
insert key2 200
find key1" | ./code > /tmp/test2a.out
echo "2
find key1
find key2" | ./code > /tmp/test2b.out

if grep -q "100" /tmp/test2a.out && grep -q "100" /tmp/test2b.out && grep -q "200" /tmp/test2b.out; then
    echo "✓ Test 2 passed"
else
    echo "✗ Test 2 failed"
fi

# Test 3: Large dataset
echo "Test 3: Performance (10k operations)..."
rm -f data.db
python3 << 'EOPY' | timeout 5 ./code > /dev/null
commands = [str(10000)]
for i in range(8000):
    print(f"insert key{i%100} {i}")
for i in range(1000):
    print(f"find key{i%100}")
for i in range(1000):
    print(f"delete key{i%100} {i}")
print('\n'.join(commands))
EOPY

if [ $? -eq 0 ]; then
    echo "✓ Test 3 passed"
else
    echo "✗ Test 3 failed (timeout or error)"
fi

echo "All tests completed!"
