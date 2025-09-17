// Project Identifier: 40FB54C86566B9DDEAB902CC80E8CE85C1C62AAD

#include <getopt.h>
#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <deque>
#include <cstdint>
using namespace std;


// Options struct to store all command line settings
struct Options {
    bool verbose = false;
    bool stats = false;
    bool showPath = false;
    char pathFormat = '\0';  // 'M' for map, 'L' for list
    string captainContainer = "STACK";  // Default is stack
    string firstMateContainer = "QUEUE"; // Default is queue
    string huntOrder = "NESW";  // Default hunt order
};

const char WATER = '.';
const char LAND = 'o';
const char IMPASSABLE = '#';
const char START = '@';
const char TREASURE = '$';


uint32_t treasureX = 0;
uint32_t treasureY = 0;
bool foundTreasure = false;
uint32_t waterLocations = 0;
uint32_t landLocations = 0;
uint32_t wentAshore = 0;


// Validate hunt order string
bool isValidHuntOrder(const string& order) {
    if (order.length() != 4) return false;
    
    // Create a sorted copy of the string
    string sorted = order;
    sort(sorted.begin(), sorted.end());
    
    // Check if it equals "ENSW" (directions in sorted order)
    return sorted == "ENSW";
}
// Parse command line arguments
void getMode(int argc, char* argv[], Options& options) {
    opterr = false; // Let us handle all error output
    int choice;
    int index = 0;
    bool pathSpecified = false;  // Track if --show-path was already specified

    option long_options[] = {
        {"help", no_argument, nullptr, 'h'},
        {"verbose", no_argument, nullptr, 'v'},
        {"stats", no_argument, nullptr, 's'},
        {"show-path", required_argument, nullptr, 'p'},
        {"captain", required_argument, nullptr, 'c'},
        {"first-mate", required_argument, nullptr, 'f'},
        {"hunt-order", required_argument, nullptr, 'o'},
        {nullptr, 0, nullptr, '\0'}
    };

    

    while ((choice = getopt_long(argc, argv, "hvsp:c:f:o:h", long_options, &index)) != -1) {
        switch (choice) {
            case 'h':
                cout << "Usage: ./hunt [options] < inputfile\n"
                     << "Options:\n"
                     << "  --help, -h                : Print this help message\n"
                     << "  --captain, -c <container> : QUEUE|STACK for water navigation\n"
                     << "  --first-mate, -f <container> : QUEUE|STACK for land search\n"
                     << "  --hunt-order, -o <order>  : Four-character string using N,E,S,W\n"
                     << "  --verbose, -v            : Print verbose output\n"
                     << "  --stats, -s              : Display search statistics\n"
                     << "  --show-path, -p <M|L>    : Show path as map or location list\n";
                exit(0);

            case 'v':
                options.verbose = true;
                break;

            case 's':
                options.stats = true;
                break;

            case 'p':
                if (pathSpecified) {
                    cerr << "Specify --show-path only once\n";
                    exit(1);
                }
                if (string(optarg) != "M" && string(optarg) != "L") {
                    cerr << "Invalid argument to --show-path\n";
                    exit(1);
                }
                options.showPath = true;
                options.pathFormat = optarg[0];
                pathSpecified = true;
                break;

            case 'c':
                if (string(optarg) != "QUEUE" && string(optarg) != "STACK") {
                    cerr << "Invalid argument to --captain\n";
                    exit(1);
                }
                options.captainContainer = optarg;
                break;

            case 'f':
                if (string(optarg) != "QUEUE" && string(optarg) != "STACK") {
                    cerr << "Invalid argument to --first-mate\n";
                    exit(1);
                }
                options.firstMateContainer = optarg;
                break;

            case 'o':
                if (!isValidHuntOrder(optarg)) {
                    cerr << "Invalid argument to --hunt-order\n";
                    exit(1);
                }
                options.huntOrder = optarg;
                break;

            case '?':
            default:
                cerr << "Unknown option\n";
                exit(1);
        }
    }
}
void readFileFormat(char& format, uint32_t& size) {  // Better name, returns values we need
    string line;

    // Skip comments
    while (getline(cin, line) && line[0] == '#') {
        continue;
    }
    
    // Check format character (not whole line)
    format = line[0];  // Just take first character
    if (format != 'M' && format != 'L') {
        cerr << "Invalid map format\n";  // More specific error
        exit(1);
    }

    // Read size
    cin >> size;  // Use int instead of uint32_t for this case
    if (size < 2) {
        cerr << "Invalid map size\n";  // Add newline
        exit(1);
    }
}

struct Cell {
    char terrain = '.';        // Default to water
    char fromDir = '\0';      // Default to no direction
};
vector<pair<uint32_t, uint32_t>> PathL;
vector<vector<Cell>> map;
void MapMode(uint32_t size, uint32_t& startX, uint32_t& startY){
    // Initialize/resize the global map
    map.resize(size, vector<Cell>(size));
    string line;
    cin.ignore();

    bool hasStart = false;
    bool hasTreasure = false;

    for (uint32_t i = 0; i < size; ++i) {
        getline(cin, line);
        
        // Check if line has correct length
        if (line.length() != size) {
            cerr << "Invalid map input\n";
            exit(1);
        }

        // Read each character into map
        for (uint32_t j = 0; j < size; ++j) {
            char terrain = line[j];
            // Validate terrain type
            if (terrain != WATER && terrain != LAND && 
                terrain != IMPASSABLE && terrain != START && 
                terrain != TREASURE) {
                cerr << "Invalid terrain type\n";
                exit(1);
            }
            map[i][j].terrain = terrain;
            if (terrain == START) {
                hasStart = true;
                startX = i;
                startY = j;
            }
            if (terrain == TREASURE) hasTreasure = true;
            

        }
    }
        if (!hasStart) {
        cerr << "Map does not have a start location\n";
        exit(1);
    }
    if (!hasTreasure) {
        cerr << "Map does not have treasure\n";
        exit(1);
    }

}

void ListMode(uint32_t size, uint32_t& startX, uint32_t& startY) {
    map.resize(size, vector<Cell>(size));
    
    uint32_t row, col;
    char terrain;
    bool hasStart = false;
    bool hasTreasure = false;
    
    cin.ignore();  // Skip newline after size
    
    while (cin >> row >> col >> terrain) {
        if (row >= size || col >= size) {
            cerr << "Invalid coordinates in list mode input\n";
            exit(1);
        }
        
        if (terrain != WATER && terrain != LAND && 
            terrain != IMPASSABLE && terrain != START && 
            terrain != TREASURE) {
            cerr << "Invalid terrain type\n";
            exit(1);
        }
        
        map[row][col].terrain = terrain;
        if (terrain == START) {
                hasStart = true;
                startX = row;
                startY = col;
        }
        if (terrain == TREASURE) hasTreasure = true;
    }
    
    if (!hasStart) {
        cerr << "Map does not have a start location\n";
        exit(1);
    }
    if (!hasTreasure) {
        cerr << "Map does not have treasure\n";
        exit(1);
    }
}
bool firstMateSearch(uint32_t startX, uint32_t startY, const Options& options) {
   
   deque<pair<uint32_t, uint32_t>> container;
   container.push_back({startX, startY});
   
   while (!container.empty()) {
       uint32_t x, y;
       if (options.firstMateContainer == "STACK") {
           x = container.back().first;
           y = container.back().second;
           container.pop_back();
       } else {
           x = container.front().first;
           y = container.front().second;
           container.pop_front();
       }

       landLocations++;
       if (map[x][y].terrain == TREASURE) {
            treasureX = x;
            treasureY = y;
            foundTreasure = true;
            if (options.verbose) {
                cout << "Searching island... party found treasure at "
                     << x << "," << y << "." << "\n";
            }
            return true; 
        
        }

       for (char dir : options.huntOrder) {
           uint32_t newX = x, newY = y;
           switch(dir) {
               case 'N': if (newX > 0) newX--; break;
               case 'S': if (newX < map.size()-1) newX++; break;
               case 'W': if (newY > 0) newY--; break;
               case 'E': if (newY < map.size()-1) newY++; break;
           }
           
           if (newX >= map.size() || newY >= map.size() || 
               map[newX][newY].fromDir != '\0') continue;

           char terrain = map[newX][newY].terrain;
           if (terrain == TREASURE || terrain == LAND){
               // map[newX][newY].discovered = true;
               map[newX][newY].fromDir = dir;


           }
           if (terrain == TREASURE) {
               treasureX = newX;  // Add global variable for treasure location
               treasureY = newY;
               landLocations++;

               if (options.verbose) {
                   cout << "Searching island... party found treasure at " 
                        << newX << "," << newY << "." << "\n";
               }
               foundTreasure = true;
               return true;  // Found treasure, end search
           }
           
           if (terrain != LAND) continue;  // Only explore land
           
           container.push_back({newX, newY});
       }
   }
   
   if (options.verbose) {
       cout << "Searching island... party returned with no treasure." << "\n";
   }
   return false;
}
void captainSearch(uint32_t startX, uint32_t startY, const Options& options) {
    deque<pair<uint32_t, uint32_t>> container;
    container.push_back({startX, startY});
    
    if (options.verbose) {
        cout << "Treasure hunt started at: " << startX << "," << startY << "\n";
    }

    while (!container.empty()) {
        uint32_t x, y;
        if (options.captainContainer == "STACK") {
            x = container.back().first;
            y = container.back().second;
            container.pop_back();
        } else {
            x = container.front().first;
            y = container.front().second;
            container.pop_front();
        }

        waterLocations++;

        for (char dir : options.huntOrder) {
            uint32_t newX = x, newY = y;
            switch(dir) {
                case 'N': if (newX > 0) newX--; break;
                case 'S': if (newX < map.size()-1) newX++; break;
                case 'W': if (newY > 0) newY--; break;
                case 'E': if (newY < map.size()-1) newY++; break;
            }
            
            if (newX >= map.size() || newY >= map.size() || 
                map[newX][newY].fromDir != '\0') continue;

            char terrain = map[newX][newY].terrain;
            if (terrain == LAND || terrain == TREASURE) {
                wentAshore++;
                if (options.verbose) {
                    cout << "Went ashore at: " << newX << "," << newY << "\n";
                }
                map[newX][newY].fromDir = dir;
                if(firstMateSearch(newX, newY, options)){
                    return;
                }
                continue;
            }
            if (terrain != WATER) continue;
            
            map[newX][newY].fromDir = dir;
            container.push_back({newX, newY});
        }
    }
     if (options.verbose) {
        cout << "Treasure hunt failed" << "\n";
    }
    foundTreasure = false;  // Explicitly set to false when search ends without finding treasure
    return;
}

uint32_t calculatePathLength() {
    if (!foundTreasure) return 0;
    
    uint32_t length = 0;
    uint32_t currX = treasureX;
    uint32_t currY = treasureY;
    vector<pair<uint32_t,uint32_t>> tempPath;
    tempPath.push_back({currX, currY});
    while (map[currX][currY].terrain != START) {
        char dir = map[currX][currY].fromDir;
        switch(dir) {
            case 'N': currX++; break;  // Came from North, so go South
            case 'S': currX--; break;  // Came from South, so go North
            case 'E': currY--; break;  // Came from East, so go West
            case 'W': currY++; break;  // Came from West, so go East
        }
        tempPath.push_back({currX, currY});
        length++;
    }
      
    reverse(tempPath.begin(), tempPath.end());
    PathL = tempPath;
    return length;
}
void pathList(){
    cout << "Sail:\n";
    bool foundLand = false;
    for (const auto& p : PathL) {
        if ((!foundLand) && (map[p.first][p.second].terrain == LAND || map[p.first][p.second].terrain == TREASURE) ) {
            cout << "Search:\n"; 
            foundLand = true;
        }
        cout << p.first << "," << p.second << "\n";
    }
}
void showPathMap() {
   vector<vector<char>> pathMap(map.size(), vector<char>(map.size(), ' '));
   
   // Copy original terrain
   for (size_t i = 0; i < map.size(); i++) {
       for (size_t j = 0; j < map.size(); j++) {
           pathMap[i][j] = map[i][j].terrain;
       }
   }

   // Draw path with |, -, +
   for (size_t i = 0; i < PathL.size() - 1; i++) {
       uint32_t currX = PathL[i].first;
       uint32_t currY = PathL[i].second;
       uint32_t nextX = PathL[i + 1].first;
       // uint32_t nextY = PathL[i + 1].second;

       if (pathMap[currX][currY] != START) {
           if (currX == nextX) {
               pathMap[currX][currY] = '-';  // Horizontal
           } else {
               pathMap[currX][currY] = '|';  // Vertical
           }
       }

       // Add corner (+) where direction changes
       if (i > 0) {
           uint32_t prevX = PathL[i - 1].first;
           //uint32_t prevY = PathL[i - 1].second;
           if ((prevX == currX) != (nextX == currX)) {
               pathMap[currX][currY] = '+';
           }
       }
   }

   // Replace treasure with X
   pathMap[treasureX][treasureY] = 'X';

   // Print the map
   for (const auto& row : pathMap) {
       for (char cell : row) {
           cout << cell;
       }
       cout << "\n";
   }
}

int main(int argc, char* argv[]) {
    ios::sync_with_stdio(false);
    // Parse command line options
    Options options;
    getMode(argc, argv, options);
    char format;
    uint32_t size;
    readFileFormat(format, size);
    uint32_t startX, startY;
    if (format == 'M') {
        MapMode(size, startX, startY);
        
    }
    if (format == 'L') {
        ListMode(size, startX, startY);
        
    } 

    captainSearch(startX, startY, options);
    uint32_t pathLength = calculatePathLength();
    if (options.stats) {
       cout << "--- STATS ---\n"; 
       cout << "Starting location: " << startX << "," << startY << "\n";
       cout << "Water locations investigated: " << waterLocations << "\n";
       cout << "Land locations investigated: " << landLocations << "\n";
       cout << "Went ashore: " << wentAshore << "\n";
       if (foundTreasure) {
           
           cout << "Path length: " << pathLength << "\n";
           cout << "Treasure location: " << treasureX << "," << treasureY << "\n";
       }
       cout << "--- STATS ---\n";
   }
   if(options.showPath == true && options.pathFormat == 'L' && foundTreasure){
    pathList();
   }
   if (options.showPath && options.pathFormat == 'M' && foundTreasure) {
    showPathMap();
}

    if (foundTreasure) {
       cout << "Treasure found at " << treasureX << "," << treasureY << " with path length " << pathLength << ".\n";
    } else {
       cout << "No treasure found after investigating " << (waterLocations + landLocations) << " locations.\n";
    }

   return 0;
}

   
    
    


