#include <iostream>
#include <vector>
#include <queue>
#include <unordered_set>
#include <algorithm>
#include <chrono>
#include <cmath>

using namespace std;

// Goal state of the 8-puzzle
vector<vector<int>> goalState = {
        {1, 2, 3},
        {8, 0, 4},
        {7, 6, 5}  // 0 represents the blank tile
};
// Added search metrics to collect
struct SearchMetrics {
    double executionTime;  // ET
    int nodesGenerated;    // NG
    int nodesExpanded;     // NE
    int depth;             // D
    double branchingFactor;// b*
};
// Heuristic function chosen by user
int heuristicOpt;

// Structure to represent a state of the puzzle
struct PuzzleState {
    vector<vector<int>> board;
    int g;  // Cost to reach this state
    int h;  // Heuristic estimate
    int blankRow, blankCol;
    PuzzleState* parent;

    PuzzleState(vector<vector<int>> b, int g_val, int h_val, int row, int col, PuzzleState* p = nullptr)
            : board(b), g(g_val), h(h_val), blankRow(row), blankCol(col), parent(p) {}

    // Calculate f(n) = g(n) + h(n)
    int f() const {
        return g + h;
    }

    // Comparator for priority queue
    bool operator<(const PuzzleState& other) const {
        return f() > other.f();
    }
};

// Check if the current board state is the goal
bool isGoal(const vector<vector<int>>& board) {
    return board == goalState;
}

int heuristic1(vector<vector<int>>& current, vector<vector<int>>& goal) {
    int totalCost = 0;

    // Lookup table for goal positions [value] = {row, col}
    vector<pair<int, int>> goalPositions(9); // 0-8 positions
    for(int i = 0; i < 3; i++) {
        for(int j = 0; j < 3; j++) {
            goalPositions[goal[i][j]] = {i, j};
        }
    }

    for(int i = 0; i < 3; i++) {
        for(int j = 0; j < 3; j++) {
            if(current[i][j] != 0) {  // Skip empty tile
                auto [gi, gj] = goalPositions[current[i][j]];

                // Manhattan distance
                int distance = abs(i - gi) + abs(j - gj);
                int tileCost = distance;

                // Penalties and weights
                if(distance > 1) {
                    tileCost *= 2;  // Stronger penalty for tiles far from goal
                }

                // Linear conflict: if two tiles are in the same row/column
                // but in reverse order relative to their goal positions
                for(int k = 0; k < 3; k++) {
                    if(current[i][k] != 0 && k != j) {  // Same row
                        auto [gi2, gj2] = goalPositions[current[i][k]];
                        if(gi2 == gi && ((j < k && gj > gj2) || (j > k && gj < gj2))) {
                            tileCost += 2;  // Linear conflict in row
                        }
                    }
                    if(current[k][j] != 0 && k != i) {  // Same column
                        auto [gi2, gj2] = goalPositions[current[k][j]];
                        if(gj2 == gj && ((i < k && gi > gi2) || (i > k && gi < gi2))) {
                            tileCost += 2;  // Linear conflict in column
                        }
                    }
                }

                totalCost += tileCost;
            }
        }
    }

    return totalCost;
}

int heuristic2(vector<vector<int>>& current, vector<vector<int>>& goal) {
    int cost = 0;

    // Count misplaced tiles
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (current[i][j] != 0 && current[i][j] != goal[i][j]) {
                cost += 2;  // Basic penalty for misplaced tile (adjusted from 1)

                // Additional penalty for specific misplacements
                if ((i == 1 && j == 1) && current[i][j] != goal[i][j]) {
                    cost += 3;  // Higher penalty for center misplacement
                }

                if (((i == 0 || i == 2) && (j == 0 || j == 2)) && current[i][j] != goal[i][j]) {
                    cost += 2;  // Increased penalty for edge misplacement
                }

                // New: Penalty for tiles closer to their goal but not quite there
                if (abs(i - 1) + abs(j - 1) == 1) {
                    cost += 1;  // Small penalty for being near the correct position but incorrect
                }
            }
        }
    }

    // Return the final heuristic cost
    return cost;
}

int heuristic3(const vector<vector<int>>& current, const vector<vector<int>>& goal) {
    int cost = 0;
    int n = current.size();

    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            if (current[i][j] != 0) { // Skip empty tile
                for (int gi = 0; gi < n; gi++) {
                    for (int gj = 0; gj < n; gj++) {
                        if (goal[gi][gj] == current[i][j]) {
                            // Euclidean distance
                            int dx = i - gi;
                            int dy = j - gj;
                            int euclideanCost = sqrt(dx * dx + dy * dy);

                            // Penalty for moving against optimal direction
                            int penalty = (i > gi || j > gj) ? 2 : 0;

                            cost += euclideanCost + penalty;
                        }
                    }
                }
            }
        }
    }
    return cost;
}

int heuristic4(vector<vector<int>>& current, vector<vector<int>>& goal) {
    int cost = 0;

    cout << endl;
    cout << "Current State  ||  Goal State" << endl;
    cout << "   =========         =========" << endl;
    cout << "   | "<< current[0][0] << " " << current[0][1] << " " << current[0][2] << " |         | 1 2 3 |" << endl;
    cout << "   | "<< current[1][0] << " " << current[1][1] << " " << current[1][2] << " |         | 8 0 4 |" << endl;
    cout << "   | "<< current[2][0] << " " << current[2][1] << " " << current[2][2] << " |         | 7 6 5 |" << endl;
    cout << "   =========         =========" << endl;

    for(int i = 0; i < 3; i++) {
        for(int j = 0; j < 3; j++) {

            cout << "     CV " << current[i][j] << " GV " << goal[i][j] << ": ";
            if(current[i][j] == goal[i][j]) {
                cout << "Cost + 0" << endl;
                cost += 0;
            }
            else if (i == 0 && j == 0 && (current[i][j] == goal[i][j+1] ||
                                          current[i][j] == goal[i+1][j] )) {

                cout << "Cost + 1" << endl;
                cost += 1;
            }
            else if (i == 0 && j == 1 && (current[i][j] == goal[i][j+1] ||
                                          current[i][j] == goal[i+1][j] ||
                                          current[i][j] == goal[i][j-1] )) {

                cout << "Cost + 1" << endl;
                cost += 1;
            }
            else if (i == 0 && j == 2 && (current[i][j] == goal[i+1][j] ||
                                          current[i][j] == goal[i][j-1] )) {

                cout << "Cost + 1" << endl;
                cost += 1;
            }
            else if (i == 1 && j == 0 && (current[i][j] == goal[i][j+1] ||
                                          current[i][j] == goal[i+1][j] ||
                                          current[i][j] == goal[i-1][j])) {

                cout << "Cost + 1" << endl;
                cost += 1;
            }
            else if (i == 1 && j == 1 && (current[i][j] == goal[i][j+1] ||
                                          current[i][j] == goal[i+1][j] ||
                                          current[i][j] == goal[i][j-1] ||
                                          current[i][j] == goal[i-1][j])) {

                cout << "Cost + 1" << endl;
                cost += 1;
            }
            else if (i == 1 && j == 2 && (current[i][j] == goal[i+1][j] ||
                                          current[i][j] == goal[i][j-1] ||
                                          current[i][j] == goal[i-1][j])) {
                cout << "Cost + 1" << endl;
                cost += 1;
            }

            else if (i == 2 && j == 0 && (current[i][j] == goal[i][j+1] ||
                                          current[i][j] == goal[i-1][j])) {

                cout << "Cost + 1" << endl;
                cost += 1;
            }
            else if (i == 2 && j == 1 && (current[i][j] == goal[i][j+1] ||
                                          current[i][j] == goal[i][j-1] ||
                                          current[i][j] == goal[i-1][j])) {

                cout << "Cost + 1" << endl;
                cost += 1;
            }
            else if (i == 2 && j == 2 && (current[i][j] == goal[i][j-1] ||
                                          current[i][j] == goal[i-1][j])) {

                cout << "Cost + 1" << endl;
                cost += 1;
            }
            else {
                cout << "Cost + 10" << endl;
                cost += 10;
            }
        }
    }
    cout << "     *********************" << endl;
    cout << "         Total cost: " << cost << endl;
    return cost;
}

int heuristic5(vector<vector<int>>& current, vector<vector<int>>& goal) {

    int cost = 0;

    cout << endl;
    cout << "Current State  ||  Goal State" << endl;
    cout << "   =========         =========" << endl;
    cout << "   | "<< current[0][0] << " " << current[0][1] << " " << current[0][2] << " |         | 1 2 3 |" << endl;
    cout << "   | "<< current[1][0] << " " << current[1][1] << " " << current[1][2] << " |         | 8 0 4 |" << endl;
    cout << "   | "<< current[2][0] << " " << current[2][1] << " " << current[2][2] << " |         | 7 6 5 |" << endl;
    cout << "   =========         =========" << endl;

    for(int i = 0; i < 3; i++) {
        for(int j = 0; j < 3; j++) {

            cout << "     CV " << current[i][j] << " GV " << goal[i][j] << ": ";
            if(current[i][j] == goal[i][j]) {
                cout << "Cost + 0" << endl;
                cost += 0;
            }
            else if ((j == 0 && (current[i][j] == goal[i][j + 2])) ||
                     (j == 2 && (current[i][j] == goal[i][j - 2]))) {
                cout << "Cost + 2" << endl;
                cost += 2;
            }
            else if ((j < 2 && (current[i][j] == goal[i][j + 1])) ||
                     (j > 0 && (current[i][j] == goal[i][j - 1]))) {
                cout << "Cost + 1" << endl;
                cost += 1;
            }
            else {
                cout << "Cost + 10" << endl;
                cost += 10;
            }
        }
    }
    cout << "     *********************" << endl;
    cout << "         Total cost: " << cost << endl;
    return cost;
}

// Generate child states
vector<PuzzleState> generateChildren(PuzzleState* state) {
    vector<PuzzleState> children;
    int directions[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}}; // up, down, left, right

    for (auto& dir : directions) {
        int newRow = state->blankRow + dir[0];
        int newCol = state->blankCol + dir[1];
        if (newRow >= 0 && newRow < 3 && newCol >= 0 && newCol < 3) {
            vector<vector<int>> newBoard = state->board;
            swap(newBoard[state->blankRow][state->blankCol], newBoard[newRow][newCol]);
            // Added to generate based on chosen heuristic
            int h;
            switch(heuristicOpt) {
                case 1:
                    // Call heuristic option 1:
                    // Heuristic implemented by Jamie Cantu to use a modified
                    // version of the Manhattan distance method
                    h = heuristic1(newBoard, goalState);
                    break;
                case 2:

                    // Call heuristic option 2: h =
                    // Heuristic implemented by Tayha Schneider to use a modified
                    // gives higher penalty for center misplacement, middle penalty for edge misplacement,
                    // and lowest penalty if next to goal state
                    h = heuristic2(newBoard, goalState);
                    break;
                case 3:
                    // Call heuristic option 3: h =
                    // Heuristic implemented by Tayha Schneider
                    // uses the euclidean distance to uniquely distribute points
                    h = heuristic3(newBoard, goalState);
                    break;
                case 4:
                    // Call heuristic option 4: h =
                    h = heuristic4(newBoard, goalState);
                    break;
                case 5:
                    // Call heuristic option 5: h =
                    h = heuristic5(newBoard, goalState);
                    break;
            }
            children.push_back(PuzzleState(newBoard, state->g + 1, h, newRow, newCol, state));
        }
    }
    return children;
}

// Convert board to a string
string boardToString(const vector<vector<int>>& board) {
    string s;
    for (const auto& row : board) {
        for (int cell : row) {
            s += to_string(cell) + ",";
        }
    }
    return s;
}

// A* Search
// updated to include h and Search Metrics as parameters
bool aStarSearch(vector<vector<int>> startState, int h, SearchMetrics& metrics) {
    // Start timing
    auto startTime = chrono::high_resolution_clock::now();

    int startRow, startCol;

    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (startState[i][j] == 0) {
                startRow = i;
                startCol = j;
                break;
            }
        }
    }

    priority_queue<PuzzleState> open;
    unordered_set<string> closed;

    PuzzleState* startNode = new PuzzleState(startState, 0, h, startRow, startCol);
    metrics.nodesGenerated = 1;  // Count the start node
    metrics.nodesExpanded = 0;

    open.push(*startNode);

    while (!open.empty()) {
        PuzzleState current = open.top();
        open.pop();
        metrics.nodesExpanded++;  // Count expanded nodes

        // Print current board state
        cout << "\nCurrent Board State: " << endl;
        cout << "   ========= " << endl;
        for(int i = 0; i < 3; i++) {
            cout << "   | ";
            for(int j = 0; j < 3; j++) {
                if(current.board[i][j] == 0) {
                    cout << "  ";
                } else {
                    cout << current.board[i][j] << " ";
                }
            }
            cout << "|" << endl;
        }
        cout << "   ========= " << endl;

        if (isGoal(current.board)) {
            // Calculate final metrics
            auto endTime = chrono::high_resolution_clock::now();
            metrics.executionTime = chrono::duration<double>(endTime - startTime).count();
            metrics.depth = current.g;  // Depth is the g-value of the goal state
            metrics.branchingFactor = static_cast<double>(metrics.nodesGenerated) / metrics.depth;


            // Output final metrics
            cout << "\nSearch Metrics:" << endl;
            cout << "Execution Time (ET): " << metrics.executionTime << " seconds" << endl;
            cout << "Nodes Generated (NG): " << metrics.nodesGenerated << endl;
            cout << "Nodes Expanded (NE): " << metrics.nodesExpanded << endl;
            cout << "Depth (D): " << metrics.depth << endl;
            cout << "Effective Branching Factor (b*): " << metrics.branchingFactor << endl;

            return true;
        }

        closed.insert(boardToString(current.board));

        vector<PuzzleState> children = generateChildren(&current);
        metrics.nodesGenerated += children.size();  // Count generated nodes


        for (PuzzleState& child : children) {
            string childBoardStr = boardToString(child.board);
            if (closed.find(childBoardStr) == closed.end()) {
                open.push(child);
            }
        }
    }

    // Calculate metrics even if no solution is found
    auto endTime = chrono::high_resolution_clock::now();
    metrics.executionTime = chrono::duration<double>(endTime - startTime).count();
    metrics.branchingFactor = static_cast<double>(metrics.nodesGenerated) /
                              (metrics.nodesExpanded > 0 ? metrics.nodesExpanded : 1);

    return false;
}

// Added menu
void menu() {
    int initState, h;
    vector<vector<int>> startState;
    SearchMetrics metrics = {0, 0, 0, 0, 0.0};  // Initialize metrics

    // Output initial state options and take user input
    cout << "Initial State 1 || Initial State 2" << endl;
    cout << "   =========         =========" << endl;
    cout << "   | 2 8 3 |         | 2 1 6 |" << endl;
    cout << "   | 1 6 4 |         | 4 0 8 |" << endl;
    cout << "   | 0 7 5 |         | 7 5 3 |" << endl;
    cout << "   =========         =========" << endl;
    cout << "Enter the preferred initial state (1 or 2): ";
    cin >> initState;

    while (initState != 1 && initState != 2) {
        cout << initState << " is not a valid response. Please enter a 1 or 2: ";
        cin >> initState;
    }

    if (initState == 1) {
        // Initial State 1
        startState = {
                {2, 8, 3},
                {1, 6, 4},
                {0, 7, 5}
        };
    }
    else {
        // Initial State 2
        startState = {
                {2, 1, 6},
                {4, 0, 8},
                {7, 5, 3}
        };
    }

    // Add heuristic options to pick from and call test
    cout << endl << "Heuristic 1 - Modified version of the Manhattan Distance - Jamie Cantu" << endl;
    cout << "Heuristic 2 - Gives higher penalty for center misplacement, middle penalty for edge misplacement,and "
            "lowest penalty if next to goal state - Tayha Schneider" << endl;
    cout << "Heuristic 3 - Uses the euclidean distance to uniquely distribute points - Tayha Schneider" << endl;
    cout << "Heuristic 4 - Prioritize Correct Row First - Josh Baker" << endl;
    cout << "Heuristic 5 - Prioritize being a single directional position away - Josh Baker" << endl;

    cout << "Please choose a heuristic function to test (1, 2, 3, 4, 5): ";
    cin >> heuristicOpt;

    while (heuristicOpt > 5 || heuristicOpt < 1) {
        cout << heuristicOpt << " is not a valid response. Please enter a 1, 2, 3, 4, or 5: ";
        cin >> heuristicOpt;
    }


    switch(heuristicOpt) {
        case 1:
            // Call heuristic option 1:
            // Heuristic implemented by Jamie Cantu to use a modified
            // version of the Manhattan distance method
            h = heuristic1(startState, goalState);
            break;
        case 2:
            // Call heuristic option 2: h =
            // Heuristic implemented by Tayha Schneider to
            // gives higher penalty for center misplacement, middle penalty for edge misplacement,
            // and lowest penalty if next to goal state
            h = heuristic2(startState, goalState);
            break;
        case 3:
            // Call heuristic option 3: h =
            // Heuristic implemented by Tayha Schneider
            // uses the euclidean distance to uniquely distribute points
            h = heuristic3(startState, goalState);
            break;
        case 4:
            // Call heuristic option 4: h =
            h = heuristic4(startState, goalState);
            break;
        case 5:
            // Call heuristic option 5: h =
            h = heuristic5(startState, goalState);
            break;
        default:
            break;
    }

    // Call A* w/ start state, h, and metrics as parameters
    if (!aStarSearch(startState, h, metrics)) {
        cout << "No solution found." << endl;
    }
}

int main() {
    menu();
}