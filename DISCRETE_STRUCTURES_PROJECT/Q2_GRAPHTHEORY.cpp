// ============================================================================
//  Q2: Graph Theory  (menu-driven program, ONE graph, stored as an adjacency matrix)
//
//    Option 1 (Part a): is the graph bipartite?  (BFS two-colouring)
//                       if not -> show the odd cycle and fix it by adding a vertex
//    Option 2 (Part b): Hamiltonian path / circuit  (backtracking)
//                       if no circuit -> fix it by adding one edge
//    Option 3 (Part c): add weights, make the graph connected, run Kruskal (MST)
//
//  The graph is kept in global variables, so every function can use it directly.
//  The same graph goes from option 1 -> 2 -> 3 (each option changes it a little).
// ============================================================================
#include <iostream>
#include <iomanip>     // setw: prints the matrix in neat columns
#include <string>
#include <cstdlib>
using namespace std;

const int MAX_V = 40;      // maximum number of vertices (the new vertices we add are included)

// ---------------------------------------------------------------------------
//  THE GRAPH
//  adj[u][v] = 1 means there is an edge between u and v, otherwise 0.
//  The graph is undirected, so adj[u][v] is always equal to adj[v][u].
// ---------------------------------------------------------------------------
int n = 0;                    // number of vertices
string label[MAX_V];          // names of the vertices: A, B, C, ...
int adj[MAX_V][MAX_V];        // adjacency matrix
int wt[MAX_V][MAX_V];         // weight of every edge (used in part c)

// ---------------------------------------------------------------------------
//  RESULT OF THE BFS (filled by the function bfs() below)
// ---------------------------------------------------------------------------
int colour[MAX_V];            // colour of each vertex: 0 or 1
int parent[MAX_V];            // the vertex from which BFS reached this vertex
int component[MAX_V];         // number of the connected component of each vertex
int componentCount;           // how many components the graph has
bool bipartite;               // true if no two neighbours got the same colour
int conflictU, conflictV;     // the first two neighbours with the same colour

// ---------------------------------------------------------------------------
//  Basic graph functions
// ---------------------------------------------------------------------------
void clearGraph() {
    n = 0;
    for (int i = 0; i < MAX_V; i++) {
        for (int j = 0; j < MAX_V; j++) {
            adj[i][j] = 0;
            wt[i][j] = 0;
        }
    }
}

// Adds a new vertex (without edges) and returns its number. Returns -1 if the graph is full.
int addVertex(string name) {
    if (n >= MAX_V)
        return -1;
    label[n] = name;
    n++;
    return n - 1;
}

// Edges are always set in BOTH directions because the graph is undirected
void addEdge(int u, int v) {
    adj[u][v] = 1;
    adj[v][u] = 1;
}

void removeEdge(int u, int v) {
    adj[u][v] = 0;
    adj[v][u] = 0;
    wt[u][v] = 0;
    wt[v][u] = 0;
}

// Degree of u = number of edges at u = sum of row u of the matrix
int degree(int u) {
    int d = 0;
    for (int v = 0; v < n; v++) 
        d = d + adj[u][v];
    return d;
}

// Number of edges (only v > u is counted, so every edge is counted once)
int edgeCount() {
    int count = 0;
    for (int u = 0; u < n; u++)
        for (int v = u + 1; v < n; v++)
            count = count + adj[u][v];
    return count;
}

// Number of the vertex with this name, or -1 if there is no such vertex
int findVertex(string name) {
    for (int i = 0; i < n; i++) {
        if (label[i] == name)
            return i;
    }
    return -1;
}

string edgeName(int u, int v) {
    return label[u] + "-" + label[v];
}

// ---------------------------------------------------------------------------
//  Printing
// ---------------------------------------------------------------------------
// Prints the adjacency matrix (or the weight matrix if weighted is true)
void printMatrix(bool weighted) {
    cout << setw(5) << " ";
    for (int j = 0; j < n; j++) 
        cout << setw(5) << label[j];
    cout << endl;
    for (int i = 0; i < n; i++) {
        cout << setw(5) << label[i];
        for (int j = 0; j < n; j++) {
            if (weighted)
                cout << setw(5) << wt[i][j];
            else 
                cout << setw(5) << adj[i][j];
        }
        cout << endl;
    }
}

// Prints a list of vertices like {B, A, C}. For a circuit the first vertex is
// printed again at the end, because a circuit comes back to where it started.
void printList(const int list[], int length, bool closeCircuit) {
    cout << "{";
    for (int i = 0; i < length; i++) {
        if (i > 0)
            cout << ", ";
        cout << label[list[i]];
    }
    if (closeCircuit)
        cout << ", " << label[list[0]];
    cout << "}";
}

// Prints all vertices whose value in numbers[] is 'value', like {A, C, D}
// (used for the two colour sets and for the components)
void printSet(const int numbers[], int value) {
    cout << "{";
    bool first = true;
    for (int i = 0; i < n; i++) {
        if (numbers[i] == value) {
            if (!first) 
                cout << ", ";
            cout << label[i];
            first = false;
        }
    }
    cout << "}";
}

void printTwoSets() {
    cout << "  Set 1: ";
    printSet(colour, 0);
    cout << endl << "  Set 2: ";
    printSet(colour, 1);
    cout << endl;
}

// ---------------------------------------------------------------------------
//  Input (with checks, so wrong input never crashes the program)
// ---------------------------------------------------------------------------
// Asks for a whole number from low to high. If the user types something else
// (letters, a number that is too big, ...) it shows a message and asks again.
int readNumber(string prompt, int low, int high) {
    int value;
    while (true) {
        cout << prompt;
        if (cin >> value && value >= low && value <= high) {
            cin.ignore(1000, '\n');      // throw away the rest of the line
            return value;
        }
        if (cin.eof()) exit(0);          // the input has ended -> stop the program
        cin.clear();                     // clear the error state
        cin.ignore(1000, '\n');          // throw away the wrong line
        cout << "  Invalid input: please enter a whole number from " << low << " to " << high << "." << endl;
    }
}

// Reads the number of vertices, the labels and the edges
void readGraph() {
    clearGraph();
    int count = readNumber("Enter number of vertices (1-26): ", 1, 26);

    // --- vertex labels ---
    int useDefault = readNumber("Use the default labels A, B, C, ...? (1 = yes, 0 = no): ", 0, 1);
    if (useDefault == 1) {
        for (int i = 0; i < count; i++)
            addVertex(string(1, (char)('A' + i)));   // 'A' + i is the next letter
    }
    else {
        bool ok = false;
        while (!ok) {
            clearGraph();
            cout << "Enter " << count << " labels separated by spaces: ";
            for (int i = 0; i < count; i++) {
                string name;
                if (!(cin >> name)) exit(0);
                addVertex(name);
            }
            cin.ignore(1000, '\n');
            ok = true;
            for (int i = 0; i < count; i++)
                for (int j = i + 1; j < count; j++)
                    if (label[i] == label[j]) ok = false;       // two labels are the same
            if (!ok) cout << "  Invalid: labels must be different from each other." << endl;
        }
    }

    // --- edges --- (a graph with n vertices can have at most n*(n-1)/2 edges)
    int maxEdges = count * (count - 1) / 2;
    int m = readNumber("Enter number of edges (0-" + to_string(maxEdges) + "): ", 0, maxEdges);
    for (int e = 1; e <= m; e++) {
        while (true) {
            string a, b;
            cout << "Edge " << e << " (two vertex labels separated by a space): ";
            if (!(cin >> a >> b)) exit(0);
            cin.ignore(1000, '\n');
            int u = findVertex(a);
            int v = findVertex(b);
            if (u < 0 || v < 0) {
                cout << "  Invalid: unknown vertex \"" << (u < 0 ? a : b) << "\"." << endl;
                continue;
            }
            if (u == v) {
                cout << "  Invalid: a self-loop is not allowed." << endl;
                continue;
            }
            if (adj[u][v] == 1) {
                cout << "  Invalid: edge " << edgeName(u, v) << " was already entered." << endl;
                continue;
            }
            addEdge(u, v);
            break;
        }
    }
}

// ---------------------------------------------------------------------------
//  BFS  (used for: two-colouring, finding the components, checking connectivity)
//
//  BFS idea: take a start vertex, visit all its neighbours, then the neighbours
//  of those neighbours, and so on. The "queue" is a waiting line:
//  the vertex that came first is handled first.
//
//  Two-colouring: the start vertex gets colour 0 and every new neighbour gets
//  the OPPOSITE colour. If a neighbour already has the SAME colour as us, then
//  there is an odd cycle and the graph is NOT bipartite.
//
//  The outer loop starts a new BFS from every vertex that is still not visited.
//  So every component of the graph is checked, and one BFS run = one component.
//  After this function: colour[], parent[], component[], componentCount,
//  bipartite, conflictU and conflictV are ready to use.
// ---------------------------------------------------------------------------
void bfs() {
    bipartite = true;
    conflictU = -1;
    conflictV = -1;
    componentCount = 0;
    for (int i = 0; i < n; i++) {
        colour[i] = -1;          // -1 = not visited yet
        parent[i] = -1;
        component[i] = -1;
    }

    for (int start = 0; start < n; start++) {
        if (colour[start] != -1) continue;       // already visited in an earlier BFS run
        colour[start] = 0;
        component[start] = componentCount;
        int queue[MAX_V];
        int head = 0, tail = 0;                  // head = front of the queue, tail = next free place
        queue[tail] = start;
        tail++;
        while (head < tail) {
            int u = queue[head];                 // take the first vertex from the queue
            head++;
            for (int v = 0; v < n; v++) {
                if (adj[u][v] == 0) continue;    // v is not a neighbour of u
                if (colour[v] == -1) {
                    colour[v] = 1 - colour[u];   // opposite colour (0 becomes 1, 1 becomes 0)
                    parent[v] = u;               // remember who found v
                    component[v] = componentCount;
                    queue[tail] = v;
                    tail++;
                }
                else if (colour[v] == colour[u] && bipartite) {
                    bipartite = false;           // same colour = odd cycle
                    conflictU = u;               // save only the FIRST conflict
                    conflictV = v;
                }
            }
        }
        componentCount++;
    }
}

// ---------------------------------------------------------------------------
//  PART (a) helper functions
// ---------------------------------------------------------------------------
// Finds the odd cycle that caused the conflict.
// conflictU and conflictV are neighbours with the same colour, so they are at the
// same depth in the BFS tree. We climb up the tree from both of them (using
// parent[]), one step at a time, until we reach the same vertex (the "ancestor").
//    path from U up to the ancestor  +  path from the ancestor down to V  +  edge V-U
// = an odd cycle. It is stored in cycle[] and its number of vertices is returned.
// subA-subB is the last edge on the V side (next to the ancestor): we will
// put the new vertex on this edge.
int findOddCycle(int cycle[], int& subA, int& subB) {
    int pathU[MAX_V], pathV[MAX_V];
    int lengthU = 0, lengthV = 0;
    int a = conflictU;
    int b = conflictV;
    pathU[lengthU] = a;
    lengthU++;
    pathV[lengthV] = b;
    lengthV++;
    while (a != b) {                 // climb until both are at the same vertex
        a = parent[a];
        b = parent[b];
        pathU[lengthU] = a;
        lengthU++;
        pathV[lengthV] = b;
        lengthV++;
    }
    int length = 0;
    for (int i = lengthU - 1; i >= 0; i--) {     // ancestor ... U   (pathU backwards)
        cycle[length] = pathU[i];
        length++;
    }
    for (int i = 0; i < lengthV; i++) {          // V ... ancestor
        cycle[length] = pathV[i];
        length++;
    }
    subA = pathV[lengthV - 1];                   // the ancestor
    subB = pathV[lengthV - 2];                   // its child on the V side
    return length;
}

// Gives a name to the new vertex: the first letter A..Z not used yet
string newLabel() {
    for (char c = 'A'; c <= 'Z'; c++) {
        if (findVertex(string(1, c)) < 0) return string(1, c);
    }
    return "V" + to_string(n);       // (only if all 26 letters are used)
}

// Subdivide the edge u-v: remove u-v and put a new vertex h in the middle (u-h and h-v).
// The path between u and v becomes one edge longer, so an odd cycle through this
// edge becomes an even cycle. Returns h, or -1 if the graph is full.
int subdivideEdge(int u, int v) {
    int h = addVertex(newLabel());
    if (h < 0) return -1;
    removeEdge(u, v);
    addEdge(u, h);
    addEdge(h, v);
    return h;
}

// ---------------------------------------------------------------------------
//  PART (a): bipartite check and repair
//  colour with BFS -> conflict? -> show the odd cycle -> put a new vertex on one
//  edge of it -> colour again -> repeat until the graph is bipartite
// ---------------------------------------------------------------------------
void partA() {
    cout << endl << "=== Part (a): Bipartite check (BFS two-colouring) ===" << endl;
    cout << "Adjacency matrix:" << endl;
    printMatrix(false);

    bfs();
    cout << endl << "Connected components: " << componentCount << " (every component is coloured)" << endl;

    if (bipartite) {
        cout << "Result: the graph IS bipartite. Disjoint vertex sets:" << endl;
        printTwoSets();
        return;
    }

    cout << "Result: the graph is NOT bipartite." << endl;
    while (!bipartite) {
        cout << endl << "BFS conflict: " << label[conflictU] << " and " << label[conflictV]
            << " are adjacent but both received colour " << colour[conflictU] << "." << endl;

        int cycle[2 * MAX_V];
        int subA, subB;
        int length = findOddCycle(cycle, subA, subB);
        cout << "Odd cycle responsible (length " << (length - 1) << "): ";
        for (int i = 0; i < length; i++) {
            if (i > 0) cout << " - ";
            cout << label[cycle[i]];
        }
        cout << endl;

        int h = subdivideEdge(subA, subB);
        if (h < 0) {
            cout << "The graph is full (" << MAX_V << " vertices), cannot add more vertices." << endl;
            return;
        }
        cout << "Modification: subdivide edge " << edgeName(subA, subB) << " with new vertex " << label[h]
            << " (remove " << edgeName(subA, subB)
            << ", add " << edgeName(subA, h)
            << ", add " << edgeName(h, subB) << ")." << endl;
        cout << "Updated adjacency matrix:" << endl;
        printMatrix(false);

        cout << endl << "Running BFS two-colouring again..." << endl;
        bfs();                       // re-verify the graph
    }
    cout << "Result: the graph is now bipartite. Disjoint vertex sets:" << endl;
    printTwoSets();
}

// ---------------------------------------------------------------------------
//  PART (b): Hamiltonian path and circuit by BACKTRACKING
//
//  Hamiltonian PATH    = a path that visits every vertex exactly once.
//  Hamiltonian CIRCUIT = such a path whose last vertex is also a neighbour of the
//                        first vertex (so it comes back to the start).
//
//  path[] = the vertices chosen so far (pathLen of them), used[v] = v is already in path[].
//  Backtracking has 3 steps:
//     1. CHOOSE   a neighbour of the last vertex that is not used yet
//     2. EXPLORE  go on from there (recursion)
//     3. UNDO     if that did not work, remove the vertex again and try the next one
//  It can be slow for big graphs, but it is fine for small graphs like ours.
// ---------------------------------------------------------------------------
int path[MAX_V];
bool used[MAX_V];
int pathLen = 0;
bool wantCircuit = false;        // false = look for a path, true = look for a circuit

bool extendPath() {
    int last = path[pathLen - 1];
    // all vertices are in the path: success (for a circuit also check last -> first)
    if (pathLen == n) {
        if (wantCircuit) return adj[last][path[0]] == 1;
        return true;
    }
    for (int v = 0; v < n; v++) {
        if (adj[last][v] == 0 || used[v]) continue;    // v must be a neighbour and not used
        path[pathLen] = v;                             // 1. choose
        pathLen++;
        used[v] = true;
        if (extendPath()) return true;                 // 2. explore
        used[v] = false;                               // 3. undo (this is the "backtrack")
        pathLen--;
    }
    return false;       // nothing worked here, so the caller will backtrack
}

// A path can start at any vertex, so we try every vertex as the start.
bool findHamiltonianPath(int result[]) {
    for (int start = 0; start < n; start++) {
        for (int i = 0; i < n; i++) used[i] = false;
        path[0] = start;
        used[start] = true;
        pathLen = 1;
        wantCircuit = false;
        if (extendPath()) {
            for (int i = 0; i < n; i++) result[i] = path[i];
            return true;
        }
    }
    return false;
}

// A circuit goes through every vertex, so it is enough to start at vertex 0.
bool findHamiltonianCircuit(int result[]) {
    if (n < 3) return false;         // a circuit needs at least 3 vertices
    for (int i = 0; i < n; i++) used[i] = false;
    path[0] = 0;
    used[0] = true;
    pathLen = 1;
    wantCircuit = true;
    if (extendPath()) {
        for (int i = 0; i < n; i++) result[i] = path[i];
        return true;
    }
    return false;
}

// Prints the path result and the circuit result. Returns true if a circuit exists.
bool reportPathAndCircuit() {
    int list[MAX_V];

    cout << "Hamiltonian PATH    : ";
    if (findHamiltonianPath(list)) {
        cout << "EXISTS  ";
        printList(list, n, false);
        cout << endl;
    }
    else cout << "does NOT exist" << endl;

    cout << "Hamiltonian CIRCUIT : ";
    if (findHamiltonianCircuit(list)) {
        cout << "EXISTS  ";
        printList(list, n, true);
        cout << endl;
        return true;
    }
    cout << "does NOT exist" << endl;
    return false;
}

// Is the graph still connected if we remove the edge u-v? (the edge is put back afterwards)
bool connectedWithoutEdge(int u, int v) {
    adj[u][v] = 0;
    adj[v][u] = 0;
    bfs();
    bool connected = (componentCount == 1);
    adj[u][v] = 1;
    adj[v][u] = 1;
    return connected;
}

// Diagnosis: WHY is there no Hamiltonian circuit?
// Each reason below is a known necessary condition for a circuit.
void explainNoCircuit() {
    bool explained = false;

    // 1. a disconnected graph cannot have one circuit through all vertices
    bfs();
    bool connected = (componentCount == 1);
    if (!connected) {
        cout << "  - the graph is disconnected, so no single circuit can visit every vertex." << endl;
        explained = true;
    }

    // 2. in a circuit every vertex has one edge coming in and one going out, so degree >= 2
    for (int u = 0; u < n; u++) {
        if (degree(u) < 2) {
            cout << "  - vertex " << label[u] << " has degree " << degree(u)
                << " (a circuit needs degree 2 or more at every vertex)." << endl;
            explained = true;
        }
    }

    // 3. a bridge (an edge whose removal disconnects the graph) cannot be inside a cycle
    if (connected) {
        for (int u = 0; u < n; u++) {
            for (int v = u + 1; v < n; v++) {
                if (adj[u][v] == 1 && !connectedWithoutEdge(u, v)) {
                    cout << "  - edge " << edgeName(u, v) << " is a bridge (removing it disconnects the graph)." << endl;
                    explained = true;
                }
            }
        }
    }

    // 4. two vertices u and v with degree 2 and the SAME two neighbours c1, c2 are forced
    //    to make the small cycle c1-u-c2-v-c1, which closes before all vertices are visited
    for (int u = 0; u < n; u++) {
        for (int v = u + 1; v < n; v++) {
            if (n <= 4 || degree(u) != 2 || degree(v) != 2) continue;
            int c1 = -1, c2 = -1;                      // the common neighbours
            for (int w = 0; w < n; w++) {
                if (adj[u][w] == 1 && adj[v][w] == 1) {
                    if (c1 == -1) c1 = w;
                    else c2 = w;
                }
            }
            if (c2 != -1) {
                cout << "  - " << label[u] << " and " << label[v] << " both have degree 2 and the same neighbours ("
                    << label[c1] << ", " << label[c2] << "), so " << label[c1] << "-" << label[u] << "-"
                    << label[c2] << "-" << label[v] << "-" << label[c1]
                    << " closes without the other vertices." << endl;
                explained = true;
            }
        }
    }

    if (!explained)
        cout << "  - the backtracking search tried every possibility and none closes into a circuit." << endl;
}

// Looks for ONE new edge that gives the graph a Hamiltonian circuit.
// We only try pairs that (1) have no edge yet and (2) are in DIFFERENT colour sets,
// because then the graph stays bipartite. Each pair is added for a moment, tested
// with backtracking, and removed again. The pairs are checked in a fixed order, so
// the answer is always the same (for our sample graph the first working pair is F-C).
bool findEdgeForCircuit(int& foundU, int& foundV) {
    for (int v = 0; v < n; v++) {
        for (int u = v - 1; u >= 0; u--) {
            if (adj[u][v] == 1 || colour[u] == colour[v]) continue;
            addEdge(u, v);                       // try it
            int list[MAX_V];
            bool works = findHamiltonianCircuit(list);
            removeEdge(u, v);                    // take it away again
            if (works) {
                foundU = u;
                foundV = v;
                return true;
            }
        }
    }
    return false;
}

void partB() {
    cout << endl << "=== Part (b): Make the bipartite graph Hamiltonian ===" << endl;

    bfs();
    if (!bipartite) {
        cout << "The current graph is not bipartite yet. Please run option 1 first (it makes the graph bipartite)." << endl;
        return;
    }
    cout << "Starting graph: " << n << " vertices, " << edgeCount() << " edges (bipartite)." << endl;
    printMatrix(false);
    cout << endl;

    // 1. search for a path and a circuit
    if (reportPathAndCircuit()) {
        cout << endl << "The graph already has a Hamiltonian circuit, so no modification is needed." << endl;
        return;
    }

    // 2. diagnosis
    cout << endl << "Why is there no Hamiltonian circuit?" << endl;
    explainNoCircuit();

    // 3. modification: add one edge
    bfs();           // explainNoCircuit used bfs() for its own checks, so colour the graph again
    int u, v;
    cout << endl;
    if (!findEdgeForCircuit(u, v)) {
        cout << "No single new edge between the two sets creates a Hamiltonian circuit, so the graph is left unchanged." << endl;
        return;
    }
    addEdge(u, v);
    cout << "Modification: add edge " << edgeName(u, v) << " (" << label[u] << " and " << label[v]
        << " lie in different sets, so the graph stays bipartite)." << endl;
    cout << "Updated adjacency matrix:" << endl;
    printMatrix(false);
    cout << endl;

    // 4. check again
    reportPathAndCircuit();
    bfs();
    cout << endl << "Is the modified graph still bipartite? " << (bipartite ? "YES" : "NO") << endl;
    if (bipartite) printTwoSets();
}

// ---------------------------------------------------------------------------
//  PART (c): Kruskal's algorithm with Union-Find
//
//  Kruskal's algorithm:
//     1. sort all edges by weight (smallest first)
//     2. go through the edges; take an edge only if its two ends are NOT already
//        connected (otherwise the edge would make a cycle)
//     3. a connected graph with n vertices gives a tree with n-1 edges
//
//  Union-Find keeps the groups of connected vertices:
//     leader[x] points towards the "leader" of x's group.
//     findLeader(x): follow leader[] until a vertex is its own leader.
//     union: make the leader of one group point to the leader of the other group.
//  Two vertices are in the same group  <=>  they have the same leader.
// ---------------------------------------------------------------------------
int leader[MAX_V];

int findLeader(int x) {
    while (leader[x] != x) x = leader[x];
    return x;
}

struct Edge {
    int u, v, w;         // the two ends and the weight
};

void partC() {
    cout << endl << "=== Part (c): Kruskal's algorithm and Minimum Spanning Tree ===" << endl;

    // 1. weights (u < v, so every edge is asked only once)
    cout << "Assign a positive whole-number weight to every edge:" << endl;
    for (int u = 0; u < n; u++) {
        for (int v = u + 1; v < n; v++) {
            if (adj[u][v] == 0) continue;
            int w = readNumber("  Weight of edge " + edgeName(u, v) + ": ", 1, 1000000);
            wt[u][v] = w;
            wt[v][u] = w;
        }
    }
    cout << endl << "Weighted adjacency matrix:" << endl;
    printMatrix(true);

    // 2. Kruskal needs a connected graph, so check it first
    cout << endl;
    bfs();
    if (componentCount == 1) {
        cout << "Connectivity check: the graph is connected." << endl;
    }
    else {
        cout << "Connectivity check: the graph is NOT connected (" << componentCount << " components), so no spanning tree exists yet." << endl;
        for (int c = 0; c < componentCount; c++) {
            cout << "  Component " << (c + 1) << ": ";
            printSet(component, c);
            cout << endl;
        }

        // Join the components one edge at a time. An edge between two DIFFERENT
        // components can never make a cycle, so a bipartite graph stays bipartite.
        // We choose the pair with the smallest total degree (the loosest vertices).
        while (componentCount > 1) {
            int bestU = -1, bestV = -1, bestSum = 0;
            for (int u = 0; u < n; u++) {
                for (int v = u + 1; v < n; v++) {
                    if (component[u] == component[v]) 
                        continue;     // must be different components
                    int sum = degree(u) + degree(v);
                    if (bestU == -1 || sum < bestSum) {
                        bestU = u;
                        bestV = v;
                        bestSum = sum;
                    }
                }
            }
            cout << endl << "Modification: connect two components with edge " << edgeName(bestU, bestV) << "." << endl;
            int w = readNumber("  Weight of the new edge " + edgeName(bestU, bestV) + ": ", 1, 1000000);
            addEdge(bestU, bestV);
            wt[bestU][bestV] = w;
            wt[bestV][bestU] = w;
            bfs();               // count the components again
        }
        cout << endl << "Updated weighted adjacency matrix:" << endl;
        printMatrix(true);
        cout << "The graph is now connected. Still bipartite? " << (bipartite ? "YES" : "NO") << endl;
    }

    // 3. copy every edge from the matrix into an array
    Edge edges[MAX_V * (MAX_V - 1) / 2];
    int edgeTotal = 0;
    for (int u = 0; u < n; u++) {
        for (int v = u + 1; v < n; v++) {
            if (adj[u][v] == 1) {
                edges[edgeTotal].u = u;
                edges[edgeTotal].v = v;
                edges[edgeTotal].w = wt[u][v];
                edgeTotal++;
            }
        }
    }

    // 4. sort the edges by weight with INSERTION SORT:
    //    take edge i, move the heavier edges before it one place to the right,
    //    and put edge i into the gap. (Equal weights keep their order.)
    for (int i = 1; i < edgeTotal; i++) {
        Edge current = edges[i];
        int j = i - 1;
        while (j >= 0 && edges[j].w > current.w) {
            edges[j + 1] = edges[j];
            j--;
        }
        edges[j + 1] = current;
    }

    cout << endl << "Edges sorted by weight:" << endl << "  ";
    for (int i = 0; i < edgeTotal; i++) {
        cout << edgeName(edges[i].u, edges[i].v) << "(" << edges[i].w << ")";
        if (i + 1 < edgeTotal) cout << ", ";
    }
    cout << endl;

    // 5. the Kruskal loop. In the beginning every vertex is alone in its own group.
    cout << endl << "Kruskal's algorithm - every edge is considered in order:" << endl;
    for (int i = 0; i < n; i++) leader[i] = i;
    Edge tree[MAX_V];            // the accepted edges = the minimum spanning tree (MST)
    int treeSize = 0;
    int totalWeight = 0;
    for (int i = 0; i < edgeTotal; i++) {
        int u = edges[i].u;
        int v = edges[i].v;
        int leaderU = findLeader(u);
        int leaderV = findLeader(v);
        cout << "  " << setw(2) << (i + 1) << ". " << edgeName(u, v) << " (" << edges[i].w
            << "): find(" << label[u] << ")=" << label[leaderU]
            << ", find(" << label[v] << ")=" << label[leaderV] << " -> ";
        if (leaderU != leaderV) {
            leader[leaderV] = leaderU;           // union: join the two groups
            tree[treeSize] = edges[i];
            treeSize++;
            totalWeight = totalWeight + edges[i].w;
            cout << "ACCEPTED (different sets, union done)" << endl;
        }
        else {
            cout << "REJECTED (same set, would form a cycle)" << endl;
        }
    }

    // 6. result: a correct MST has exactly n-1 edges
    cout << endl << "Accepted MST edges:" << endl;
    for (int i = 0; i < treeSize; i++)
        cout << "  " << edgeName(tree[i].u, tree[i].v) << " (" << tree[i].w << ")" << endl;
    cout << "Number of MST edges: " << treeSize << " (a spanning tree of " << n << " vertices needs " << (n - 1) << ")" << endl;
    cout << "Total MST weight = " << totalWeight << endl;
}

// ---------------------------------------------------------------------------
//  main: read the graph once, then show the menu again and again
// ---------------------------------------------------------------------------
int main() {
    cout << "=== Graph Theory Project (Q2) ===" << endl;
    readGraph();
    cout << endl << "Adjacency matrix of the entered graph (" << n << " vertices, " << edgeCount() << " edges):" << endl;
    printMatrix(false);

    while (true) {
        cout << endl << "Main menu:" << endl;
        cout << "  1. Check whether the graph is bipartite and fix it if necessary" << endl;
        cout << "  2. Make the bipartite graph Hamiltonian" << endl;
        cout << "  3. Make the graph Kruskal-ready and calculate its MST" << endl;
        cout << "  4. Exit" << endl;
        int choice = readNumber("Choice: ", 1, 4);
        if (choice == 1)
            partA();
        else if (choice == 2)
            
            partB();
        else if (choice == 3) partC();
        else
            break;
    }

    system("pause");      // keeps the console window open on Windows
    return 0;
}
