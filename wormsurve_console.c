/*
 * ============================================================
 *  WORMSURVE (Worm Survival) - DSA Mini Project in C
 *  Data Structure : Circular QUEUE (array based, FIFO)
 * ============================================================
 *  Idea:
 *   - The worm's body is stored in a queue of (row, col) positions.
 *   - FRONT of queue = TAIL of worm (oldest segment)
 *   - REAR  of queue = HEAD of worm (newest segment)
 *
 *   Normal move : ENQUEUE new head + DEQUEUE old tail (length same)
 *   Eat food    : ENQUEUE new head only               (length + 1)
 *   Hit wall    : DEQUEUE old tail only, head stays   (length - 1)
 *   Length == 0 : GAME OVER
 *
 *  Compile : gcc wormsurve.c -o wormsurve
 *  Run     : ./wormsurve
 * ============================================================
 */

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <ctype.h>

#define N        10          /* arena is N x N                       */
#define MAX      (N * N)     /* queue capacity = number of cells     */
#define MAXFOOD  5           /* maximum food items on arena          */
#define START_LEN 3          /* starting worm length                 */

/* ---------- Data types ---------- */
typedef struct {
    int r, c;                /* row and column of a body segment */
} Pos;

typedef struct {
    Pos data[MAX];           /* array that holds the segments    */
    int front;               /* index of oldest segment (tail)   */
    int rear;                /* index of newest segment (head)   */
    int count;               /* number of elements in the queue  */
} Queue;

/* ---------- Global game state ---------- */
Queue worm;                  /* the worm body                    */
int   wall[N][N];            /* 1 = wall present, 0 = empty      */
Pos   food[MAXFOOD];         /* food positions                   */
int   foodCount = 0;         /* number of food items on arena    */
int   foodCollected = 0;
int   moves = 0;
int   score = 0;
int   gameStarted = 0;       /* a game has been created          */
int   gameOver = 0;
long  savedSeconds = 0;      /* time accumulated before a pause  */
time_t startTime;            /* when current play session began  */

/* ============================================================
 *  QUEUE OPERATIONS (circular queue)
 * ============================================================ */

/* Make the queue empty */
void initQueue(Queue *q) {
    q->front = 0;
    q->rear = -1;
    q->count = 0;
}

int isEmpty(Queue *q) { return q->count == 0; }
int isFull(Queue *q)  { return q->count == MAX; }

/* ENQUEUE: add a new head position at the REAR. Returns 1 on success. */
int enqueue(Queue *q, Pos p) {
    if (isFull(q)) {                              /* overflow check  */
        printf("   [QUEUE OVERFLOW] Cannot ENQUEUE (%d,%d)\n", p.r, p.c);
        return 0;
    }
    q->rear = (q->rear + 1) % MAX;                /* circular move   */
    q->data[q->rear] = p;
    q->count++;
    printf("   [ENQUEUE] (%d,%d) added at REAR (index %d)\n", p.r, p.c, q->rear);
    return 1;
}

/* DEQUEUE: remove the oldest segment from the FRONT. Returns 1 on success. */
int dequeue(Queue *q, Pos *p) {
    if (isEmpty(q)) {                             /* underflow check */
        printf("   [QUEUE UNDERFLOW] Nothing to DEQUEUE\n");
        return 0;
    }
    *p = q->data[q->front];
    printf("   [DEQUEUE] (%d,%d) removed from FRONT (index %d)\n",
           p->r, p->c, q->front);
    q->front = (q->front + 1) % MAX;              /* circular move   */
    q->count--;
    return 1;
}

/* PEEK: show the front (oldest) element without removing it */
int peek(Queue *q, Pos *p) {
    if (isEmpty(q)) {
        printf("   [PEEK] Queue is empty (underflow)\n");
        return 0;
    }
    *p = q->data[q->front];
    return 1;
}

/* DISPLAY: print all queue elements from FRONT to REAR */
void displayQueue(Queue *q) {
    int i, idx;
    printf("\n------------- WORM QUEUE -------------\n");
    if (isEmpty(q)) {
        printf("Queue is EMPTY.  FRONT = -1, REAR = -1, Size = 0\n");
        printf("--------------------------------------\n");
        return;
    }
    printf("FRONT index = %d, REAR index = %d, Size = %d/%d\n",
           q->front, q->rear, q->count, MAX);
    printf("FRONT(tail) -> ");
    for (i = 0; i < q->count; i++) {
        idx = (q->front + i) % MAX;
        printf("(%d,%d) ", q->data[idx].r, q->data[idx].c);
    }
    printf("<- REAR(head)\n");
    Pos p;
    peek(q, &p);
    printf("PEEK (front/tail element) = (%d,%d)\n", p.r, p.c);
    printf("--------------------------------------\n");
}

/* ============================================================
 *  GAME HELPER FUNCTIONS
 * ============================================================ */

/* Is (r,c) occupied by a worm segment? (traverse the queue) */
int isBody(int r, int c) {
    int i, idx;
    for (i = 0; i < worm.count; i++) {
        idx = (worm.front + i) % MAX;
        if (worm.data[idx].r == r && worm.data[idx].c == c) return 1;
    }
    return 0;
}

/* Index of food at (r,c), or -1 if none */
int foodAt(int r, int c) {
    int i;
    for (i = 0; i < foodCount; i++)
        if (food[i].r == r && food[i].c == c) return i;
    return -1;
}

/* Find a random EMPTY cell (no worm, wall or food). Returns 1 if found. */
int randomEmptyCell(Pos *p) {
    Pos list[MAX];
    int n = 0, r, c;
    for (r = 0; r < N; r++)
        for (c = 0; c < N; c++)
            if (!isBody(r, c) && !wall[r][c] && foodAt(r, c) < 0) {
                list[n].r = r;
                list[n].c = c;
                n++;
            }
    if (n == 0) return 0;                  /* arena completely full */
    *p = list[rand() % n];
    return 1;
}

/* CREATE: generate one new food item at an empty position */
int addFood(void) {
    Pos p;
    if (foodCount >= MAXFOOD) {
        printf("   Food limit (%d) reached on the arena.\n", MAXFOOD);
        return 0;
    }
    if (!randomEmptyCell(&p)) {
        printf("   No empty cell available for food.\n");
        return 0;
    }
    food[foodCount++] = p;
    printf("   [FOOD] New food generated at (%d,%d)\n", p.r, p.c);
    return 1;
}

/* CREATE: generate a new wall at an empty position */
void addWall(void) {
    Pos p;
    if (!randomEmptyCell(&p)) {
        printf("   No empty cell available for a wall.\n");
        return;
    }
    wall[p.r][p.c] = 1;
    printf("   [WALL] New wall generated at (%d,%d)\n", p.r, p.c);
}

/* Seconds survived so far */
long survivalTime(int playing) {
    long t = savedSeconds;
    if (playing) t += (long)(time(NULL) - startTime);
    return t;
}

/* Final/current score = 10 per food + 1 per second survived */
void updateScore(int playing) {
    score = foodCollected * 10 + (int)survivalTime(playing);
}

/* READ: draw the arena */
void drawArena(void) {
    int r, c;
    Pos head = {-1, -1};
    if (!isEmpty(&worm)) head = worm.data[worm.rear];

    printf("\n    ");
    for (c = 0; c < N; c++) printf("%d ", c);
    printf("\n   +");
    for (c = 0; c < N; c++) printf("--");
    printf("-+\n");
    for (r = 0; r < N; r++) {
        printf(" %d | ", r);
        for (c = 0; c < N; c++) {
            if (r == head.r && c == head.c)  printf("@ ");   /* head */
            else if (isBody(r, c))           printf("o ");   /* body */
            else if (wall[r][c])             printf("# ");   /* wall */
            else if (foodAt(r, c) >= 0)      printf("* ");   /* food */
            else                             printf(". ");
        }
        printf("|\n");
    }
    printf("   +");
    for (c = 0; c < N; c++) printf("--");
    printf("-+\n");
    printf("  Legend: @ head(REAR)  o body  # wall  * food  . empty\n");
}

/* READ: print statistics */
void showStats(int playing) {
    Pos p;
    updateScore(playing);
    printf("\n========== GAME STATISTICS ==========\n");
    if (!gameStarted) {
        printf("No game started yet.\n");
        printf("=====================================\n");
        return;
    }
    printf("Status         : %s\n", gameOver ? "GAME OVER" :
                                    (playing ? "PLAYING" : "PAUSED"));
    printf("Survival timer : %ld sec\n", survivalTime(playing));
    printf("Moves made     : %d\n", moves);
    printf("Food collected : %d\n", foodCollected);
    printf("Worm length    : %d\n", worm.count);
    printf("Food on arena  : %d\n", foodCount);
    printf("Queue FRONT    : %d   REAR: %d\n", isEmpty(&worm) ? -1 : worm.front,
                                               isEmpty(&worm) ? -1 : worm.rear);
    if (!isEmpty(&worm) && peek(&worm, &p)) {
        printf("Worm tail      : (%d,%d)\n", p.r, p.c);
        printf("Worm head      : (%d,%d)\n", worm.data[worm.rear].r,
                                            worm.data[worm.rear].c);
    }
    printf("Score          : %d\n", score);
    printf("=====================================\n");
}

/* ============================================================
 *  GAME LOGIC
 * ============================================================ */

/* Reset everything to the initial state (does not start playing) */
void resetGame(void) {
    int r, c, i;
    Pos p;
    initQueue(&worm);
    for (r = 0; r < N; r++)
        for (c = 0; c < N; c++) wall[r][c] = 0;
    foodCount = 0;
    foodCollected = 0;
    moves = 0;
    score = 0;
    gameOver = 0;
    savedSeconds = 0;
    gameStarted = 1;

    /* CREATE: initial worm in the middle row, heading right */
    printf("\nCreating initial worm:\n");
    for (i = 0; i < START_LEN; i++) {
        p.r = N / 2;
        p.c = 2 + i;
        enqueue(&worm, p);
    }
    addFood();
    addFood();
}

/* Print a game over message */
void showGameOver(void) {
    gameOver = 1;
    savedSeconds = survivalTime(1);   /* freeze the timer */
    updateScore(0);
    printf("\n*****************************************\n");
    printf("*              GAME OVER                *\n");
    printf("*****************************************\n");
    printf(" The worm has no segments left!\n");
    printf(" Survival timer : %ld sec\n", savedSeconds);
    printf(" Food collected : %d\n", foodCollected);
    printf(" Worm length    : %d\n", worm.count);
    printf(" FINAL SCORE    : %d\n", score);
}

/*
 * UPDATE: move the worm one step in the direction given by key (W/A/S/D).
 * Edges wrap around (leave on one side, appear on the opposite side).
 */
void moveWorm(char key) {
    Pos head = worm.data[worm.rear];
    Pos next = head, removed;
    int fi;

    switch (key) {
        case 'W': next.r = (head.r - 1 + N) % N; break;
        case 'S': next.r = (head.r + 1) % N;     break;
        case 'A': next.c = (head.c - 1 + N) % N; break;
        case 'D': next.c = (head.c + 1) % N;     break;
    }
    moves++;
    printf("\n>> Move %c : head (%d,%d) -> (%d,%d)\n",
           key, head.r, head.c, next.r, next.c);

    /* CASE 1: wall (or own body) -> worm is hurt and shrinks */
    if (wall[next.r][next.c] || isBody(next.r, next.c)) {
        printf("   !! OUCH! The worm hit %s at (%d,%d).\n",
               wall[next.r][next.c] ? "a WALL" : "its own body",
               next.r, next.c);
        dequeue(&worm, &removed);          /* DELETE oldest segment */
        printf("   >> SHRINK: worm length is now %d\n", worm.count);
        if (isEmpty(&worm)) showGameOver();
        return;
    }

    /* CASE 2: food -> grow (ENQUEUE only, no DEQUEUE) */
    fi = foodAt(next.r, next.c);
    if (fi >= 0) {
        enqueue(&worm, next);
        foodCollected++;
        printf("   ** FOOD COLLECTED at (%d,%d)!\n", next.r, next.c);
        printf("   >> GROWTH: oldest segment kept, worm length is now %d\n",
               worm.count);
        food[fi] = food[foodCount - 1];    /* remove eaten food */
        foodCount--;
        addFood();                         /* new food          */
        addWall();                         /* new wall          */
        return;
    }

    /* CASE 3: normal move -> ENQUEUE new head, DEQUEUE old tail */
    if (enqueue(&worm, next))
        dequeue(&worm, &removed);
}

/* Play loop: reads W/A/S/D until the player quits or the game ends */
void playGame(void) {
    char key;
    startTime = time(NULL);
    printf("\nControls: W=Up  A=Left  S=Down  D=Right  Q=Back to menu\n");

    while (1) {
        drawArena();
        printf("  Timer: %lds | Food: %d | Length: %d | FRONT=%d REAR=%d\n",
               survivalTime(1), foodCollected, worm.count,
               worm.front, worm.rear);
        printf("Enter move (W/A/S/D, Q to quit to menu): ");
        if (scanf(" %c", &key) != 1) return;   /* end of input */
        key = (char)toupper((unsigned char)key);

        if (key == 'Q') {
            savedSeconds = survivalTime(1);    /* pause the timer */
            printf("Game paused. Choose 7 in the menu to resume.\n");
            return;
        }
        if (key != 'W' && key != 'A' && key != 'S' && key != 'D') {
            printf("Invalid key! Use only W, A, S, D or Q.\n");
            continue;
        }
        moveWorm(key);
        if (gameOver) { drawArena(); return; }
    }
}

/* ============================================================
 *  MENU
 * ============================================================ */
void printMenu(void) {
    printf("\n=========== WORMSURVE MENU ===========\n");
    printf(" 1. Start New Game\n");
    printf(" 2. Display Worm Queue\n");
    printf(" 3. Display Game Statistics\n");
    printf(" 4. Add Food\n");
    printf(" 5. Reset Game\n");
    printf(" 6. Exit\n");
    printf(" 7. Resume Game\n");
    printf("======================================\n");
    printf("Enter choice: ");
}

int main(void) {
    int choice;
    srand((unsigned)time(NULL));
    initQueue(&worm);

    while (1) {
        printMenu();
        if (scanf("%d", &choice) != 1) {
            int ch;                           /* bad input: clear it */
            if ((ch = getchar()) == EOF) break;
            while (ch != '\n' && ch != EOF) ch = getchar();
            printf("Invalid input! Enter a number from 1 to 7.\n");
            continue;
        }

        switch (choice) {
        case 1:
            resetGame();
            playGame();
            break;
        case 2:
            if (!gameStarted) printf("\nStart a game first (option 1).\n");
            else displayQueue(&worm);
            break;
        case 3:
            showStats(0);
            break;
        case 4:
            if (!gameStarted) printf("\nStart a game first (option 1).\n");
            else if (gameOver) printf("\nGame is over. Reset or start a new game.\n");
            else addFood();
            break;
        case 5:
            resetGame();
            printf("\nGame has been RESET. Choose 7 to play or 1 for a fresh start.\n");
            break;
        case 6:
            printf("\nThanks for playing Wormsurve. Goodbye!\n");
            return 0;
        case 7:
            if (!gameStarted) printf("\nNo game to resume. Choose 1.\n");
            else if (gameOver) printf("\nGame is over. Choose 1 or 5.\n");
            else playGame();
            break;
        default:
            printf("\nInvalid choice! Enter a number from 1 to 7.\n");
        }
    }
    return 0;
}
