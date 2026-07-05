#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <algorithm>
#include <vector>

using namespace std;

const char* DATA_FILE = "data.db";
const int BLOCK_SIZE = 4096;
const int MAX_RECORDS_PER_BLOCK = 60;

struct Record {
    char key[65];
    int value;
    
    Record() : value(0) {
        memset(key, 0, sizeof(key));
    }
    
    Record(const string& k, int v) : value(v) {
        memset(key, 0, sizeof(key));
        strncpy(key, k.c_str(), 64);
    }
    
    bool operator<(const Record& other) const {
        int cmp = strcmp(key, other.key);
        if (cmp != 0) return cmp < 0;
        return value < other.value;
    }
    
    bool operator==(const Record& other) const {
        return strcmp(key, other.key) == 0 && value == other.value;
    }
};

struct Block {
    int count;
    Record records[MAX_RECORDS_PER_BLOCK];
    long next_block;
    
    Block() : count(0), next_block(-1) {}
};

class FileStorage {
private:
    fstream file;
    long first_block;
    
    long allocate_block() {
        file.seekg(0, ios::end);
        long pos = file.tellg();
        Block block;
        file.write((char*)&block, sizeof(Block));
        file.flush();
        return pos;
    }
    
    void write_block(long pos, const Block& block) {
        file.seekp(pos);
        file.write((char*)&block, sizeof(Block));
        file.flush();
    }
    
    Block read_block(long pos) {
        Block block;
        file.seekg(pos);
        file.read((char*)&block, sizeof(Block));
        return block;
    }
    
    void write_header() {
        file.seekp(0);
        file.write((char*)&first_block, sizeof(long));
        file.flush();
    }
    
    void read_header() {
        file.seekg(0);
        if (file.read((char*)&first_block, sizeof(long)).gcount() != sizeof(long)) {
            first_block = -1;
        }
    }
    
public:
    FileStorage() {
        bool exists = ifstream(DATA_FILE).good();
        
        if (exists) {
            file.open(DATA_FILE, ios::in | ios::out | ios::binary);
            read_header();
        } else {
            file.open(DATA_FILE, ios::out | ios::binary);
            file.close();
            file.open(DATA_FILE, ios::in | ios::out | ios::binary);
            first_block = -1;
            write_header();
        }
    }
    
    ~FileStorage() {
        if (file.is_open()) {
            file.close();
        }
    }
    
    void insert(const string& key, int value) {
        Record rec(key, value);
        
        if (first_block == -1) {
            first_block = sizeof(long);
            Block block;
            block.count = 1;
            block.records[0] = rec;
            write_block(first_block, block);
            write_header();
            return;
        }
        
        long current_pos = first_block;
        long prev_pos = -1;
        
        while (current_pos != -1) {
            Block block = read_block(current_pos);
            
            // Check if record already exists
            for (int i = 0; i < block.count; i++) {
                if (block.records[i] == rec) {
                    return; // Duplicate, don't insert
                }
            }
            
            // Find insertion position
            int insert_pos = 0;
            while (insert_pos < block.count && block.records[insert_pos] < rec) {
                insert_pos++;
            }
            
            // If we should insert in this block
            if (insert_pos < block.count || block.next_block == -1) {
                if (block.count < MAX_RECORDS_PER_BLOCK) {
                    // Insert in current block
                    for (int i = block.count; i > insert_pos; i--) {
                        block.records[i] = block.records[i-1];
                    }
                    block.records[insert_pos] = rec;
                    block.count++;
                    write_block(current_pos, block);
                    return;
                } else {
                    // Block is full, split
                    Block new_block;
                    int mid = MAX_RECORDS_PER_BLOCK / 2;
                    
                    // Move second half to new block
                    for (int i = mid; i < block.count; i++) {
                        new_block.records[i - mid] = block.records[i];
                        new_block.count++;
                    }
                    block.count = mid;
                    
                    long new_pos = allocate_block();
                    new_block.next_block = block.next_block;
                    block.next_block = new_pos;
                    
                    write_block(current_pos, block);
                    write_block(new_pos, new_block);
                    
                    // Retry insertion
                    insert(key, value);
                    return;
                }
            }
            
            prev_pos = current_pos;
            current_pos = block.next_block;
        }
    }
    
    void remove(const string& key, int value) {
        if (first_block == -1) return;
        
        Record rec(key, value);
        long current_pos = first_block;
        
        while (current_pos != -1) {
            Block block = read_block(current_pos);
            
            for (int i = 0; i < block.count; i++) {
                if (block.records[i] == rec) {
                    // Found it, remove
                    for (int j = i; j < block.count - 1; j++) {
                        block.records[j] = block.records[j + 1];
                    }
                    block.count--;
                    write_block(current_pos, block);
                    return;
                }
            }
            
            current_pos = block.next_block;
        }
    }
    
    vector<int> find(const string& key) {
        vector<int> result;
        
        if (first_block == -1) return result;
        
        long current_pos = first_block;
        
        while (current_pos != -1) {
            Block block = read_block(current_pos);
            
            for (int i = 0; i < block.count; i++) {
                if (strcmp(block.records[i].key, key.c_str()) == 0) {
                    result.push_back(block.records[i].value);
                }
            }
            
            current_pos = block.next_block;
        }
        
        sort(result.begin(), result.end());
        return result;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    FileStorage storage;
    
    int n;
    cin >> n;
    
    for (int i = 0; i < n; i++) {
        string cmd;
        cin >> cmd;
        
        if (cmd == "insert") {
            string key;
            int value;
            cin >> key >> value;
            storage.insert(key, value);
        } else if (cmd == "delete") {
            string key;
            int value;
            cin >> key >> value;
            storage.remove(key, value);
        } else if (cmd == "find") {
            string key;
            cin >> key;
            vector<int> result = storage.find(key);
            
            if (result.empty()) {
                cout << "null\n";
            } else {
                for (size_t j = 0; j < result.size(); j++) {
                    if (j > 0) cout << " ";
                    cout << result[j];
                }
                cout << "\n";
            }
        }
    }
    
    return 0;
}
