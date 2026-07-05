#include <iostream>
#include <fstream>
#include <string>
#include <cstring>
#include <algorithm>
#include <vector>
#include <map>
#include <set>

using namespace std;

const char* DATA_FILE = "data.db";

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

class FileStorage {
private:
    FILE* file;
    map<string, set<pair<int, long>>> index;  // key -> (value, file_position)
    long next_pos;
    
    void load_index() {
        if (!file) return;
        fseek(file, 0, SEEK_END);
        long file_size = ftell(file);
        fseek(file, 0, SEEK_SET);
        
        next_pos = 0;
        while (next_pos < file_size) {
            Record rec;
            fseek(file, next_pos, SEEK_SET);
            if (fread(&rec, sizeof(Record), 1, file) != 1) break;
            if (rec.key[0] != '\0') {  // Valid record
                index[string(rec.key)].insert({rec.value, next_pos});
            }
            next_pos += sizeof(Record);
        }
    }
    
    void write_record(const Record& rec, long pos) {
        fseek(file, pos, SEEK_SET);
        fwrite(&rec, sizeof(Record), 1, file);
        fflush(file);
    }
    
    Record read_record(long pos) {
        Record rec;
        fseek(file, pos, SEEK_SET);
        fread(&rec, sizeof(Record), 1, file);
        return rec;
    }
    
public:
    FileStorage() {
        file = fopen(DATA_FILE, "rb+");
        if (!file) {
            file = fopen(DATA_FILE, "wb+");
        }
        if (file) {
            load_index();
        }
    }
    
    ~FileStorage() {
        if (file) {
            fclose(file);
        }
    }
    
    void insert(const string& key, int value) {
        // Check if already exists
        bool exists = false;
        if (index.count(key)) {
            for (auto& p : index[key]) {
                if (p.first == value) {
                    exists = true;
                    break;
                }
            }
        }
        if (exists) return;
        
        // Write new record
        Record rec(key, value);
        long pos = next_pos;
        write_record(rec, pos);
        index[key].insert({value, pos});
        next_pos += sizeof(Record);
    }
    
    void remove(const string& key, int value) {
        if (!index.count(key)) return;
        
        auto& positions = index[key];
        long pos_to_remove = -1;
        
        for (auto it = positions.begin(); it != positions.end(); ++it) {
            if (it->first == value) {
                pos_to_remove = it->second;
                positions.erase(it);
                break;
            }
        }
        
        if (pos_to_remove >= 0) {
            // Mark record as deleted (set key[0] = 0)
            Record rec;
            memset(&rec, 0, sizeof(Record));
            write_record(rec, pos_to_remove);
        }
        
        if (positions.empty()) {
            index.erase(key);
        }
    }
    
    vector<int> find(const string& key) {
        vector<int> result;
        
        if (!index.count(key)) return result;
        
        for (auto& p : index[key]) {
            result.push_back(p.first);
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
