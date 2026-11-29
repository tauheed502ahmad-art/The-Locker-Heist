
#define _CRT_SECURE_NO_WARNINGS
#include "heist.h"      
#include "raylib.h"
#include <cmath>
#include <ctime>
#include <sstream>

// ---------------- colours ----------------
static const Color C_BG = { 16, 20, 36, 255 };
static const Color C_PANEL = { 28, 34, 58, 255 };
static const Color C_PANEL2 = { 40, 48, 80, 255 };
static const Color C_TEXT = { 236, 239, 250, 255 };
static const Color C_DIM = { 148, 156, 186, 255 };
static const Color C_GOLD = { 255, 196, 61, 255 };
static const Color C_GREEN = { 66, 190, 120, 255 };
static const Color C_RED = { 232, 82, 82, 255 };
static const Color C_BLUE = { 82, 150, 245, 255 };

// ---------------- state ----------------
enum Screen { SCR_MENU, SCR_NEW, SCR_PLAY, SCR_LEADER, SCR_INFO, SCR_RESULT };
enum ModalType { MOD_NONE, MOD_ROOM, MOD_PERSON, MOD_WORD, MOD_ACCUSE, MOD_QUIT };

static GameEngine* eng = 0;
static Screen screen = SCR_MENU;
static float fadeIn = 1.0f;
static float clockT = 0.0f;
static float shownCred = 100.0f;
static float shake = 0.0f;

static string playerName = "";
static string todayDate = "";
static string menuError = "";

static ModalType modal = MOD_NONE;
static int modalArg = 0;
static string modalText = "";
static string wordInput = "";
static bool accuseMode = false;

static string logLines[6];

struct Toast { string text; float life; bool bad; };
static Toast toasts[4];

struct FloatText { string text; float x; float y; float life; Color col; };
static FloatText floats[6];

struct Confetti { float x, y, vx, vy, rot, vr; Color c; };
static Confetti conf[200];
static bool confActive = false;

static float popT[2][8];
static bool prevFilled[2][8];

static unsigned int rndState = 7;
static float rnd01() {
    rndState = rndState * 1103515245u + 12345u;
    return (float)((rndState / 65536u) % 10000u) / 10000.0f;
}

// ---------------- small helpers ----------------
static Color lighten(Color c, int amt) {
    int r = c.r + amt, g = c.g + amt, b = c.b + amt;
    if (r > 255) r = 255;
    if (g > 255) g = 255;
    if (b > 255) b = 255;
    return Color{ (unsigned char)r, (unsigned char)g, (unsigned char)b, c.a };
}

static bool hovering(Rectangle r) { return CheckCollisionPointRec(GetMousePosition(), r); }

static void textC(const string& s, float cx, float y, int size, Color c) {
    int w = MeasureText(s.c_str(), size);
    DrawText(s.c_str(), (int)(cx - w / 2.0f), (int)y, size, c);
}

static string pretty(const string& s) {
    string r = s;
    for (int i = 0; i < (int)r.size(); i++)
        if (r[i] == '_')
            r[i] = ' ';
    return r;
}

static bool button(Rectangle r, const string& label, Color base, bool active = true, int size = 20) {
    bool hover = active && hovering(r);
    Color c = !active ? Color{ 52, 56, 76, 255 } : (hover ? lighten(base, 28) : base);
    DrawRectangleRounded(Rectangle{ r.x + 2, r.y + 4, r.width, r.height }, 0.3f, 8, Color{ 0, 0, 0, 90 });
    DrawRectangleRounded(r, 0.3f, 8, c);
    if (hover)
        DrawRectangleLinesEx(r, 2, WHITE);
    textC(label, r.x + r.width / 2, r.y + (r.height - size) / 2, size, active ? WHITE : C_DIM);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

static void panel(Rectangle r, const string& title) {
    DrawRectangleRounded(Rectangle{ r.x + 3, r.y + 5, r.width, r.height }, 0.04f, 8, Color{ 0, 0, 0, 90 });
    DrawRectangleRounded(r, 0.04f, 8, C_PANEL);
    DrawText(title.c_str(), (int)r.x + 16, (int)r.y + 10, 18, C_GOLD);
}

static void pushToast(const string& t, bool bad) {
    for (int i = 3; i > 0; i--)
        toasts[i] = toasts[i - 1];
    toasts[0].text = t;
    toasts[0].life = 2.2f;
    toasts[0].bad = bad;
}

static void addFloat(const string& t, float x, float y, Color c) {
    for (int i = 5; i > 0; i--)
        floats[i] = floats[i - 1];
    floats[0].text = t;
    floats[0].x = x;
    floats[0].y = y;
    floats[0].life = 1.6f;
    floats[0].col = c;
}

static void addLog(const string& msg) {
    string part = "";
    for (int i = 0; i <= (int)msg.size(); i++) {
        if (i == (int)msg.size() || msg[i] == '\n') {
            if (!part.empty()) {
                for (int k = 0; k < 5; k++)
                    logLines[k] = logLines[k + 1];
                logLines[5] = part;
            }
            part = "";
        } else {
            part += msg[i];
        }
    }
}

static void goScreen(Screen s) {
    screen = s;
    fadeIn = 1.0f;
}

static void startConfetti() {
    confActive = true;
    for (int i = 0; i < 200; i++) {
        conf[i].x = rnd01() * 1280.0f;
        conf[i].y = -rnd01() * 600.0f;
        conf[i].vx = (rnd01() - 0.5f) * 80.0f;
        conf[i].vy = 120.0f + rnd01() * 220.0f;
        conf[i].rot = rnd01() * 360.0f;
        conf[i].vr = (rnd01() - 0.5f) * 400.0f;
        int k = (int)(rnd01() * 5.0f);
        Color cols[5] = { C_GOLD, C_GREEN, C_BLUE, C_RED, Color{ 200, 120, 255, 255 } };
        conf[i].c = cols[k % 5];
    }
}

static string todayString() {
    time_t t = time(0);
    tm* lt = localtime(&t);
    char buf[16];
    strftime(buf, sizeof(buf), "%d-%m-%y", lt);
    return string(buf);
}

// ---------------- drawing the characters ----------------
static void drawAvatar(const string& role, float cx, float cy, float s, bool locked) {
    Color skin = { 236, 190, 150, 255 };
    Color shirt = { 120, 120, 140, 255 };
    if (role == "Victim") { shirt = Color{ 190, 190, 205, 255 }; skin = Color{ 225, 205, 190, 255 }; }
    else if (role == "Cook") shirt = Color{ 240, 240, 240, 255 };
    else if (role == "Guard") shirt = Color{ 50, 74, 130, 255 };
    else if (role == "Servant") { shirt = Color{ 130, 96, 62, 255 }; skin = Color{ 200, 150, 110, 255 }; }
    else if (role == "Child") shirt = Color{ 244, 170, 60, 255 };
    else if (role == "Partner_1") { shirt = Color{ 156, 64, 124, 255 }; skin = Color{ 245, 205, 170, 255 }; }
    else if (role == "Partner_2") { shirt = Color{ 56, 124, 146, 255 }; skin = Color{ 215, 165, 125, 255 }; }
    else if (role == "PA") { shirt = Color{ 44, 44, 58, 255 }; skin = Color{ 190, 140, 100, 255 }; }

    if (role == "Child") {
        s *= 0.85f;
        cy += 8;
    }
    float a = locked ? 0.45f : 1.0f;
    DrawRectangleRounded(Rectangle{ cx - 24 * s, cy + 6 * s, 48 * s, 40 * s }, 0.5f, 8, Fade(shirt, a));
    DrawCircle((int)cx, (int)(cy - 8 * s), 18 * s, Fade(skin, a));

    // eyes and mouth
    if (role == "Victim") {
        DrawLineEx(Vector2{ cx - 9 * s, cy - 14 * s }, Vector2{ cx - 3 * s, cy - 8 * s }, 2, Fade(BLACK, a));
        DrawLineEx(Vector2{ cx - 3 * s, cy - 14 * s }, Vector2{ cx - 9 * s, cy - 8 * s }, 2, Fade(BLACK, a));
        DrawLineEx(Vector2{ cx + 3 * s, cy - 14 * s }, Vector2{ cx + 9 * s, cy - 8 * s }, 2, Fade(BLACK, a));
        DrawLineEx(Vector2{ cx + 9 * s, cy - 14 * s }, Vector2{ cx + 3 * s, cy - 8 * s }, 2, Fade(BLACK, a));
    } else {
        DrawCircle((int)(cx - 6 * s), (int)(cy - 11 * s), 2.5f * s, Fade(BLACK, a));
        DrawCircle((int)(cx + 6 * s), (int)(cy - 11 * s), 2.5f * s, Fade(BLACK, a));
    }
    if (role == "Child")
        DrawCircle((int)cx, (int)(cy - 1 * s), 3 * s, Fade(Color{ 120, 40, 40, 255 }, a));   // worried "o" mouth
    else
        DrawLineEx(Vector2{ cx - 6 * s, cy - 2 * s }, Vector2{ cx + 6 * s, cy - 2 * s }, 2, Fade(Color{ 120, 40, 40, 255 }, a));

    // little extras per role
    if (role == "Cook") {
        DrawRectangleRounded(Rectangle{ cx - 14 * s, cy - 40 * s, 28 * s, 20 * s }, 0.6f, 8, Fade(WHITE, a));
        DrawRectangle((int)(cx - 17 * s), (int)(cy - 26 * s), (int)(34 * s), (int)(7 * s), Fade(WHITE, a));
    } else if (role == "Guard") {
        DrawRectangle((int)(cx - 18 * s), (int)(cy - 30 * s), (int)(36 * s), (int)(12 * s), Fade(Color{ 30, 44, 90, 255 }, a));
        DrawRectangle((int)(cx - 4 * s), (int)(cy - 20 * s), (int)(26 * s), (int)(4 * s), Fade(Color{ 20, 30, 64, 255 }, a));
    } else if (role == "PA") {
        DrawRectangle((int)(cx - 3 * s), (int)(cy + 6 * s), (int)(6 * s), (int)(26 * s), Fade(C_RED, a));
    } else if (role == "Servant") {
        DrawRectangle((int)(cx - 10 * s), (int)(cy + 10 * s), (int)(20 * s), (int)(4 * s), Fade(WHITE, a));
    } else if (role == "Partner_1" || role == "Partner_2") {
        DrawRectangle((int)(cx - 8 * s), (int)(cy + 8 * s), (int)(16 * s), (int)(5 * s), Fade(WHITE, a));
    }

    if (locked) {
        // padlock
        DrawRectangle((int)(cx - 11), (int)(cy + 4), 22, 18, C_GOLD);
        DrawRectangleLinesEx(Rectangle{ cx - 7, cy - 8, 14, 14 }, 3, C_GOLD);
        DrawCircle((int)cx, (int)(cy + 13), 3, C_BG);
    }
}

static void drawLocker(float x, float y, float s) {
    DrawRectangleRounded(Rectangle{ x, y, 40 * s, 52 * s }, 0.15f, 6, Color{ 120, 130, 150, 255 });
    DrawRectangleLinesEx(Rectangle{ x, y, 40 * s, 52 * s }, 2, C_GOLD);
    DrawCircle((int)(x + 20 * s), (int)(y + 22 * s), 9 * s, Color{ 70, 76, 96, 255 });
    DrawCircle((int)(x + 20 * s), (int)(y + 22 * s), 3 * s, C_GOLD);
    DrawRectangle((int)(x + 14 * s), (int)(y + 40 * s), (int)(12 * s), (int)(4 * s), C_GOLD);
}

// ---------------- game actions ----------------
static void resetBoardAnim() {
    for (int r = 0; r < 2; r++)
        for (int i = 0; i < 8; i++) {
            popT[r][i] = 1.0f;
            prevFilled[r][i] = false;
        }
}

static void runAction(int kind, int arg, const string& text) {
    int before = eng->getDetective().getCredibility();
    try {
        string msg = "";
        if (kind == 0) {
            msg = eng->doVisit(arg);
        } else if (kind == 1) {
            msg = eng->doInterview(arg);
            // each character class prints its own line; catch it from cout
            ostringstream cap;
            streambuf* old = cout.rdbuf(cap.rdbuf());
            eng->getPerson(arg)->display();
            cout.rdbuf(old);
            string line = cap.str();
            while (!line.empty() && (line[line.size() - 1] == '\n' || line[line.size() - 1] == '\r'))
                line.erase(line.size() - 1);
            addLog(line);
        } else if (kind == 2) {
            msg = eng->doFormWord(arg, text);
        } else {
            msg = eng->doAccuse(arg);
        }
        addLog(msg);
        pushToast(msg.substr(0, msg.find('\n')), false);
    } catch (GameException& e) {
        pushToast(e.what(), true);
        addLog("! " + e.what());
        eng->punish(e.getPenalty());
        shake = 0.4f;
    }
    eng->punish(0);   // checks the lose conditions
    int after = eng->getDetective().getCredibility();
    if (after < before)
        addFloat("-" + toStr(before - after), 760, 56, C_RED);
    accuseMode = false;
}

static void startGame() {
    try {
        eng->beginGame(playerName, todayDate);
        for (int i = 0; i < 6; i++)
            logLines[i] = "";
        for (int i = 0; i < 4; i++)
            toasts[i].life = 0;
        resetBoardAnim();
        shownCred = (float)eng->getStartCred();
        accuseMode = false;
        modal = MOD_NONE;
        confActive = false;
        addLog("A culprit has been chosen. Find the letters!");
        goScreen(SCR_PLAY);
    } catch (GameException& e) {
        menuError = e.what();
        pushToast(e.what(), true);
    }
}

// ---------------- screens ----------------
static void drawFallingLetters(float alpha) {
    for (int i = 0; i < 34; i++) {
        float x = (float)((i * 97) % 1280);
        float y = fmodf(clockT * (14.0f + (float)(i % 4) * 8.0f) + (float)(i * 61), 760.0f) - 20.0f;
        char ch[2] = { (char)('A' + (i * 7) % 26), 0 };
        DrawText(ch, (int)x, (int)y, 22 + (i % 3) * 6, Fade(C_GOLD, alpha));
    }
}

static void screenMenu() {
    drawFallingLetters(0.10f);
    textC("THE LOCKER HEIST", 642, 62, 74, Color{ 0, 0, 0, 120 });
    textC("THE LOCKER HEIST", 640, 58, 74, C_GOLD);
    textC("Collect the letters. Solve the words. Catch the thief.", 640, 148, 22, C_DIM);

    // the safe
    float cx = 300, cy = 400;
    DrawRectangleRounded(Rectangle{ cx - 135, cy - 160, 270, 320 }, 0.08f, 8, Color{ 92, 100, 124, 255 });
    DrawRectangleRounded(Rectangle{ cx - 115, cy - 140, 230, 280 }, 0.08f, 8, Color{ 58, 64, 86, 255 });
    DrawRectangleLinesEx(Rectangle{ cx - 135, cy - 160, 270, 320 }, 4, C_GOLD);
    DrawCircle((int)cx, (int)cy, 82, Color{ 40, 44, 62, 255 });
    DrawCircle((int)cx, (int)cy, 74, Color{ 112, 120, 144, 255 });
    float ang = clockT * 25.0f;
    for (int i = 0; i < 12; i++) {
        float a = (ang + i * 30.0f) * 3.14159f / 180.0f;
        DrawLineEx(Vector2{ cx + cosf(a) * 56, cy + sinf(a) * 56 }, Vector2{ cx + cosf(a) * 70, cy + sinf(a) * 70 }, 3, C_GOLD);
    }
    DrawCircle((int)cx, (int)cy, 26, C_GOLD);
    DrawCircle((int)cx, (int)cy, 10, Color{ 40, 44, 62, 255 });
    DrawRectangleRounded(Rectangle{ cx + 98, cy - 20, 18, 40 }, 0.5f, 6, C_GOLD);

    float bx = 700, bw = 400, bh = 62;
    if (button(Rectangle{ bx, 240, bw, bh }, "New Game", C_GREEN, true, 26)) {
        playerName = "";
        todayDate = todayString();
        menuError = "";
        goScreen(SCR_NEW);
    }
    if (button(Rectangle{ bx, 320, bw, bh }, "Leader Board", C_BLUE, true, 26))
        goScreen(SCR_LEADER);
    if (button(Rectangle{ bx, 400, bw, bh }, "Rules and About", Color{ 150, 100, 220, 255 }, true, 26))
        goScreen(SCR_INFO);
    if (button(Rectangle{ bx, 480, bw, bh }, "Exit", C_RED, true, 26))
        CloseWindow();
}

static void screenNew() {
    drawFallingLetters(0.08f);
    Rectangle box = { 340, 170, 600, 380 };
    panel(box, "NEW GAME");
    textC("Enter your detective name", 640, 230, 26, C_TEXT);

    // typing
    int ch = GetCharPressed();
    while (ch > 0) {
        if (ch >= 32 && ch < 127 && playerName.size() < 14)
            playerName += (ch == ' ') ? '_' : (char)ch;   // spaces become underscores
        ch = GetCharPressed();
    }
    if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !playerName.empty())
        playerName.erase(playerName.size() - 1);

    Rectangle field = { 400, 280, 480, 56 };
    DrawRectangleRounded(field, 0.2f, 8, C_BG);
    DrawRectangleLinesEx(field, 2, C_GOLD);
    string shown = playerName;
    if (((int)(clockT * 2)) % 2 == 0)
        shown += "|";
    DrawText(shown.c_str(), 416, 296, 28, C_TEXT);
    textC("Spaces turn into underscores (_).  Date: " + todayDate, 640, 350, 16, C_DIM);
    if (!menuError.empty())
        textC(menuError, 640, 380, 18, C_RED);

    bool go = button(Rectangle{ 400, 430, 230, 58 }, "Start", C_GREEN, true, 24) || IsKeyPressed(KEY_ENTER);
    if (go) {
        if (playerName.empty()) {
            pushToast("Name cannot be empty.", true);
            menuError = "Name cannot be empty.";
        } else {
            startGame();
        }
    }
    if (button(Rectangle{ 650, 430, 230, 58 }, "Back", C_PANEL2, true, 24) || IsKeyPressed(KEY_ESCAPE))
        goScreen(SCR_MENU);
}

static int splitBar(const string& line, string out[], int maxF) {
    int n = 0;
    string cur = "";
    bool started = false;
    for (int i = 0; i < (int)line.size(); i++) {
        if (line[i] == '|') {
            if (started && n < maxF) {
                int a = 0, b = (int)cur.size();
                while (a < b && cur[a] == ' ') a++;
                while (b > a && cur[b - 1] == ' ') b--;
                out[n++] = cur.substr(a, b - a);
            }
            started = true;
            cur = "";
        } else {
            cur += line[i];
        }
    }
    return n;
}

static void screenLeader() {
    drawFallingLetters(0.06f);
    Rectangle box = { 60, 50, 1160, 620 };
    panel(box, "LEADER BOARD");
    string rows[200];
    int n = 0;
    try {
        n = eng->getLeaderBoard()->getRows(rows, 200);
    } catch (GameException& e) {
        textC(e.what(), 640, 300, 24, C_RED);
    }
    float xs[6] = { 90, 360, 500, 650, 800, 1090 };
    const char* heads[6] = { "Detective", "Result", "Credibility", "Turns left", "Culprit", "Date" };
    for (int i = 0; i < 6; i++)
        DrawText(heads[i], (int)xs[i], 96, 20, C_GOLD);
    DrawRectangle(80, 124, 1120, 2, C_GOLD);
    int shownRows = 0;
    for (int r = n - 1; r >= 1 && shownRows < 15; r--) {
        string f[6];
        if (splitBar(rows[r], f, 6) != 6)
            continue;
        float y = 136.0f + shownRows * 32.0f;
        if (shownRows % 2 == 0)
            DrawRectangle(80, (int)y - 2, 1120, 30, Color{ 36, 42, 70, 255 });
        for (int i = 0; i < 6; i++) {
            Color c = C_TEXT;
            if (i == 1)
                c = (f[1] == "WIN") ? C_GREEN : C_RED;
            DrawText(pretty(f[i]).c_str(), (int)xs[i], (int)y + 3, 20, c);
        }
        shownRows++;
    }
    if (shownRows == 0)
        textC("No games played yet. Solve a case first!", 640, 300, 26, C_DIM);
    if (button(Rectangle{ 540, 612, 200, 44 }, "Back", C_PANEL2, true, 22) || IsKeyPressed(KEY_ESCAPE))
        goScreen(SCR_MENU);
}

static void screenInfo() {
    drawFallingLetters(0.06f);
    panel(Rectangle{ 60, 50, 560, 620 }, "RULES");
    const char* rules[] = {
        "Visit 7 places: each gives 1 letter of Word 1.",
        "Interview 8 people: each gives 1 letter of Word 2.",
        "Letters go to their numbered slot on the board.",
        "When a row is full, press Form Word and type it.",
        "Both words together point to the culprit.",
        "Then press Accuse and click the culprit.",
        "",
        "Credibility starts at 100. Turns: 25.",
        "Wrong word: -10.  Wrong accusation: -5.",
        "Talking to a locked person: -5 and a turn.",
        "",
        "People only talk if credibility is high enough:",
        "Victim 80 | Child 75 | Partners 50 | PA 35",
        "Cook, Guard and Servant talk any time.",
        "",
        "Win: accuse the right person.",
        "Lose: credibility 0 or no turns left."
    };
    for (int i = 0; i < 17; i++)
        DrawText(rules[i], 84, 96 + i * 30, 19, C_TEXT);

    panel(Rectangle{ 650, 50, 570, 620 }, "ABOUT");
    string about = "";
    try {
        about = loadTextFile("about.txt");
    } catch (GameException& e) {
        about = e.what();
    }
    string line = "";
    int row = 0;
    for (int i = 0; i <= (int)about.size(); i++) {
        if (i == (int)about.size() || about[i] == '\n') {
            DrawText(line.c_str(), 674, 96 + row * 28, 18, C_TEXT);
            row++;
            line = "";
        } else {
            line += about[i];
        }
    }
    if (button(Rectangle{ 540, 616, 200, 44 }, "Back", C_PANEL2, true, 22) || IsKeyPressed(KEY_ESCAPE))
        goScreen(SCR_MENU);
}

