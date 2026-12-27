// Team Members: Umer and Jamshaid
// Student IDs: Umer - [260201082], Jamshaid - [260201067]
// Section: [CS 07 A]
// Course: Programming Fundamentals (CS07) - Rush Hour Project

#include "util.h"
#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
// ===========
//  CONSTANTS
// ============
const int GRID        = 20;             // board is GRID x GRID cells
const int CELL        = 40;             // size of one cell in pixels
const int BOARD_X     = 20;             // left edge of the board (pixels)
const int BOARD_Y     = 20;             // bottom edge of the board (pixels)
const int WINDOW_W    = 1020;
const int WINDOW_H    = 840;
const int GAME_TIME_MS   = 180000;      // 3 minutes
const int WIN_SCORE      = 100;
const int TICK_MS        = 12;          // timer period (about 80 fps)
const int MAX_CARS       = 16;
const int START_CARS     = 5;
const int MAX_OBSTACLES  = 12;
const int NUM_OBSTACLES  = 10;
const int MIN_PASSENGERS = 3;
const int MAX_PASSENGERS = 5;
const int BUILDING_CELLS = 140;         // 35% of 400 cells
const int LB_SIZE        = 5;           // leaderboard size
const int MAX_NAME       = 12;
const int MAX_POPUPS     = 10;
const int BUMP_COOLDOWN  = 700;         // ms between two penalties
const int TEXT_SIZE      = 64;          // size of text buffers
const int YELLOW_DELAY    = 110;        // ms per cell, yellow taxi (fast)
const int RED_DELAY       = 170;        // ms per cell, red taxi (slower)
const int CAR_DELAY_START = 420;        // ms per cell, other cars
const int CAR_DELAY_MIN   = 200;
const int CAR_DELAY_STEP  = 35;
// Directions: 0 = up, 1 = right, 2 = down, 3 = left
const int DX[4] = { 0, 1, 0, -1 };
const int DY[4] = { -1, 0, 1, 0 };
enum GameState {
   STATE_MENU, STATE_LEADERBOARD, STATE_TAXI_CHOICE, STATE_COLOR_PICK,
  STATE_NAME_ENTRY, STATE_PLAYING, STATE_PAUSED, STATE_GAME_OVER
};
enum TaxiType { YELLOW_TAXI, RED_TAXI };

// Colours for the other cars (red and yellow are NOT allowed)
const int CAR_COLORS[6] = { DODGER_BLUE, LIME_GREEN, DARK_TURQUOISE,
                            MEDIUM_PURPLE, SEA_GREEN, SLATE_GRAY };

//  DATA STRUCTURES 
struct Vehicle {
    int x, y;           // current cell
    int px, py;         // previous cell (for smooth animation)
    int dir;            // facing direction
    int lastMove;       // game time when it last moved
};
struct Car {
    Vehicle v;
    int colorIndex;
    int lastState;      // overtake helper: 1 = ahead of taxi, -1 = behind
    int lastHeading;
    int lastOvertake;
};
struct Passenger {
    int x, y;
    int destX, destY;
    bool active;
};

struct Obstacle {
  int x, y;
   int type;           // 0 = tree, 1 = box
};

struct Popup {          // floating text such as "+10"
    int x, y;
   char text[20];
int colorIndex;
    int startTime;
  bool active;
};

//  GLOBAL VARIABLES
 
GameState state = STATE_MENU;
int board[GRID][GRID];              // [row][col]: 0 = road, 1 = building

Car cars[MAX_CARS];
int carCount = 0;
int carDelay = CAR_DELAY_START;

Obstacle obstacles[MAX_OBSTACLES];
int obstacleCount = 0;

Passenger passengers[MAX_PASSENGERS];
Popup popups[MAX_POPUPS];

Vehicle taxi;
int taxiType = YELLOW_TAXI;
int taxiDelay = YELLOW_DELAY;
bool carrying = false;
int carryDestX = 0, carryDestY = 0;
int score = 0;
int deliveries = 0;
int gameMs = 0;                     // time played (ms)
int lastTick = 0;
int lastBumpTime = -10000;
bool autoMode = false;
bool playerWon = false;
int lbRank = 0;
char playerName[MAX_NAME + 1] = "";
char statusMsg[TEXT_SIZE] = "";
int statusTime = -10000;
bool arrowDown[4] = { false, false, false, false };
int lastArrow = -1;
int tapDir = -1;
int tapTime = 0;

int autoPathX[GRID * GRID];
int autoPathY[GRID * GRID];
int autoPathLen = 0;
char lbNames[LB_SIZE][MAX_NAME + 1];    
int lbScores[LB_SIZE];
int lbCount = 0;
// counts letters till we hit '\0'
int textLen(const char* s) {
  int n = 0;
 while (s[n] != '\0') n++;
    return n;
}

// copy one string into another
void textCopy(char* dst, const char* src) {
    int i = 0;
 while (src[i] != '\0') { dst[i] = src[i]; i++; }
   dst[i] = '\0';
}

// stick src at the end of dst
void textAppend(char* dst, const char* src) {
  textCopy(dst + textLen(dst), src);
}

// true if both strings match
bool textEqual(const char* a, const char* b) {
    int i = 0;
    while (a[i] != '\0' && a[i] == b[i]) i++;
    return a[i] == b[i];
}

// turns a number into text so we can print it
void intToText(int n, char* out) {
    char tmp[16];
   int len = 0, pos = 0;
   bool negative = (n < 0);
    if (negative) n = -n;
  if (n == 0) tmp[len++] = '0';
    while (n > 0) { tmp[len++] = (char)('0' + n % 10); n /= 10; }
if (negative) out[pos++] = '-';
    while (len > 0) out[pos++] = tmp[--len];
    out[pos] = '\0';
}

// label + number, like "Score: 10"
void makeLabel(char* out, const char* label, int n) {
  char num[16];
 intToText(n, num);
   textCopy(out, label);
  textAppend(out, num);
}
// Jamshaid firST DAY WORK ON Random and grid/pixel helpers
// random number between a and b
int rnd(int a, int b) {
return (int)GetRandInRange(a, b + 1);
}

// is this cell inside the board?
bool inBounds(int x, int y) {
  return x >= 0 && x < GRID && y >= 0 && y < GRID;
}

// column -> x pixel
float cellPixelX(float cx) { return BOARD_X + cx * CELL; }
// row -> y pixel (flipped so row 0 is on top)
float cellPixelY(float cy) { return BOARD_Y + (GRID - 1 - cy) * CELL; }

// shows a message on the side panel
void setMessage(const char* m) {
    textCopy(statusMsg, m);
    statusTime = gameMs;
}
// umer 2nd day work on entity lookup and blocking checks
// which obstacle is here, -1 if none
int obstacleAt(int x, int y) {
    for (int i = 0; i < obstacleCount; i++)
    if (obstacles[i].x == x && obstacles[i].y == y) return i;
    return -1;
}

// which passenger is here, -1 if none
int passengerAt(int x, int y) {
    for (int i = 0; i < MAX_PASSENGERS; i++)
if (passengers[i].active && passengers[i].x == x && passengers[i].y == y) return i;
    return -1;
}

// which car is here, -1 if none
int carAt(int x, int y) {
    for (int i = 0; i < carCount; i++)
if (cars[i].v.x == x && cars[i].v.y == y) return i;
return -1;
}

// how many passengers are still waiting
int waitingPassengers() {
int n = 0;
for (int i = 0; i < MAX_PASSENGERS; i++)
    if (passengers[i].active) n++;
return n;
}
// building, obstacle or passenger in this cell?
bool staticBlocked(int x, int y) {
  return board[y][x] == 1 || obstacleAt(x, y) != -1 || passengerAt(x, y) != -1;
}
// Jamshaid second day work on Floating popup creater.
// makes the little floating text like +10
void addPopup(int x, int y, const char* text, int colorIndex) {
int slot = 0;
 for (int i = 0; i < MAX_POPUPS; i++)
    if (!popups[i].active) { slot = i; break; }
    popups[slot].x = x;
 popups[slot].y = y;
 textCopy(popups[slot].text, text);
 popups[slot].colorIndex = colorIndex;
 popups[slot].startTime = gameMs;
popups[slot].active = true;
}
// umer third day work on BFS road connectivity check
// BFS to check no road gets cut off (ex,ey is treated as blocked)
bool roadsConnected(int ex, int ey) {
 bool seen[GRID][GRID];
 int qx[GRID * GRID], qy[GRID * GRID];
int head = 0, tail = 0, total = 0, reached = 0;
for (int y = 0; y < GRID; y++) {
    for (int x = 0; x < GRID; x++) {
        seen[y][x] = false;
        if (!staticBlocked(x, y) && !(x == ex && y == ey)) total++;
        }
    }
    if (staticBlocked(taxi.x, taxi.y) || (taxi.x == ex && taxi.y == ey)) return false;
    qx[tail] = taxi.x; qy[tail] = taxi.y; tail++;
    seen[taxi.y][taxi.x] = true;
    while (head < tail) {
        int cx = qx[head], cy = qy[head];
        head++;
        reached++;
        for (int d = 0; d < 4; d++) {
         int nx = cx + DX[d], ny = cy + DY[d];
        if (!inBounds(nx, ny) || seen[ny][nx]) continue;
        if (staticBlocked(nx, ny) || (nx == ex && ny == ey)) continue;
        seen[ny][nx] = true;
        qx[tail] = nx; qy[tail] = ny; tail++;
        }
    }
    return reached == total;
}
// Jamshaid third day work on Board and obstacle placement
// puts random buildings on the map without closing roads
void generateBoard() {
for (int y = 0; y < GRID; y++)
    for (int x = 0; x < GRID; x++)
board[y][x] = 0;

obstacleCount = 0;
for (int i = 0; i < MAX_PASSENGERS; i++) passengers[i].active = false;
taxi.x = 0; taxi.y = 0;

int count = 0, attempts = 0;

while (count < BUILDING_CELLS && attempts < 6000) {
        attempts++;
    bool horizontal = (rnd(0, 1) == 0);
    int len = rnd(2, 6);
    int sx = rnd(0, GRID - 1), sy = rnd(0, GRID - 1);
    int placedX[8], placedY[8], placed = 0;
    for (int i = 0; i < len && count + placed < BUILDING_CELLS; i++) {
          int cx = sx + (horizontal ? i : 0);
            int cy = sy + (horizontal ? 0 : i);
        if (!inBounds(cx, cy)) break;
        if (cx == 0 && cy == 0) continue;
       if (board[cy][cx] == 1) continue;
           board[cy][cx] = 1;
            placedX[placed] = cx; placedY[placed] = cy; placed++;
        }
        if (placed == 0) continue;

if (roadsConnected(-1, -1)) count += placed;
        else for (int i = 0; i < placed; i++) board[placedY[i]][placedX[i]] = 0;
    }

    attempts = 0;
    while (count < BUILDING_CELLS && attempts < 20000) {
    attempts++;
        int cx = rnd(0, GRID - 1), cy = rnd(0, GRID - 1);
        if ((cx == 0 && cy == 0) || board[cy][cx] == 1) continue;
        board[cy][cx] = 1;
if (roadsConnected(-1, -1)) count++;
        else board[cy][cx] = 0;
    }
}

// drops trees and boxes on free road cells
void placeObstacles() {
    obstacleCount = 0;
    int tries = 0;
while (obstacleCount < NUM_OBSTACLES && tries < 3000) {
        tries++;
    int x = rnd(0, GRID - 1), y = rnd(0, GRID - 1);
     if (board[y][x] == 1) continue;
        if (x + y <= 2) continue;
     if (obstacleAt(x, y) != -1) continue;
        if (!roadsConnected(x, y)) continue;
       obstacles[obstacleCount].x = x;
        obstacles[obstacleCount].y = y;
        obstacles[obstacleCount].type = rnd(0, 1);
     obstacleCount++;
    }
}
// umer work on car entry & spawning
// can a car move into this cell?
bool carCanEnter(int x, int y) {
 if (!inBounds(x, y)) return false;
    if (board[y][x] == 1) return false;
 if (obstacleAt(x, y) != -1) return false;
if (passengerAt(x, y) != -1) return false;
    if (taxi.x == x && taxi.y == y) return false;
if (carAt(x, y) != -1) return false;
    return true;
}

// adds a car somewhere not too close to our taxi
void spawnCar() {
    if (carCount >= MAX_CARS) return;
    for (int tries = 0; tries < 2000; tries++) {
     int x = rnd(0, GRID - 1), y = rnd(0, GRID - 1);
        if (!carCanEnter(x, y)) continue;
       if (ABS(x - taxi.x) + ABS(y - taxi.y) < 5) continue;

        Car& c = cars[carCount];
      c.v.x = c.v.px = x;
        c.v.y = c.v.py = y;
c.v.dir = rnd(0, 3);
     for (int d = 0; d < 4; d++)
            if (carCanEnter(x + DX[d], y + DY[d])) { c.v.dir = d; break; }
        c.v.lastMove = gameMs - rnd(0, carDelay);
        c.colorIndex = CAR_COLORS[rnd(0, 5)];
        c.lastState = 0;
        c.lastHeading = -1;
        c.lastOvertake = -10000;
carCount++;
        return;
    }
}
// Jamshaid fourth day work on Overtake Detection and Car Movement.
// gives +1 if we passed this car
void checkOvertake(int i) {
    Car& c = cars[i];
    int d = taxi.dir;
    int rx = c.v.x - taxi.x;
    int ry = c.v.y - taxi.y;
    int along = rx * DX[d] + ry * DY[d];
    int side = ABS(rx * DX[(d + 1) % 4] + ry * DY[(d + 1) % 4]);

    if (c.lastHeading != d) c.lastState = 0;
    c.lastHeading = d;

    int st = c.lastState;
    if (side > 1 || ABS(along) > 2) st = 0;
    else if (along > 0) st = 1;
    else if (along < 0) st = -1;

    if (c.lastState == 1 && st == -1 && c.v.dir == d && gameMs - c.lastOvertake > 3000) {
        score += 1;
        c.lastOvertake = gameMs;
        addPopup(taxi.x, taxi.y, "+1 overtake", LIGHT_SKY_BLUE);
    }
    c.lastState = st;
}

// same overtake check for all cars
void checkAllOvertakes() {
    for (int i = 0; i < carCount; i++) checkOvertake(i);
}

// car mostly goes straight, sometimes turns, goes back only if stuck
void moveCar(int i) {
    Car& c = cars[i];
    int freeDirs[4], n = 0;
    int back = (c.v.dir + 2) % 4;

    for (int d = 0; d < 4; d++) {
        if (d == back) continue;
        if (carCanEnter(c.v.x + DX[d], c.v.y + DY[d])) freeDirs[n++] = d;
    }

    int chosen = -1;
    bool forwardOk = carCanEnter(c.v.x + DX[c.v.dir], c.v.y + DY[c.v.dir]);
    if (forwardOk && (n == 1 || rnd(0, 99) < 75)) chosen = c.v.dir;
    else if (n > 0) chosen = freeDirs[rnd(0, n - 1)];
    else if (carCanEnter(c.v.x + DX[back], c.v.y + DY[back])) chosen = back;

    if (chosen != -1) {
        c.v.px = c.v.x;
        c.v.py = c.v.y;
        c.v.x += DX[chosen];
        c.v.y += DY[chosen];
        c.v.dir = chosen;
    }
    c.v.lastMove = gameMs;
    checkOvertake(i);
}

// moves the cars when it's their time
void updateCars() {
    for (int i = 0; i < carCount; i++)
        if (gameMs - cars[i].v.lastMove >= carDelay) moveCar(i);
}
// umer code on passenger checks and spawning
// makes sure we can actually reach next to every passenger
bool allPassengersPickable() {
    for (int i = 0; i < MAX_PASSENGERS; i++) {
        if (!passengers[i].active) continue;
        bool ok = false;
        for (int d = 0; d < 4; d++) {
            int nx = passengers[i].x + DX[d], ny = passengers[i].y + DY[d];
            if (inBounds(nx, ny) && !staticBlocked(nx, ny)) ok = true;
        }
        if (!ok) return false;
    }
    return true;
}

// is this cell already used as a drop spot?
bool isSomeonesDestination(int x, int y) {
    if (carrying && carryDestX == x && carryDestY == y) return true;
    for (int i = 0; i < MAX_PASSENGERS; i++)
        if (passengers[i].active && passengers[i].destX == x && passengers[i].destY == y) return true;
    return false;
}

// new passenger + destination, false if no spot found
bool spawnPassenger() {
    int slot = -1;
    for (int i = 0; i < MAX_PASSENGERS; i++)
        if (!passengers[i].active) { slot = i; break; }
    if (slot == -1) return false;

    for (int tries = 0; tries < 3000; tries++) {
        int x = rnd(0, GRID - 1), y = rnd(0, GRID - 1);
        if (staticBlocked(x, y)) continue;
        if (taxi.x == x && taxi.y == y) continue;
        if (carAt(x, y) != -1) continue;
        if (isSomeonesDestination(x, y)) continue;

        passengers[slot].x = x;
        passengers[slot].y = y;
        passengers[slot].active = true;
        if (!roadsConnected(-1, -1) || !allPassengersPickable()) {
            passengers[slot].active = false;
            continue;
        }

        for (int t = 0; t < 1000; t++) {
            int dx = rnd(0, GRID - 1), dy = rnd(0, GRID - 1);
            if (board[dy][dx] == 1) continue;
            if (obstacleAt(dx, dy) != -1) continue;
            if (dx == x && dy == y) continue;
            if (passengerAt(dx, dy) != -1) continue;
            passengers[slot].destX = dx;
            passengers[slot].destY = dy;
            return true;
        }
        passengers[slot].active = false;
    }
    return false;
}

// always keep minimum passengers on the map
void ensurePassengers() {
    while (waitingPassengers() < MIN_PASSENGERS)
        if (!spawnPassenger()) break;
}
// Jamshaid fifth day work on Leaderboard,Sort,Laod,Save and interest .
// bubble sort, highest score first
void sortScores() {
    for (int i = 0; i < lbCount - 1; i++) {
        for (int j = 0; j < lbCount - 1 - i; j++) {
            if (lbScores[j] < lbScores[j + 1]) {
                int ts = lbScores[j]; lbScores[j] = lbScores[j + 1]; lbScores[j + 1] = ts;
                char tn[MAX_NAME + 1];
                textCopy(tn, lbNames[j]);
                textCopy(lbNames[j], lbNames[j + 1]);
                textCopy(lbNames[j + 1], tn);
            }
        }
    }
}

// reads highscores.txt
void loadScores() {
    lbCount = 0;
    std::ifstream f("highscores.txt");
    if (!f) return;
    while (lbCount < LB_SIZE) {
        f.width(MAX_NAME + 1);
        if (!(f >> lbNames[lbCount])) break;
        if (!(f >> lbScores[lbCount])) break;
        for (int k = 0; lbNames[lbCount][k] != '\0'; k++)
            if (lbNames[lbCount][k] == '_') lbNames[lbCount][k] = ' ';
        lbCount++;
    }
    f.close();
    sortScores();
}

// writes scores back to the file ('_' instead of spaces)
void saveScores() {
    std::ofstream f("highscores.txt");
    for (int i = 0; i < lbCount; i++) {
        char name[MAX_NAME + 1];
        textCopy(name, lbNames[i]);
        for (int k = 0; name[k] != '\0'; k++)
            if (name[k] == ' ') name[k] = '_';
        f << name << " " << lbScores[i] << "\n";
    }
    f.close();
}

// adds our score if it's good enough, returns rank (0 = didn't make it)
int insertScore(const char* name, int sc) {
    loadScores();
    if (sc <= 0) return 0;
    if (lbCount < LB_SIZE) {
        textCopy(lbNames[lbCount], name);
        lbScores[lbCount] = sc;
        lbCount++;
    } else if (sc > lbScores[LB_SIZE - 1]) {
        textCopy(lbNames[LB_SIZE - 1], name);
        lbScores[LB_SIZE - 1] = sc;
    } else {
        return 0;
    }
    sortScores();
    saveScores();
    for (int i = 0; i < lbCount; i++)
        if (textEqual(lbNames[i], name) && lbScores[i] == sc) return i + 1;
    return 0;
}
//umer code on collisions,taxi movement,leveling and pickup/drop
// penalty on crash: 0 obstacle, 1 car, 2 person
void hitSomething(int what) {
    if (gameMs - lastBumpTime < BUMP_COOLDOWN) return;
    lastBumpTime = gameMs;

    int penalty;
    char msg[TEXT_SIZE], pop[20];
    if (what == 2) {
        penalty = 5;
        textCopy(msg, "You hit a person!  -5");
    } else if (what == 1) {
        penalty = (taxiType == RED_TAXI) ? 3 : 2;
        makeLabel(msg, "You hit another car!  -", penalty);
    } else {
        penalty = (taxiType == RED_TAXI) ? 2 : 4;
        makeLabel(msg, "You hit an obstacle!  -", penalty);
    }
    score -= penalty;
    setMessage(msg);
    makeLabel(pop, "-", penalty);
    addPopup(taxi.x, taxi.y, pop, RED);
}

// moves taxi one step if nothing is in the way
bool tryMoveTaxi(int d) {
    taxi.dir = d;
    int nx = taxi.x + DX[d], ny = taxi.y + DY[d];

    if (!inBounds(nx, ny) || board[ny][nx] == 1) return false;
    if (obstacleAt(nx, ny) != -1)  { hitSomething(0); return false; }
    if (carAt(nx, ny) != -1)       { hitSomething(1); return false; }
    if (passengerAt(nx, ny) != -1) { hitSomething(2); return false; }

    taxi.px = taxi.x;
    taxi.py = taxi.y;
    taxi.x = nx;
    taxi.y = ny;
    taxi.lastMove = gameMs;
    checkAllOvertakes();
    return true;
}

// one more car and faster traffic
void levelUp() {
    spawnCar();
    carDelay -= CAR_DELAY_STEP;
    if (carDelay < CAR_DELAY_MIN) carDelay = CAR_DELAY_MIN;
    setMessage("Traffic is getting heavier and faster!");
}

// space key action: pick up or drop the passenger
void pickOrDrop() {
    if (!carrying) {
        for (int d = 0; d < 4; d++) {
            int idx = passengerAt(taxi.x + DX[d], taxi.y + DY[d]);
            if (idx == -1) continue;
            carrying = true;
            carryDestX = passengers[idx].destX;
            carryDestY = passengers[idx].destY;
            passengers[idx].active = false;
            ensurePassengers();
            setMessage("Passenger on board! Go to the GREEN square.");
            addPopup(taxi.x, taxi.y, "Pick up!", LIGHT_GREEN);
            return;
        }
        setMessage("No passenger next to the taxi.");
    } else {
        if (taxi.x == carryDestX && taxi.y == carryDestY) {
            carrying = false;
            score += 10;
            deliveries++;
            addPopup(taxi.x, taxi.y, "+10", GOLD);
            setMessage("Passenger delivered!  +10");
            if (deliveries % 2 == 0) levelUp();
            if (waitingPassengers() < MAX_PASSENGERS && rnd(0, 1) == 0) spawnPassenger();
            ensurePassengers();
        } else {
            setMessage("This is not the destination (GREEN square).");
        }
    }
}
// Jamshaid sixth day work on BFS Pathfinding and auto-drive .
// BFS shortest path, gives back the first direction (-1 if none)
int findPath(bool avoidCars) {
    bool seen[GRID][GRID];
    int parentX[GRID][GRID], parentY[GRID][GRID];
    int qx[GRID * GRID], qy[GRID * GRID];
    int head = 0, tail = 0;

    for (int y = 0; y < GRID; y++)
        for (int x = 0; x < GRID; x++) seen[y][x] = false;

    qx[tail] = taxi.x; qy[tail] = taxi.y; tail++;
    seen[taxi.y][taxi.x] = true;
    autoPathLen = 0;

    while (head < tail) {
        int cx = qx[head], cy = qy[head];
        head++;

        bool goal = false;
        if (carrying) {
            goal = (cx == carryDestX && cy == carryDestY);
        } else {
            for (int d = 0; d < 4; d++)
                if (passengerAt(cx + DX[d], cy + DY[d]) != -1) goal = true;
        }

        if (goal) {
            int len = 0;
            int tx[GRID * GRID], ty[GRID * GRID];
            int px = cx, py = cy;
            while (!(px == taxi.x && py == taxi.y)) {
                tx[len] = px; ty[len] = py; len++;
                int nx = parentX[py][px], ny = parentY[py][px];
                px = nx; py = ny;
            }
            for (int i = 0; i < len; i++) {
                autoPathX[i] = tx[len - 1 - i];
                autoPathY[i] = ty[len - 1 - i];
            }
            autoPathLen = len;
            if (len == 0) return -1;
            for (int d = 0; d < 4; d++)
                if (taxi.x + DX[d] == autoPathX[0] && taxi.y + DY[d] == autoPathY[0]) return d;
            return -1;
        }

        for (int d = 0; d < 4; d++) {
            int nx = cx + DX[d], ny = cy + DY[d];
            if (!inBounds(nx, ny) || seen[ny][nx]) continue;
            if (staticBlocked(nx, ny)) continue;
            if (avoidCars && carAt(nx, ny) != -1) continue;
            seen[ny][nx] = true;
            parentX[ny][nx] = cx;
            parentY[ny][nx] = cy;
            qx[tail] = nx; qy[tail] = ny; tail++;
        }
    }
    return -1;
}

// the auto mode, drives and picks/drops by itself
void autoDrive() {
    if (!carrying) {
        for (int d = 0; d < 4; d++)
            if (passengerAt(taxi.x + DX[d], taxi.y + DY[d]) != -1) { pickOrDrop(); break; }
    } else if (taxi.x == carryDestX && taxi.y == carryDestY) {
        pickOrDrop();
    }

    int dir = findPath(true);
    if (dir == -1) dir = findPath(false);
    if (dir == -1) return;

    if (gameMs - taxi.lastMove < taxiDelay) return;
    if (carAt(taxi.x + DX[dir], taxi.y + DY[dir]) != -1) { taxi.dir = dir; return; }
    tryMoveTaxi(dir);
}
// umer code on game flow and manal driving
// forget all pressed arrows
void resetKeys() {
    for (int i = 0; i < 4; i++) arrowDown[i] = false;
    lastArrow = -1;
    tapDir = -1;
}

// reset everything and make a new map
void startGame() {
    taxiDelay = (taxiType == RED_TAXI) ? RED_DELAY : YELLOW_DELAY;
    taxi.x = taxi.px = 0;
    taxi.y = taxi.py = 0;
    taxi.dir = 1;
    taxi.lastMove = -10000;

    score = 0;
    deliveries = 0;
    gameMs = 0;
    carrying = false;
    autoMode = false;
    playerWon = false;
    lbRank = 0;
    carDelay = CAR_DELAY_START;
    lastBumpTime = -10000;
    statusMsg[0] = '\0';
    autoPathLen = 0;
    carCount = 0;
    for (int i = 0; i < MAX_POPUPS; i++) popups[i].active = false;
    resetKeys();

    generateBoard();
    placeObstacles();
    for (int i = 0; i < START_CARS; i++) spawnCar();
    int n = rnd(MIN_PASSENGERS, MAX_PASSENGERS);
    for (int i = 0; i < n; i++) spawnPassenger();
    ensurePassengers();

    setMessage("Find a passenger and press SPACEBAR next to them.");
    state = STATE_PLAYING;
}

// check if we won and save the score
void endGame() {
    resetKeys();
    playerWon = (score >= WIN_SCORE);
    lbRank = insertScore(playerName, score);
    state = STATE_GAME_OVER;
}

// drive using arrow keys
void handleManualDriving() {
    if (gameMs - taxi.lastMove < taxiDelay) return;

    int d = -1;
    if (lastArrow != -1 && arrowDown[lastArrow]) d = lastArrow;
    else if (tapDir != -1 && gameMs - tapTime < 300) d = tapDir;
    if (d == -1) return;

    tapDir = -1;
    tryMoveTaxi(d);
}

// one game tick: taxi, cars, popups
void updateGame() {
    if (autoMode) autoDrive();
    else handleManualDriving();

    updateCars();

    for (int i = 0; i < MAX_POPUPS; i++)
        if (popups[i].active && gameMs - popups[i].startTime > 1000) popups[i].active = false;
}

// Jamshaid seventh day work on  Bitmap, stroke and shade drawing helpers.
// prints text at x,y
void DrawText(float x, float y, const char* s, float* color, void* font) {
    glColor3fv(color);
    glRasterPos2f(x, y);
    for (int i = 0; s[i] != '\0'; i++) glutBitmapCharacter(font, s[i]);
}

// width of text in pixels
float TextWidth(const char* s, void* font) {
    return (float)glutBitmapLength(font, (const unsigned char*)s);
}

// same as DrawText but centered
void DrawTextCentered(float cx, float y, const char* s, float* color, void* font) {
    DrawText(cx - TextWidth(s, font) / 2.0f, y, s, color, font);
}

// prints a label with a number
void DrawLabelNum(float x, float y, const char* label, int n, float* color, void* font) {
    char buf[TEXT_SIZE];
    makeLabel(buf, label, n);
    DrawText(x, y, buf, color, font);
}

// width of the big stroke text
float StrokeWidth(const char* s, float scale) {
    return glutStrokeLength(GLUT_STROKE_ROMAN, (const unsigned char*)s) * scale;
}

// big text, used for headings
void DrawStroke(float x, float y, float scale, const char* s, float* color, float lineWidth) {
    glPushMatrix();
    glLoadIdentity();
    glColor3fv(color);
    glLineWidth(lineWidth);
    glTranslatef(x, y, 0);
    glScalef(scale, scale, 1);
    for (int i = 0; s[i] != '\0'; i++) glutStrokeCharacter(GLUT_STROKE_ROMAN, s[i]);
    glPopMatrix();
}

// big text but centered
void DrawStrokeCentered(float cx, float y, float scale, const char* s, float* color, float lw) {
    DrawStroke(cx - StrokeWidth(s, scale) / 2.0f, y, scale, s, color, lw);
}

// dark see-through layer behind pause/game over
void DrawShade(float x, float y, float w, float h, float alpha) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.0f, 0.0f, 0.0f, alpha);
    glBegin(GL_QUADS);
        glVertex2f(x, y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + h);
        glVertex2f(x, y + h);
    glEnd();
    glDisable(GL_BLEND);
}
// umer code on vehicle coordinates and sprite drawing
float vCx = 0, vCy = 0, vScale = 1;
int vDir = 1;
// rotates car points according to its direction
void toScreen(float u, float v, float& sx, float& sy) {
    u *= vScale;
    v *= vScale;
    if (vDir == 1)      { sx = vCx + u; sy = vCy + v; }
    else if (vDir == 3) { sx = vCx - u; sy = vCy - v; }
    else if (vDir == 0) { sx = vCx - v; sy = vCy + u; }
    else                { sx = vCx + v; sy = vCy - u; }
}

// draws one rectangle part of the car
void vRect(float u, float v, float len, float wid, float* col, float radius) {
    float x1, y1, x2, y2;
    toScreen(u, v, x1, y1);
    toScreen(u + len, v + wid, x2, y2);
    float minx = MIN(x1, x2), miny = MIN(y1, y2);
    float w = ABS(x2 - x1), h = ABS(y2 - y1);
    if (radius > 0) DrawRoundRect(minx, miny, w, h, col, radius * vScale);
    else DrawRectangle((int)minx, (int)miny, (int)w, (int)h, col);
}

// full car: wheels, windows, lights (and taxi stripes)
void drawVehicle(float cx, float cy, int dir, float* body, bool isTaxi, float scale) {
    vCx = cx; vCy = cy; vDir = dir; vScale = scale;

    float wx, wy;
    for (int a = -1; a <= 1; a += 2) {
        for (int b = -1; b <= 1; b += 2) {
            toScreen(10.0f * a, 10.0f * b, wx, wy);
            DrawCircle(wx, wy, 4.5f * scale, colors[BLACK]);
        }
    }

    vRect(-17, -9, 34, 18, body, 5);
    float roof[3] = { body[0] * 0.75f, body[1] * 0.75f, body[2] * 0.75f };
    vRect(-8, -7, 11, 14, roof, 0);
    vRect(3, -7, 7, 14, colors[LIGHT_SKY_BLUE], 0);
    vRect(-13, -7, 5, 14, colors[LIGHT_SKY_BLUE], 0);
    vRect(15, -8, 2, 4, colors[LIGHT_YELLOW], 0);
    vRect(15, 4, 2, 4, colors[LIGHT_YELLOW], 0);
    vRect(-17, -8, 2, 4, colors[DARK_RED], 0);
    vRect(-17, 4, 2, 4, colors[DARK_RED], 0);

    if (isTaxi) {
        vRect(-6, -3, 7, 6, colors[WHITE], 0);
        vRect(-4, -1, 3, 2, colors[BLACK], 0);
        vRect(-14, -9, 28, 2, colors[BLACK], 0);
        vRect(-14, 7, 28, 2, colors[BLACK], 0);
    }
}

//Jamshaid eighth day work on Passenger, tree, box and vehicle interpolation.
// stick man
void drawPassenger(float px, float py) {
    DrawCircle(px + 20, py + 31, 5, colors[BLACK]);
    DrawLine((int)px + 20, (int)py + 26, (int)px + 20, (int)py + 14, 3, colors[BLACK]);
    DrawLine((int)px + 12, (int)py + 21, (int)px + 28, (int)py + 21, 3, colors[BLACK]);
    DrawLine((int)px + 20, (int)py + 14, (int)px + 14, (int)py + 5, 3, colors[BLACK]);
    DrawLine((int)px + 20, (int)py + 14, (int)px + 26, (int)py + 5, 3, colors[BLACK]);
}

// draws a tree
void drawTree(float px, float py) {
    DrawRectangle((int)px + 17, (int)py + 5, 7, 14, colors[SADDLE_BROWN]);
    DrawCircle(px + 20, py + 25, 11, colors[FOREST_GREEN]);
    DrawCircle(px + 12, py + 19, 8, colors[GREEN]);
    DrawCircle(px + 28, py + 19, 8, colors[GREEN]);
}

// draws a box
void drawBox(float px, float py) {
    DrawRectangle((int)px + 6, (int)py + 6, 28, 28, colors[SADDLE_BROWN]);
    DrawRectangle((int)px + 8, (int)py + 8, 24, 24, colors[SANDY_BROWN]);
    DrawRectangle((int)px + 8, (int)py + 18, 24, 4, colors[PERU]);
    DrawRectangle((int)px + 18, (int)py + 8, 4, 24, colors[PERU]);
}

// in-between position so movement looks smooth
void vehicleCentre(const Vehicle& v, int duration, float& sx, float& sy) {
    float t = (gameMs - v.lastMove) / (float)duration;
    if (t > 1) t = 1;
    if (t < 0) t = 0;
    sx = cellPixelX(v.px + (v.x - v.px) * t) + CELL / 2.0f;
    sy = cellPixelY(v.py + (v.y - v.py) * t) + CELL / 2.0f;
}

// red or yellow
float* taxiColor() {
    return (taxiType == RED_TAXI) ? colors[RED] : colors[YELLOW];
}
// umer code on board, destination, path preview, popups and world renderer
// roads and buildings with windows
void drawBoard() {
    DrawRectangle(BOARD_X - 6, BOARD_Y - 6, GRID * CELL + 12, GRID * CELL + 12, colors[DIM_GRAY]);
    DrawRectangle(BOARD_X, BOARD_Y, GRID * CELL, GRID * CELL, colors[SILVER]);

    for (int y = 0; y < GRID; y++)
        for (int x = 0; x < GRID; x++)
            if (board[y][x] == 0)
                DrawSquare((int)cellPixelX(x), (int)cellPixelY(y), CELL, colors[WHITE]);

    for (int y = 0; y < GRID; y++) {
        for (int x = 0; x < GRID; x++) {
            if (board[y][x] != 1) continue;
            int px = (int)cellPixelX(x), py = (int)cellPixelY(y);
            DrawRectangle(px, py, CELL, CELL, colors[BLACK]);
            for (int wx = 0; wx < 2; wx++) {
                for (int wy = 0; wy < 2; wy++) {
                    bool lit = ((x * 7 + y * 13 + wx * 3 + wy * 5) % 5 == 0);
                    DrawRectangle(px + 7 + wx * 18, py + 7 + wy * 18, 9, 9,
                                  lit ? colors[GOLDEN_ROD] : colors[DARK_SLATE_GRAY]);
                }
            }
        }
    }
}

// blinking green drop spot
void drawDestination() {
    if (!carrying) return;
    int px = (int)cellPixelX(carryDestX), py = (int)cellPixelY(carryDestY);
    bool blink = ((gameMs / 150) % 2 == 0);
    DrawSquare(px, py, CELL, colors[GREEN]);
    DrawRectangle(px + 5, py + 5, CELL - 10, CELL - 10, blink ? colors[LIME] : colors[LIGHT_GREEN]);
    DrawLine(px + 15, py + 8, px + 15, py + 32, 3, colors[DARK_GREEN]);
    DrawTriangle(px + 15, py + 32, px + 15, py + 20, px + 30, py + 26, colors[DARK_GREEN]);
}

// blue dots showing the auto path
void drawPathPreview() {
    if (!autoMode) return;
    for (int i = 0; i < autoPathLen; i++)
        DrawCircle(cellPixelX(autoPathX[i]) + CELL / 2.0f, cellPixelY(autoPathY[i]) + CELL / 2.0f,
                   4, colors[DODGER_BLUE]);
}

// floating texts that go up
void drawPopups() {
    for (int i = 0; i < MAX_POPUPS; i++) {
        if (!popups[i].active) continue;
        float age = (gameMs - popups[i].startTime) / 1000.0f;
        float px = cellPixelX(popups[i].x) - 6;
        float py = cellPixelY(popups[i].y) + CELL + age * 40;
        DrawText(px + 1, py - 1, popups[i].text, colors[BLACK], GLUT_BITMAP_HELVETICA_18);
        DrawText(px, py, popups[i].text, colors[popups[i].colorIndex], GLUT_BITMAP_HELVETICA_18);
    }
}

// draws everything on the board
void drawWorld() {
    drawBoard();
    drawDestination();
    drawPathPreview();

    for (int i = 0; i < obstacleCount; i++) {
        float px = cellPixelX(obstacles[i].x), py = cellPixelY(obstacles[i].y);
        if (obstacles[i].type == 0) drawTree(px, py);
        else drawBox(px, py);
    }

    for (int i = 0; i < MAX_PASSENGERS; i++) {
        if (!passengers[i].active) continue;
        float px = cellPixelX(passengers[i].x), py = cellPixelY(passengers[i].y);
        drawPassenger(px, py);
        if (!carrying && ABS(passengers[i].x - taxi.x) + ABS(passengers[i].y - taxi.y) == 1)
            DrawText(px - 2, py + CELL - 4, "SPACE", colors[DODGER_BLUE], GLUT_BITMAP_HELVETICA_12);
    }

    float sx, sy;
    for (int i = 0; i < carCount; i++) {
        vehicleCentre(cars[i].v, carDelay, sx, sy);
        drawVehicle(sx, sy, cars[i].v.dir, colors[cars[i].colorIndex], false, 1.0f);
    }
    vehicleCentre(taxi, taxiDelay, sx, sy);
    drawVehicle(sx, sy, taxi.dir, taxiColor(), true, 1.0f);

    drawPopups();
}

// Jamshaid ninth day work on Side HUD Panel .
// right side panel (score, time, controls etc)
void drawHUD() {
    float panelX = BOARD_X + GRID * CELL + 20;
    DrawRoundRect(panelX - 8, 20, 178, 800, colors[MIDNIGHT_BLUE], 10);
    float x = panelX + 4;
    void* small = GLUT_BITMAP_HELVETICA_12;
    void* mid = GLUT_BITMAP_HELVETICA_18;

    DrawStroke(x, 785, 0.16f, "RUSH HOUR", colors[GOLD], 2);

    DrawText(x, 750, "PLAYER", colors[LIGHT_STEEL_BLUE], small);
    DrawText(x, 730, playerName, colors[WHITE], mid);

    DrawText(x, 700, "TAXI", colors[LIGHT_STEEL_BLUE], small);
    DrawText(x, 680, (taxiType == RED_TAXI) ? "Red (slower)" : "Yellow (fast)", colors[WHITE], mid);

    char buf[TEXT_SIZE];
    makeLabel(buf, "SCORE   (goal ", WIN_SCORE);
    textAppend(buf, ")");
    DrawText(x, 645, buf, colors[LIGHT_STEEL_BLUE], small);
    char num[16];
    intToText(score, num);
    DrawText(x, 615, num, score >= WIN_SCORE ? colors[LIME] : colors[WHITE], GLUT_BITMAP_TIMES_ROMAN_24);
    int bar = score < 0 ? 0 : (score > WIN_SCORE ? WIN_SCORE : score);
    DrawRectangle((int)x, 595, 150, 10, colors[DARK_SLATE_GRAY]);
    if (bar > 0) DrawRectangle((int)x, 595, bar * 150 / WIN_SCORE, 10, colors[LIME_GREEN]);

    int left = (GAME_TIME_MS - gameMs) / 1000;
    if (left < 0) left = 0;
    char secs[16], mins[16];
    intToText(left % 60, secs);
    intToText(left / 60, mins);
    textCopy(buf, mins);
    textAppend(buf, ":");
    if (textLen(secs) < 2) textAppend(buf, "0");
    textAppend(buf, secs);
    DrawText(x, 560, "TIME LEFT", colors[LIGHT_STEEL_BLUE], small);
    DrawText(x, 530, buf, left <= 30 ? colors[RED] : colors[WHITE], GLUT_BITMAP_TIMES_ROMAN_24);
    int tw = (GAME_TIME_MS - gameMs) / (GAME_TIME_MS / 150);
    if (tw < 0) tw = 0;
    DrawRectangle((int)x, 510, 150, 10, colors[DARK_SLATE_GRAY]);
    if (tw > 0) DrawRectangle((int)x, 510, tw, 10, left <= 30 ? colors[RED] : colors[DEEP_SKY_BLUE]);

    DrawLabelNum(x, 470, "Delivered: ", deliveries, colors[WHITE], small);
    DrawLabelNum(x, 452, "Other cars: ", carCount, colors[WHITE], small);
    DrawLabelNum(x, 434, "Waiting passengers: ", waitingPassengers(), colors[WHITE], small);

    if (carrying) {
        DrawRectangle((int)x - 4, 385, 160, 36, colors[DARK_GREEN]);
        DrawText(x, 405, "Passenger on board", colors[WHITE], small);
        DrawText(x, 391, "Go to the GREEN square", colors[LIGHT_GREEN], small);
    } else {
        DrawRectangle((int)x - 4, 385, 160, 36, colors[DARK_SLATE_GRAY]);
        DrawText(x, 405, "Taxi is empty", colors[WHITE], small);
        DrawText(x, 391, "Find a passenger", colors[LIGHT_STEEL_BLUE], small);
    }

    DrawText(x, 355, "MODE", colors[LIGHT_STEEL_BLUE], small);
    DrawText(x, 335, autoMode ? "AUTO (shortest path)" : "MANUAL",
             autoMode ? colors[DODGER_BLUE] : colors[WHITE], small);

    if (gameMs - statusTime < 3500 && statusMsg[0] != '\0') {
        char a[TEXT_SIZE], b[TEXT_SIZE];
        textCopy(a, statusMsg);
        b[0] = '\0';
        if (textLen(a) > 24) {
            int cut = -1;
            for (int i = 0; i < 24; i++) if (a[i] == ' ') cut = i;
            if (cut > 0) { textCopy(b, a + cut + 1); a[cut] = '\0'; }
        }
        DrawText(x, 290, a, colors[GOLD], small);
        DrawText(x, 274, b, colors[GOLD], small);
    }

    DrawText(x, 215, "CONTROLS", colors[LIGHT_STEEL_BLUE], small);
    DrawText(x, 195, "Arrows : drive", colors[WHITE], small);
    DrawText(x, 177, "Space  : pick up / drop", colors[WHITE], small);
    DrawText(x, 159, "A      : auto mode", colors[WHITE], small);
    DrawText(x, 141, "P      : pause", colors[WHITE], small);
    DrawText(x, 123, "Esc    : main menu", colors[WHITE], small);

    DrawText(x, 85, "Penalties", colors[LIGHT_STEEL_BLUE], small);
    if (taxiType == RED_TAXI) DrawText(x, 67, "Obstacle -2  Car -3", colors[WHITE], small);
    else DrawText(x, 67, "Obstacle -4  Car -2", colors[WHITE], small);
    DrawText(x, 49, "Person -5   Overtake +1", colors[WHITE], small);
}
// umer code on Menu screens 
// moving city background for menus
void drawMenuBackdrop() {
    glClearColor(0.05f, 0.06f, 0.11f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    for (int i = 0; i < 26; i++) {
        int h = 90 + (i * 53) % 150;
        int px = i * 40;
        DrawRectangle(px, 110, 36, h, colors[(i % 2) ? MIDNIGHT_BLUE : DARK_SLATE_BLUE]);
        for (int wy = 0; wy < h - 20; wy += 22) {
            for (int wx = 0; wx < 2; wx++) {
                bool lit = ((i * 5 + wy / 22 * 3 + wx) % 4 != 0);
                DrawRectangle(px + 6 + wx * 16, 120 + wy, 8, 10,
                              lit ? colors[GOLDEN_ROD] : colors[DARK_SLATE_GRAY]);
            }
        }
    }

    DrawRectangle(0, 0, WINDOW_W, 110, colors[DIM_GRAY]);
    DrawRectangle(0, 100, WINDOW_W, 10, colors[GRAY]);
    int t = glutGet(GLUT_ELAPSED_TIME);
    int off = (t / 8) % 80;
    for (int x = -80; x < WINDOW_W; x += 80)
        DrawRectangle(x + off, 52, 40, 6, colors[WHITE]);
    float yx = (float)((t * 18 / 100) % (WINDOW_W + 200)) - 100;
    float rx = (float)(WINDOW_W + 100 - (t * 12 / 100) % (WINDOW_W + 200));
    drawVehicle(yx, 80, 1, colors[YELLOW], true, 1.4f);
    drawVehicle(rx, 28, 3, colors[RED], true, 1.4f);
}

// RUSH HOUR title
void drawMenuTitle() {
    float cx = WINDOW_W / 2.0f;
    DrawStrokeCentered(cx + 4, 596, 1.1f, "RUSH HOUR", colors[BLACK], 12);
    DrawStrokeCentered(cx, 600, 1.1f, "RUSH HOUR", colors[GOLD], 10);
    DrawTextCentered(cx, 555, "Be the fastest taxi driver in town!", colors[LIGHT_STEEL_BLUE],
                     GLUT_BITMAP_TIMES_ROMAN_24);
}

// one menu button
void drawMenuItem(float y, const char* key, const char* label) {
    float cx = WINDOW_W / 2.0f;
    DrawRoundRect(cx - 230, y - 14, 460, 46, colors[MIDNIGHT_BLUE], 10);
    DrawRoundRect(cx - 220, y - 8, 56, 34, colors[GOLD], 8);
    DrawTextCentered(cx - 192, y + 2, key, colors[BLACK], GLUT_BITMAP_HELVETICA_18);
    DrawText(cx - 140, y + 2, label, colors[WHITE], GLUT_BITMAP_TIMES_ROMAN_24);
}

// main menu screen
void drawMainMenu() {
    float cx = WINDOW_W / 2.0f;
    drawMenuBackdrop();
    drawMenuTitle();
    drawMenuItem(470, "1", "Start Game");
    drawMenuItem(400, "2", "Leaderboard");
    drawMenuItem(330, "Esc", "Exit");
    DrawTextCentered(cx, 250, "Made by Umer & Jamshaid", colors[WHITE], GLUT_BITMAP_HELVETICA_18);
    DrawTextCentered(cx, 228, "CS07 - Programming Fundamentals", colors[LIGHT_STEEL_BLUE], GLUT_BITMAP_HELVETICA_12);
}

// top 5 scores screen
void drawLeaderboard() {
    float cx = WINDOW_W / 2.0f;
    drawMenuBackdrop();
    DrawStrokeCentered(cx, 640, 0.6f, "LEADERBOARD", colors[GOLD], 6);
    DrawRoundRect(cx - 300, 270, 600, 330, colors[MIDNIGHT_BLUE], 14);
    DrawText(cx - 260, 560, "RANK", colors[LIGHT_STEEL_BLUE], GLUT_BITMAP_HELVETICA_18);
    DrawText(cx - 160, 560, "PLAYER", colors[LIGHT_STEEL_BLUE], GLUT_BITMAP_HELVETICA_18);
    DrawText(cx + 170, 560, "SCORE", colors[LIGHT_STEEL_BLUE], GLUT_BITMAP_HELVETICA_18);
    for (int i = 0; i < LB_SIZE; i++) {
        float y = 515 - i * 52;
        float* col = (i == 0) ? colors[GOLD] : colors[WHITE];
        DrawLabelNum(cx - 250, y, "#", i + 1, col, GLUT_BITMAP_TIMES_ROMAN_24);
        if (i < lbCount) {
            DrawText(cx - 160, y, lbNames[i], col, GLUT_BITMAP_TIMES_ROMAN_24);
            DrawLabelNum(cx + 175, y, "", lbScores[i], col, GLUT_BITMAP_TIMES_ROMAN_24);
        } else {
            DrawText(cx - 160, y, "---", colors[GRAY], GLUT_BITMAP_TIMES_ROMAN_24);
            DrawText(cx + 175, y, "---", colors[GRAY], GLUT_BITMAP_TIMES_ROMAN_24);
        }
    }
    if (lbCount == 0)
        DrawTextCentered(cx, 235, "No scores yet - be the first!", colors[LIGHT_STEEL_BLUE], GLUT_BITMAP_HELVETICA_18);
    DrawTextCentered(cx, 190, "Press Enter or Esc to go back", colors[WHITE], GLUT_BITMAP_HELVETICA_18);
}

// random colour or choose yourself
void drawTaxiChoice() {
    float cx = WINDOW_W / 2.0f;
    drawMenuBackdrop();
    drawMenuTitle();
    DrawTextCentered(cx, 520, "How do you want to get your taxi?", colors[WHITE], GLUT_BITMAP_TIMES_ROMAN_24);
    drawMenuItem(450, "1", "Random taxi colour");
    drawMenuItem(380, "2", "I will choose myself");
    DrawTextCentered(cx, 300, "Esc : back", colors[LIGHT_STEEL_BLUE], GLUT_BITMAP_HELVETICA_18);
}

// pick yellow or red taxi
void drawColorPick() {
    float cx = WINDOW_W / 2.0f;
    drawMenuBackdrop();
    DrawTextCentered(cx, 650, "Choose your taxi", colors[GOLD], GLUT_BITMAP_TIMES_ROMAN_24);

    DrawRoundRect(cx - 400, 280, 360, 320, colors[MIDNIGHT_BLUE], 14);
    drawVehicle(cx - 220, 500, 1, colors[YELLOW], true, 3.2f);
    DrawTextCentered(cx - 220, 430, "[ Y ]  YELLOW TAXI", colors[YELLOW], GLUT_BITMAP_HELVETICA_18);
    DrawTextCentered(cx - 220, 395, "Faster driving", colors[WHITE], GLUT_BITMAP_HELVETICA_12);
    DrawTextCentered(cx - 220, 370, "Hit obstacle: -4", colors[WHITE], GLUT_BITMAP_HELVETICA_12);
    DrawTextCentered(cx - 220, 350, "Hit car: -2", colors[WHITE], GLUT_BITMAP_HELVETICA_12);

    DrawRoundRect(cx + 40, 280, 360, 320, colors[MIDNIGHT_BLUE], 14);
    drawVehicle(cx + 220, 500, 1, colors[RED], true, 3.2f);
    DrawTextCentered(cx + 220, 430, "[ R ]  RED TAXI", colors[RED], GLUT_BITMAP_HELVETICA_18);
    DrawTextCentered(cx + 220, 395, "Slower driving", colors[WHITE], GLUT_BITMAP_HELVETICA_12);
    DrawTextCentered(cx + 220, 370, "Hit obstacle: -2", colors[WHITE], GLUT_BITMAP_HELVETICA_12);
    DrawTextCentered(cx + 220, 350, "Hit car: -3", colors[WHITE], GLUT_BITMAP_HELVETICA_12);

    DrawTextCentered(cx, 230, "Esc : back", colors[LIGHT_STEEL_BLUE], GLUT_BITMAP_HELVETICA_18);
}

// type your name here
void drawNameEntry() {
    float cx = WINDOW_W / 2.0f;
    drawMenuBackdrop();
    DrawTextCentered(cx, 650, "Your taxi", colors[GOLD], GLUT_BITMAP_TIMES_ROMAN_24);
    drawVehicle(cx, 570, 1, taxiColor(), true, 3.0f);
    DrawTextCentered(cx, 500, (taxiType == RED_TAXI) ? "RED TAXI" : "YELLOW TAXI", colors[WHITE], GLUT_BITMAP_HELVETICA_18);

    DrawTextCentered(cx, 440, "Enter your name and press Enter", colors[WHITE], GLUT_BITMAP_TIMES_ROMAN_24);
    DrawRoundRect(cx - 200, 355, 400, 50, colors[WHITE], 10);
    char shown[TEXT_SIZE];
    textCopy(shown, playerName);
    if ((glutGet(GLUT_ELAPSED_TIME) / 400) % 2 == 0) textAppend(shown, "|");
    DrawText(cx - 185, 370, shown, colors[BLACK], GLUT_BITMAP_TIMES_ROMAN_24);
    DrawTextCentered(cx, 310, "Esc : back", colors[LIGHT_STEEL_BLUE], GLUT_BITMAP_HELVETICA_18);
}

// final score screen
void drawGameOver() {
    drawWorld();
    drawHUD();
    float cx = BOARD_X + GRID * CELL / 2.0f;
    DrawShade(BOARD_X, BOARD_Y, GRID * CELL, GRID * CELL, 0.75f);
    DrawRoundRect(cx - 280, 250, 560, 340, colors[MIDNIGHT_BLUE], 16);

    if (playerWon) DrawStrokeCentered(cx, 520, 0.5f, "YOU WIN!", colors[LIME], 6);
    else DrawStrokeCentered(cx, 520, 0.5f, "TIME'S UP!", colors[ORANGE], 6);

    char buf[TEXT_SIZE];
    textCopy(buf, playerName);
    textAppend(buf, "  -  Final score: ");
    char num[16];
    intToText(score, num);
    textAppend(buf, num);
    DrawTextCentered(cx, 470, buf, colors[WHITE], GLUT_BITMAP_TIMES_ROMAN_24);

    makeLabel(buf, "Passengers delivered: ", deliveries);
    DrawTextCentered(cx, 435, buf, colors[LIGHT_STEEL_BLUE], GLUT_BITMAP_HELVETICA_18);
    if (!playerWon) {
        makeLabel(buf, "You needed ", WIN_SCORE);
        textAppend(buf, " points to win.");
        DrawTextCentered(cx, 405, buf, colors[LIGHT_STEEL_BLUE], GLUT_BITMAP_HELVETICA_18);
    }
    if (lbRank > 0) {
        makeLabel(buf, "New high score!  You are #", lbRank);
        textAppend(buf, " on the leaderboard");
        DrawTextCentered(cx, 365, buf, colors[GOLD], GLUT_BITMAP_HELVETICA_18);
    } else {
        DrawTextCentered(cx, 365, "Not on the leaderboard this time.", colors[WHITE], GLUT_BITMAP_HELVETICA_18);
    }
    DrawTextCentered(cx, 300, "Enter : main menu        Esc : exit", colors[WHITE], GLUT_BITMAP_HELVETICA_18);
}

// Jamshiad tenth day work on Dispaly , Key , Timer and mouse.

// draws whichever screen we are on
void GameDisplay() {
    glClearColor(0.07f, 0.08f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    switch (state) {
        case STATE_MENU:        drawMainMenu();    break;
        case STATE_LEADERBOARD: drawLeaderboard(); break;
        case STATE_TAXI_CHOICE: drawTaxiChoice();  break;
        case STATE_COLOR_PICK:  drawColorPick();   break;
        case STATE_NAME_ENTRY:  drawNameEntry();   break;
        case STATE_GAME_OVER:   drawGameOver();    break;
        case STATE_PLAYING:
        case STATE_PAUSED:
            drawWorld();
            drawHUD();
            if (state == STATE_PAUSED) {
                float cx = BOARD_X + GRID * CELL / 2.0f;
                DrawShade(BOARD_X, BOARD_Y, GRID * CELL, GRID * CELL, 0.7f);
                DrawStrokeCentered(cx, 430, 0.6f, "PAUSED", colors[GOLD], 6);
                DrawTextCentered(cx, 380, "Press P to continue", colors[WHITE], GLUT_BITMAP_TIMES_ROMAN_24);
            }
            break;
    }
    glutSwapBuffers();
}

// 2D setup for the window
void SetCanvasSize(int width, int height) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// arrow key -> direction number
int arrowToDir(int key) {
    if (key == GLUT_KEY_UP) return 0;
    if (key == GLUT_KEY_RIGHT) return 1;
    if (key == GLUT_KEY_DOWN) return 2;
    if (key == GLUT_KEY_LEFT) return 3;
    return -1;
}

// arrow key pressed
void NonPrintableKeys(int key, int x, int y) {
    if (state != STATE_PLAYING) return;
    int d = arrowToDir(key);
    if (d == -1) return;
    arrowDown[d] = true;
    lastArrow = d;
    tapDir = d;
    tapTime = gameMs;
}

// arrow key released
void NonPrintableKeysUp(int key, int x, int y) {
    int d = arrowToDir(key);
    if (d == -1) return;
    arrowDown[d] = false;
    if (lastArrow == d) {
        lastArrow = -1;
        for (int i = 0; i < 4; i++)
            if (arrowDown[i]) lastArrow = i;
    }
}

// all other keys, depends on which screen we are on
void PrintableKeys(unsigned char key, int x, int y) {
    switch (state) {

    case STATE_MENU:
        if (key == '1') state = STATE_TAXI_CHOICE;
        else if (key == '2') { loadScores(); state = STATE_LEADERBOARD; }
        else if (key == KEY_ESC) exit(0);
        break;

    case STATE_LEADERBOARD:
        if (key == KEY_ESC || key == 13 || key == 8 || key == 'b' || key == 'B') state = STATE_MENU;
        break;

    case STATE_TAXI_CHOICE:
        if (key == '1') {
            taxiType = rnd(0, 1);
            playerName[0] = '\0';
            state = STATE_NAME_ENTRY;
        } else if (key == '2') state = STATE_COLOR_PICK;
        else if (key == KEY_ESC) state = STATE_MENU;
        break;

    case STATE_COLOR_PICK:
        if (key == 'y' || key == 'Y' || key == '1') { taxiType = YELLOW_TAXI; playerName[0] = '\0'; state = STATE_NAME_ENTRY; }
        else if (key == 'r' || key == 'R' || key == '2') { taxiType = RED_TAXI; playerName[0] = '\0'; state = STATE_NAME_ENTRY; }
        else if (key == KEY_ESC) state = STATE_TAXI_CHOICE;
        break;

    case STATE_NAME_ENTRY: {
        int len = textLen(playerName);
        if (key == KEY_ESC) state = STATE_TAXI_CHOICE;
        else if (key == 13) {
            if (len == 0) textCopy(playerName, "Player");
            startGame();
        } else if (key == 8 || key == 127) {
            if (len > 0) playerName[len - 1] = '\0';
        } else if (key >= 32 && key <= 126 && len < MAX_NAME) {
            playerName[len] = (char)key;
            playerName[len + 1] = '\0';
        }
        break;
    }

    case STATE_PLAYING:
        if (key == ' ') {
            if (!autoMode) pickOrDrop();
        } else if (key == 'a' || key == 'A') {
            autoMode = !autoMode;
            setMessage(autoMode ? "AUTO mode ON" : "MANUAL mode");
            resetKeys();
        } else if (key == 'p' || key == 'P') {
            state = STATE_PAUSED;
            resetKeys();
        } else if (key == KEY_ESC) state = STATE_MENU;
        break;

    case STATE_PAUSED:
        if (key == 'p' || key == 'P') state = STATE_PLAYING;
        else if (key == KEY_ESC) state = STATE_MENU;
        break;

    case STATE_GAME_OVER:
        if (key == 13 || key == ' ') state = STATE_MENU;
        else if (key == KEY_ESC) exit(0);
        break;
    }
    glutPostRedisplay();
}

// game loop, runs again and again
void Timer(int unused) {
    int now = glutGet(GLUT_ELAPSED_TIME);
    int dt = now - lastTick;
    lastTick = now;
    if (dt > 100) dt = 100;

    if (state == STATE_PLAYING) {
        gameMs += dt;
        updateGame();
        if (gameMs >= GAME_TIME_MS) {
            gameMs = GAME_TIME_MS;
            endGame();
        }
    }
    glutPostRedisplay();
    glutTimerFunc(TICK_MS, Timer, 0);
}

// not used, we don't need mouse
void MouseMoved(int x, int y) {}
// not used
void MousePressedAndMoved(int x, int y) {}
// not used
void MouseClicked(int button, int mouseState, int x, int y) {}

// setup window and start the game
int main(int argc, char* argv[]) {
    InitRandomizer();

    for (int i = 0; i < MAX_PASSENGERS; i++) passengers[i].active = false;
    for (int i = 0; i < MAX_POPUPS; i++) popups[i].active = false;
    for (int y = 0; y < GRID; y++)
        for (int x = 0; x < GRID; x++) board[y][x] = 0;
    taxi.x = taxi.px = taxi.y = taxi.py = 0;
    taxi.dir = 1;
    taxi.lastMove = -10000;
    loadScores();

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(50, 50);
    glutInitWindowSize(WINDOW_W, WINDOW_H);
    glutCreateWindow("Rush Hour - Umer & Jamshaid");
    SetCanvasSize(WINDOW_W, WINDOW_H);

    glutIgnoreKeyRepeat(1);

    glutDisplayFunc(GameDisplay);
    glutSpecialFunc(NonPrintableKeys);
    glutSpecialUpFunc(NonPrintableKeysUp);
    glutKeyboardFunc(PrintableKeys);
    glutMouseFunc(MouseClicked);
    glutPassiveMotionFunc(MouseMoved);
    glutMotionFunc(MousePressedAndMoved);

    lastTick = glutGet(GLUT_ELAPSED_TIME);
    glutTimerFunc(TICK_MS, Timer, 0);

    glutMainLoop();
    return 0;
}
