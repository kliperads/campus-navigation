#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>

#define MAX_VERTICES 50
#define MAX_NAME 64
#define MAX_STACK_ITEMS 1000
#define INPUT_SIZE 256

typedef struct AdjNode {
    int vertex;
    struct AdjNode *next;
} AdjNode;

typedef struct {
    int vertexCount;
    char names[MAX_VERTICES][MAX_NAME];
    AdjNode *adj[MAX_VERTICES];
    int degree[MAX_VERTICES];
} Graph;

typedef struct {
    int vertex;
    AdjNode *nextNeighbor; /* Used by iterative DFS to remember where to continue. */
} StackItem;

typedef struct StackNode {
    StackItem item;
    struct StackNode *next;
} StackNode;

typedef enum {
    STACK_ARRAY = 1,
    STACK_LINKED_LIST = 2
} StackType;

typedef struct {
    StackType type;
    int top;
    int count;
    StackItem array[MAX_STACK_ITEMS];
    StackNode *linkedTop;
} Stack;

/* ==================== SECTION 1: DATA STRUCTURES AND INPUT HELPERS ==================== */

int readLine(const char *prompt, char *buffer, size_t size) {
    size_t length;

    printf("%s", prompt);
    if (fgets(buffer, (int)size, stdin) == NULL) {
        buffer[0] = '\0';
        return 0;
    }

    length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n') {
        buffer[length - 1] = '\0';
    } else {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* Discard the rest of an overlong input line. */
        }
    }
    return 1;
}

int parseInt(const char *text, int *result) {
    const unsigned char *p = (const unsigned char *)text;
    unsigned long long value = 0;
    unsigned long long limit;
    int sign = 1;
    int foundDigit = 0;

    while (isspace(*p)) p++;

    if (*p == '+' || *p == '-') {
        if (*p == '-') sign = -1;
        p++;
    }

    limit = (sign < 0) ? (unsigned long long)INT_MAX + 1ULL
                       : (unsigned long long)INT_MAX;

    while (*p >= '0' && *p <= '9') {
        unsigned int digit = (unsigned int)(*p - '0');
        foundDigit = 1;

        if (value > (limit - digit) / 10ULL) {
            return 0;
        }

        value = value * 10ULL + digit;
        p++;
    }

    while (isspace(*p)) p++;

    if (!foundDigit || *p != '\0') {
        return 0;
    }

    if (sign < 0) {
        if (value == (unsigned long long)INT_MAX + 1ULL) {
            *result = INT_MIN;
        } else {
            *result = -(int)value;
        }
    } else {
        *result = (int)value;
    }

    return 1;
}

int readInt(const char *prompt) {
    char line[INPUT_SIZE];
    int value;

    while (1) {
        if (!readLine(prompt, line, sizeof(line))) {
            printf("\nInput ended. Exiting program.\n");
            exit(0);
        }

        if (parseInt(line, &value)) {
            return value;
        }

        printf("Please enter a valid integer.\n");
    }
}

void readEdgePair(int edgeNumber, int *u, int *v) {
    char line[INPUT_SIZE];
    char first[64];
    char second[64];
    char extra[2];

    while (1) {
        char prompt[80];
        snprintf(prompt, sizeof(prompt), "Edge %d (two IDs, e.g. 1 2): ", edgeNumber);
        if (!readLine(prompt, line, sizeof(line))) {
            printf("\nInput ended. Exiting program.\n");
            exit(0);
        }

        if (sscanf(line, "%63s %63s %1s", first, second, extra) == 2 &&
            parseInt(first, u) && parseInt(second, v)) {
            return;
        }

        printf("Please enter exactly two integer vertex IDs, such as: 1 2\n");
    }
}

/* ==================== SECTION 2: GRAPH IMPLEMENTATION ==================== */

void initGraph(Graph *graph, int vertexCount) {
    int i;

    graph->vertexCount = vertexCount;
    for (i = 0; i < MAX_VERTICES; i++) {
        graph->names[i][0] = '\0';
        graph->adj[i] = NULL;
        graph->degree[i] = 0;
    }
}

int hasEdge(const Graph *graph, int u, int v) {
    AdjNode *current = graph->adj[u];

    while (current != NULL) {
        if (current->vertex == v) {
            return 1;
        }
        current = current->next;
    }

    return 0;
}

int appendNeighbor(Graph *graph, int u, int v) {
    AdjNode *newNode = (AdjNode *)malloc(sizeof(AdjNode));
    AdjNode *current;

    if (newNode == NULL) {
        return 0;
    }

    newNode->vertex = v;
    newNode->next = NULL;

    if (graph->adj[u] == NULL) {
        graph->adj[u] = newNode;
    } else {
        current = graph->adj[u];
        while (current->next != NULL) {
            current = current->next;
        }
        current->next = newNode;
    }

    graph->degree[u]++;
    return 1;
}

/* Edges are undirected. The order in which edges are entered controls neighbour order. */
int addUndirectedEdge(Graph *graph, int u, int v) {
    if (u == v || hasEdge(graph, u, v) || hasEdge(graph, v, u)) {
        return 0;
    }

    if (!appendNeighbor(graph, u, v)) {
        return -1;
    }

    if (!appendNeighbor(graph, v, u)) {
        /* Roll back the first half if allocation for the reverse edge fails. */
        AdjNode *current = graph->adj[u];
        AdjNode *previous = NULL;
        while (current != NULL && current->vertex != v) {
            previous = current;
            current = current->next;
        }
        if (current != NULL) {
            if (previous == NULL) graph->adj[u] = current->next;
            else previous->next = current->next;
            free(current);
            graph->degree[u]--;
        }
        return -1;
    }

    return 1;
}

void freeGraph(Graph *graph) {
    int i;

    for (i = 0; i < graph->vertexCount; i++) {
        AdjNode *current = graph->adj[i];
        while (current != NULL) {
            AdjNode *next = current->next;
            free(current);
            current = next;
        }
        graph->adj[i] = NULL;
    }
}

void printVertex(const Graph *graph, int vertex) {
    printf("V%d (%s)", vertex + 1, graph->names[vertex]);
}

void printNeighborList(const Graph *graph, int vertex) {
    AdjNode *current = graph->adj[vertex];

    printf("[");
    while (current != NULL) {
        printf("V%d", current->vertex + 1);
        if (current->next != NULL) printf(", ");
        current = current->next;
    }
    printf("]");
}

void displayGraph(const Graph *graph) {
    int i;

    printf("\n========== CAMPUS ADJACENCY LIST ==========\n");
    for (i = 0; i < graph->vertexCount; i++) {
        printf("V%-2d %-20s -> ", i + 1, graph->names[i]);
        printNeighborList(graph, i);
        printf("\n");
    }
    printf("===========================================\n");
}

int countUnvisitedNeighbors(const Graph *graph, int vertex, const int visited[]) {
    AdjNode *current = graph->adj[vertex];
    int count = 0;

    while (current != NULL) {
        if (!visited[current->vertex]) count++;
        current = current->next;
    }

    return count;
}

/* ==================== SECTION 3: STACK IMPLEMENTATIONS ==================== */

void stackInit(Stack *stack, StackType type) {
    stack->type = type;
    stack->top = -1;
    stack->count = 0;
    stack->linkedTop = NULL;
}

int isEmpty(const Stack *stack) {
    return stack->count == 0;
}

int push(Stack *stack, int vertex, AdjNode *nextNeighbor) {
    StackItem item;
    item.vertex = vertex;
    item.nextNeighbor = nextNeighbor;

    if (stack->type == STACK_ARRAY) {
        if (stack->top >= MAX_STACK_ITEMS - 1) return 0;
        stack->top++;
        stack->array[stack->top] = item;
        stack->count++;
        return 1;
    }

    {
        StackNode *newNode = (StackNode *)malloc(sizeof(StackNode));
        if (newNode == NULL) return 0;

        newNode->item = item;
        newNode->next = stack->linkedTop;
        stack->linkedTop = newNode;
        stack->count++;
    }

    return 1;
}

StackItem *peek(Stack *stack) {
    if (isEmpty(stack)) return NULL;

    if (stack->type == STACK_ARRAY) {
        return &stack->array[stack->top];
    }

    return &stack->linkedTop->item;
}

int pop(Stack *stack, StackItem *removedItem) {
    if (isEmpty(stack)) return 0;

    if (stack->type == STACK_ARRAY) {
        if (removedItem != NULL) *removedItem = stack->array[stack->top];
        stack->top--;
        stack->count--;
        return 1;
    }

    {
        StackNode *oldTop = stack->linkedTop;
        if (removedItem != NULL) *removedItem = oldTop->item;
        stack->linkedTop = oldTop->next;
        free(oldTop);
        stack->count--;
    }

    return 1;
}

void stackDestroy(Stack *stack) {
    StackItem ignored;
    while (pop(stack, &ignored)) {
        /* pop frees linked-list nodes when the linked-list implementation is used. */
    }
}

void printHistory(const Graph *graph, const Stack *stack) {
    int i;
    (void)graph; /* History displays vertex IDs, matching the project example. */
    const StackNode *node;

    printf("History (top to bottom): [");

    if (stack->type == STACK_ARRAY) {
        for (i = stack->top; i >= 0; i--) {
            printf("V%d", stack->array[i].vertex + 1);
            if (i > 0) printf(", ");
        }
    } else {
        node = stack->linkedTop;
        while (node != NULL) {
            printf("V%d", node->item.vertex + 1);
            if (node->next != NULL) printf(", ");
            node = node->next;
        }
    }

    printf("]\n");
}

/* ==================== SECTION 4: DFS, CYCLE DETECTION, AND NAVIGATION ==================== */

void runInspectionDFS(const Graph *graph, int start, StackType stackType,
                      int showVisitOrder, int showDeadEnds) {
    int visited[MAX_VERTICES] = {0};
    int deadEndCandidate[MAX_VERTICES] = {0};
    int parent[MAX_VERTICES];
    int visitCount = 0;
    int deadEndCount = 0;
    int i;
    Stack stack;

    for (i = 0; i < graph->vertexCount; i++) parent[i] = -1;
    stackInit(&stack, stackType);

    visited[start] = 1;
    visitCount++;
    deadEndCandidate[start] = (countUnvisitedNeighbors(graph, start, visited) <= 1);

    if (showVisitOrder) {
        printf("\n========== DFS INSPECTION TOUR ==========\n");
        printf("Visit %d: ", visitCount);
        printVertex(graph, start);
        printf("\n");
    }

    if (!push(&stack, start, graph->adj[start])) {
        printf("Could not allocate/push the DFS stack.\n");
        stackDestroy(&stack);
        return;
    }

    while (!isEmpty(&stack)) {
        StackItem *top = peek(&stack);
        AdjNode *edge;

        /* Skip neighbours that have already been visited. */
        while (top->nextNeighbor != NULL && visited[top->nextNeighbor->vertex]) {
            top->nextNeighbor = top->nextNeighbor->next;
        }

        edge = top->nextNeighbor;

        if (edge == NULL) {
            StackItem finished;
            int finishedVertex;

            pop(&stack, &finished);
            finishedVertex = finished.vertex;

            if (showDeadEnds && deadEndCandidate[finishedVertex] &&
                parent[finishedVertex] != -1) {
                deadEndCount++;
                printf("\nDead-end #%d: ", deadEndCount);
                printVertex(graph, finishedVertex);
                printf("\n  -> All neighbours visited: ");
                printNeighborList(graph, finishedVertex);
                printf("\n  -> Backtrack to: ");

                if (!isEmpty(&stack)) {
                    StackItem *newTop = peek(&stack);
                    printVertex(graph, newTop->vertex);
                } else {
                    printf("DFS start (no parent)");
                }
                printf("\n");
            }
        } else {
            int nextVertex;
            top->nextNeighbor = edge->next;
            nextVertex = edge->vertex;

            if (!visited[nextVertex]) {
                visited[nextVertex] = 1;
                parent[nextVertex] = top->vertex;
                visitCount++;

                /* A DFS dead-end candidate has at most one unvisited exit on arrival. */
                deadEndCandidate[nextVertex] =
                    (countUnvisitedNeighbors(graph, nextVertex, visited) <= 1);

                if (showVisitOrder) {
                    printf("Visit %d: ", visitCount);
                    printVertex(graph, nextVertex);
                    printf("\n");
                }

                if (!push(&stack, nextVertex, graph->adj[nextVertex])) {
                    printf("Stack capacity reached or memory allocation failed.\n");
                    break;
                }
            }
        }
    }

    if (showVisitOrder) {
        printf("-----------------------------------------\n");
        printf("Visited %d of %d buildings from the selected start.\n",
               visitCount, graph->vertexCount);
        if (visitCount == graph->vertexCount) {
            printf("All buildings are reachable from the selected start.\n");
        } else {
            printf("Some buildings are disconnected from the selected start.\n");
        }
    }

    if (showDeadEnds) {
        printf("\n========== DEAD-END BACKTRACK LOG =========="
               "\nDetected %d DFS dead-end branch(es).\n", deadEndCount);
        printf("Note: a dead-end candidate has at most one unvisited neighbour when first reached; "
               "the log is written when its branch is fully explored.\n");
    }

    stackDestroy(&stack);
}



void printCycle(const Graph *graph, int current, int ancestor,
                const int parent[], int cycleNumber) {
    int reversePath[MAX_VERTICES];
    int length = 0;
    int vertex = current;
    int i;

    while (vertex != ancestor && vertex != -1 && length < MAX_VERTICES) {
        reversePath[length++] = vertex;
        vertex = parent[vertex];
    }

    if (vertex != ancestor) return;

    printf("\nCycle %d found via back-edge V%d -> V%d\n",
           cycleNumber, current + 1, ancestor + 1);
    printf("Path: V%d", ancestor + 1);

    for (i = length - 1; i >= 0; i--) {
        printf(" -> V%d", reversePath[i] + 1);
    }
    printf(" -> V%d\n", ancestor + 1);

    printf("Buildings: ");
    printf("%s", graph->names[ancestor]);
    for (i = length - 1; i >= 0; i--) {
        printf(" -> %s", graph->names[reversePath[i]]);
    }
    printf(" -> %s\n", graph->names[ancestor]);
}

void detectCycles(const Graph *graph, int start, StackType stackType) {
    int color[MAX_VERTICES] = {0}; /* 0 = unvisited, 1 = active, 2 = finished */
    int parent[MAX_VERTICES];
    int cycleCount = 0;
    int offset;

    for (offset = 0; offset < graph->vertexCount; offset++) parent[offset] = -1;

    printf("\n========== CYCLE DETECTION REPORT ==========\n");

    /* Start at the requested vertex, then check any remaining components. */
    for (offset = 0; offset < graph->vertexCount; offset++) {
        int root = (start + offset) % graph->vertexCount;
        Stack stack;

        if (color[root] != 0) continue;
        stackInit(&stack, stackType);
        color[root] = 1;

        if (!push(&stack, root, graph->adj[root])) {
            printf("Could not allocate/push the cycle-detection stack.\n");
            stackDestroy(&stack);
            return;
        }

        while (!isEmpty(&stack)) {
            StackItem *top = peek(&stack);
            AdjNode *edge;
            int currentVertex = top->vertex;

            while (top->nextNeighbor != NULL &&
                   color[top->nextNeighbor->vertex] == 2) {
                top->nextNeighbor = top->nextNeighbor->next;
            }

            edge = top->nextNeighbor;

            if (edge == NULL) {
                StackItem finished;
                pop(&stack, &finished);
                color[finished.vertex] = 2;
            } else {
                int nextVertex;
                top->nextNeighbor = edge->next;
                nextVertex = edge->vertex;

                if (color[nextVertex] == 0) {
                    parent[nextVertex] = currentVertex;
                    color[nextVertex] = 1;
                    if (!push(&stack, nextVertex, graph->adj[nextVertex])) {
                        printf("Stack capacity reached or memory allocation failed.\n");
                        stackDestroy(&stack);
                        return;
                    }
                } else if (nextVertex != parent[currentVertex] &&
                           color[nextVertex] == 1) {
                    cycleCount++;
                    printCycle(graph, currentVertex, nextVertex, parent, cycleCount);
                }
            }
        }

        stackDestroy(&stack);
    }

    printf("\nResult: ");
    if (cycleCount == 0) {
        printf("No cycles were found. The graph is a forest (and is a tree if connected).\n");
    } else {
        printf("The campus graph contains cycles; it is NOT a tree.\n");
        printf("Detected %d DFS back-edge cycle(s).\n", cycleCount);
        printf("These cycles indicate that alternative routes exist between some buildings.\n");
    }
}



void runNavigation(const Graph *graph, int start, StackType stackType) {
    Stack history;
    int undoCount = 0;

    stackInit(&history, stackType);
    if (!push(&history, start, NULL)) {
        printf("Could not start navigation history.\n");
        stackDestroy(&history);
        return;
    }

    printf("\n========== CAMPUS NAVIGATION ==========");
    printf("\nStarting at: ");
    printVertex(graph, start);
    printf("\n");

    while (1) {
        StackItem *currentItem = peek(&history);
        int current = currentItem->vertex;
        int choice;

        printf("\nCurrent location: ");
        printVertex(graph, current);
        printf("\n1. Move to a neighbouring building\n");
        printf("2. Undo last move\n");
        printf("3. Show navigation history\n");
        printf("0. Finish navigation\n");

        choice = readInt("Choice: ");

        if (choice == 0) {
            break;
        } else if (choice == 1) {
            int destination;

            printf("Neighbours of V%d: ", current + 1);
            printNeighborList(graph, current);
            printf("\n");
            destination = readInt("Enter destination vertex ID: ") - 1;

            if (destination < 0 || destination >= graph->vertexCount) {
                printf("Invalid vertex ID.\n");
            } else if (!hasEdge(graph, current, destination)) {
                printf("That building is not directly connected to the current location.\n");
            } else if (!push(&history, destination, NULL)) {
                printf("History stack is full or memory allocation failed.\n");
            } else {
                printf("PUSH V%d | Current: ", destination + 1);
                printVertex(graph, destination);
                printf(" | ");
                printHistory(graph, &history);
            }
        } else if (choice == 2) {
            StackItem removed;

            if (history.count <= 1) {
                printf("You are at the starting location; there is nothing to undo.\n");
            } else {
                pop(&history, &removed);
                undoCount++;
                printf("UNDO #%d POP V%d | Back at: ", undoCount, removed.vertex + 1);
                printVertex(graph, peek(&history)->vertex);
                printf(" | ");
                printHistory(graph, &history);
            }
        } else if (choice == 3) {
            printHistory(graph, &history);
        } else {
            printf("Choose 0, 1, 2, or 3.\n");
        }
    }

    printf("Navigation finished. Final ");
    printHistory(graph, &history);
    stackDestroy(&history);
}

/* ==================== SECTION 5: PROGRAM SETUP AND MAIN MENU ==================== */

int main(void) {
    Graph graph;
    int vertexCount;
    int edgeCount;
    int i;
    int start;
    int stackChoice;
    StackType stackType;

    printf("===============================================\n");
    printf(" CAMPUS NAVIGATION HISTORY & DFS PATHFINDER\n");
    printf("===============================================\n");
    printf("Graph representation: adjacency list (linked list)\n");
    printf("Stack implementations: array or linked list\n\n");

    vertexCount = readInt("Number of buildings (1-50): ");
    while (vertexCount < 1 || vertexCount > MAX_VERTICES) {
        printf("The number of buildings must be between 1 and %d.\n", MAX_VERTICES);
        vertexCount = readInt("Number of buildings (1-50): ");
    }

    initGraph(&graph, vertexCount);

    printf("\nEnter building names. Spaces are allowed.\n");
    for (i = 0; i < vertexCount; i++) {
        char prompt[80];
        snprintf(prompt, sizeof(prompt), "Name of V%d: ", i + 1);
        readLine(prompt, graph.names[i], sizeof(graph.names[i]));
        if (graph.names[i][0] == '\0') {
            snprintf(graph.names[i], sizeof(graph.names[i]), "Building %d", i + 1);
        }
    }

    printf("\nEnter each undirected edge once. Edge weights are not used.\n");
    edgeCount = readInt("Number of edges: ");
    while (edgeCount < 0 || edgeCount > vertexCount * (vertexCount - 1) / 2) {
        printf("Invalid edge count for a simple undirected graph.\n");
        edgeCount = readInt("Number of edges: ");
    }

    for (i = 0; i < edgeCount; ) {
        int u;
        int v;
        int result;

        readEdgePair(i + 1, &u, &v);
        if (u < 1 || u > vertexCount || v < 1 || v > vertexCount) {
            printf("Vertex IDs must be between 1 and %d. Try this edge again.\n", vertexCount);
            continue;
        }

        result = addUndirectedEdge(&graph, u - 1, v - 1);
        if (result == 0) {
            printf("That edge is a duplicate or a self-loop. Try again.\n");
            continue;
        }
        if (result == -1) {
            printf("Memory allocation failed while creating the graph.\n");
            freeGraph(&graph);
            return 1;
        }
        i++;
    }

    printf("\nChoose stack implementation:\n");
    printf("1. Array-based stack\n");
    printf("2. Linked-list-based stack\n");
    stackChoice = readInt("Choice: ");
    while (stackChoice != 1 && stackChoice != 2) {
        printf("Please choose 1 or 2.\n");
        stackChoice = readInt("Choice: ");
    }
    stackType = (stackChoice == 1) ? STACK_ARRAY : STACK_LINKED_LIST;

    start = readInt("Starting vertex ID for DFS (1-based): ") - 1;
    while (start < 0 || start >= vertexCount) {
        printf("Invalid starting vertex.\n");
        start = readInt("Starting vertex ID for DFS (1-based): ") - 1;
    }

    while (1) {
        int choice;

        printf("\n=============== MAIN MENU ===============\n");
        printf("Stack implementation: %s\n",
               stackType == STACK_ARRAY ? "Array" : "Linked List");
        printf("DFS start vertex: V%d (%s)\n", start + 1, graph.names[start]);
        printf("1. Run DFS inspection tour\n");
        printf("2. Navigation history + Undo\n");
        printf("3. Cycle detection report\n");
        printf("4. Dead-end backtracking log\n");
        printf("5. Display adjacency list\n");
        printf("6. Change stack implementation\n");
        printf("7. Change DFS start vertex\n");
        printf("0. Exit\n");
        choice = readInt("Choice: ");

        if (choice == 0) {
            break;
        } else if (choice == 1) {
            runInspectionDFS(&graph, start, stackType, 1, 0);
        } else if (choice == 2) {
            runNavigation(&graph, start, stackType);
        } else if (choice == 3) {
            int cycleStart = readInt("Cycle detection start vertex ID (1-based): ") - 1;
            while (cycleStart < 0 || cycleStart >= vertexCount) {
                printf("Invalid starting vertex.\n");
                cycleStart = readInt("Cycle detection start vertex ID (1-based): ") - 1;
            }
            detectCycles(&graph, cycleStart, stackType);
        } else if (choice == 4) {
            runInspectionDFS(&graph, start, stackType, 0, 1);
        } else if (choice == 5) {
            displayGraph(&graph);
        } else if (choice == 6) {
            stackChoice = readInt("Choose stack: 1 = Array, 2 = Linked List: ");
            while (stackChoice != 1 && stackChoice != 2) {
                printf("Please choose 1 or 2.\n");
                stackChoice = readInt("Choose stack: 1 = Array, 2 = Linked List: ");
            }
            stackType = (stackChoice == 1) ? STACK_ARRAY : STACK_LINKED_LIST;
        } else if (choice == 7) {
            start = readInt("New DFS start vertex ID (1-based): ") - 1;
            while (start < 0 || start >= vertexCount) {
                printf("Invalid starting vertex.\n");
                start = readInt("New DFS start vertex ID (1-based): ") - 1;
            }
        } else {
            printf("Choose a number from 0 to 7.\n");
        }
    }

    freeGraph(&graph);
    printf("Program closed.\n");
    return 0;
}
