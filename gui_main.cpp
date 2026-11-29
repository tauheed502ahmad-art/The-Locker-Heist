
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

// ---- play screen pieces ----
static void drawTopBar() {
    DrawRectangle(0, 0, 1280, 66, C_PANEL);
    DrawText("THE LOCKER HEIST", 20, 12, 26, C_GOLD);
    DrawText(("Detective " + pretty(eng->getDetective().getName())).c_str(), 22, 42, 16, C_DIM);

    int cred = eng->getDetective().getCredibility();
    int startCred = eng->getStartCred();
    shownCred += ((float)cred - shownCred) * 0.12f;
    float frac = shownCred / (float)startCred;
    if (frac < 0) frac = 0;
    if (frac > 1) frac = 1;
    Color bar = frac > 0.6f ? C_GREEN : (frac > 0.3f ? C_GOLD : C_RED);
    DrawText("CREDIBILITY", 420, 10, 14, C_DIM);
    Rectangle back = { 420, 30, 360, 22 };
    DrawRectangleRounded(back, 0.5f, 8, C_BG);
    if (frac > 0.01f)
        DrawRectangleRounded(Rectangle{ 420, 30, 360 * frac, 22 }, 0.5f, 8, bar);
    DrawText((toStr(cred) + "/" + toStr(startCred)).c_str(), 790, 32, 18, C_TEXT);

    int turns = eng->getDetective().getTurns();
    int maxT = eng->getMaxTurns();
    DrawText("TURNS", 940, 10, 14, C_DIM);
    float tf = (float)turns / (float)maxT;
    DrawRectangleRounded(Rectangle{ 940, 30, 220, 22 }, 0.5f, 8, C_BG);
    if (tf > 0.01f)
        DrawRectangleRounded(Rectangle{ 940, 30, 220 * (tf > 1 ? 1 : tf), 22 }, 0.5f, 8, tf > 0.8f ? C_RED : C_BLUE);
    DrawText((toStr(turns) + "/" + toStr(maxT)).c_str(), 1172, 32, 18, C_TEXT);
}

static void drawCottage(bool active) {
    panel(Rectangle{ 20, 80, 610, 400 }, "THE COTTAGE  (click a room to search it)");
    const Cottage& cot = eng->getCottage();

    // index -> position on the floor plan
    Rectangle rooms[7] = {
        { 40, 140, 176, 90 }, { 237, 140, 176, 90 }, { 434, 140, 176, 90 },   // upstairs
        { 40, 372, 570, 90 },                                                 // garden
        { 40, 255, 176, 90 }, { 237, 255, 176, 90 }, { 434, 255, 176, 90 }    // downstairs
    };
    DrawText("UPSTAIRS", 40, 124, 12, C_DIM);
    DrawText("DOWNSTAIRS", 40, 239, 12, C_DIM);
    DrawText("OUTSIDE", 40, 356, 12, C_DIM);

    for (int i = 0; i < cot.getLocationCount() && i < 7; i++) {
        const Location& loc = cot.getLocation(i);
        bool searched = cot.isSearched(i);
        Rectangle r = rooms[i];
        bool hover = active && hovering(r);
        Color base = (i == 3) ? Color{ 36, 84, 60, 255 } : C_PANEL2;
        if (searched)
            base = Color{ 36, 96, 78, 255 };
        if (hover)
            base = lighten(base, 22);
        DrawRectangleRounded(r, 0.12f, 8, base);
        DrawRectangleLinesEx(r, 2, searched ? C_GREEN : (hover ? WHITE : Color{ 70, 80, 120, 255 }));
        textC(loc.locName, r.x + r.width / 2, r.y + 12, 22, C_TEXT);
        if (searched) {
            float bx = r.x + r.width / 2 - 36;
            DrawCircle((int)bx + 4, (int)(r.y + 62), 18, C_GOLD);
            char ch[2] = { loc.letterClueLoc, 0 };
            textC(ch, bx + 4, r.y + 49, 26, C_BG);
            DrawText(("Word 1, slot " + toStr(loc.boardPosLoc)).c_str(), (int)bx + 30, (int)(r.y + 55), 14, C_TEXT);
        } else {
            textC("not searched", r.x + r.width / 2, r.y + 56, 16, C_DIM);
        }
        if (i == 2)
            drawLocker(r.x + r.width - 28, r.y + 8, 0.5f);   // the locker is in the study
        if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && modal == MOD_NONE) {
            if (searched) {
                modal = MOD_ROOM;
                modalArg = i;
                modalText = "You already searched the " + loc.locName + ". Search again? (uses a turn)";
            } else {
                runAction(0, i, "");
            }
        }
    }
}

static void drawPeople(bool active) {
    panel(Rectangle{ 650, 80, 610, 400 }, accuseMode ? "WHO DID IT?  (click the culprit)" : "THE PEOPLE  (click to interview)");
    int cred = eng->getDetective().getCredibility();
    for (int i = 0; i < eng->getPeopleCount(); i++) {
        const Character* p = eng->getPerson(i);
        int col = i % 4, row = i / 4;
        Rectangle r = { 663.0f + col * 149.0f, 122.0f + row * 178.0f, 137, 166 };
        bool interviewed = p->isInterviewed();
        bool locked = !interviewed && cred < p->getMinCredibility();
        bool canPick = active && (!accuseMode || i >= 1);
        bool hover = canPick && hovering(r);
        Color base = C_PANEL2;
        if (interviewed) base = Color{ 36, 90, 76, 255 };
        if (accuseMode && i >= 1) base = Color{ 90, 40, 50, 255 };
        if (hover) base = lighten(base, 22);
        DrawRectangleRounded(r, 0.1f, 8, base);
        DrawRectangleLinesEx(r, 2, hover ? WHITE : (interviewed ? C_GREEN : Color{ 70, 80, 120, 255 }));
        drawAvatar(p->getRole(), r.x + r.width / 2, r.y + 46, 1.0f, locked);
        textC(p->getName(), r.x + r.width / 2, r.y + 104, 15, C_TEXT);
        textC(pretty(p->getRole()), r.x + r.width / 2, r.y + 124, 13, C_DIM);
        if (interviewed) {
            Clue c = p->getClue();
            textC(string("got ") + c.clueLetter + "  (W2 #" + toStr(c.cluePosition) + ")", r.x + r.width / 2, r.y + 144, 14, C_GREEN);
        } else if (locked) {
            textC("needs " + toStr(p->getMinCredibility()) + " cred", r.x + r.width / 2, r.y + 144, 14, C_RED);
        } else {
            textC(accuseMode ? "accuse!" : "talk", r.x + r.width / 2, r.y + 144, 14, accuseMode ? C_RED : C_BLUE);
        }

        if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && modal == MOD_NONE) {
            if (accuseMode) {
                modal = MOD_ACCUSE;
                modalArg = i;
                modalText = "Accuse " + p->getName() + "? A wrong accusation costs credibility.";
            } else if (interviewed) {
                modal = MOD_PERSON;
                modalArg = i;
                modalText = "You already interviewed " + p->getName() + ". Ask again? (uses a turn)";
            } else if (locked) {
                modal = MOD_PERSON;
                modalArg = i;
                modalText = p->getName() + " will not talk (needs " + toStr(p->getMinCredibility()) + " credibility). Try anyway? It costs a turn and credibility.";
            } else {
                runAction(1, i, "");
            }
        }
    }
}

static void drawBoard() {
    panel(Rectangle{ 20, 495, 610, 205 }, "SCRABBLE BOARD");
    const Scrabble& sc = eng->getScrabble();
    for (int r = 0; r < 2; r++) {
        WordRow wr = (r == 0) ? WORD1 : WORD2;
        int len = sc.getLength(wr);
        float y = (r == 0) ? 550.0f : 628.0f;
        bool solved = sc.isSolved(wr);
        bool full = sc.isRowFull(wr);
        DrawText(r == 0 ? "WORD 1  (7 letters - places)" : "WORD 2  (8 letters - people)", 40, (int)y - 20, 14, C_DIM);
        if (solved)
            DrawText("SOLVED", 480, (int)y - 20, 14, C_GREEN);
        else if (full)
            DrawText("COMPLETE - press Form Word", 400, (int)y - 20, 14, C_GOLD);
        for (int i = 0; i < len; i++) {
            Tile t = sc.getTile(wr, i);
            if (t.filled && !prevFilled[r][i])
                popT[r][i] = 0.0f;
            prevFilled[r][i] = t.filled;
            if (popT[r][i] < 1.0f) {
                popT[r][i] += GetFrameTime() * 2.6f;
                if (popT[r][i] > 1.0f) popT[r][i] = 1.0f;
            }
            float sc2 = 1.0f + 0.35f * sinf(popT[r][i] * 3.14159f);
            float w = 56 * sc2;
            float x = 40.0f + i * 62.0f + (56 - w) / 2;
            float yy = y + (56 - w) / 2;
            Color fill = t.filled ? (solved ? Color{ 50, 150, 100, 255 } : Color{ 240, 190, 70, 255 }) : C_BG;
            DrawRectangleRounded(Rectangle{ x, yy, w, w }, 0.18f, 8, fill);
            DrawRectangleLinesEx(Rectangle{ x, yy, w, w }, 2, t.filled ? WHITE : Color{ 70, 80, 120, 255 });
            DrawText(toStr(i + 1).c_str(), (int)x + 5, (int)yy + 4, 11, t.filled ? Color{ 90, 60, 0, 255 } : C_DIM);
            if (t.filled) {
                char ch[2] = { t.tileLetter, 0 };
                textC(ch, x + w / 2, yy + w / 2 - 17, 34, solved ? WHITE : C_BG);
            }
        }
    }
}

static void drawControls(bool active) {
    panel(Rectangle{ 650, 495, 610, 205 }, "ACTIONS");
    const Scrabble& sc = eng->getScrabble();
    if (button(Rectangle{ 665, 528, 138, 44 }, "Form Word 1", C_BLUE, active, 18)) {
        if (sc.isSolved(WORD1)) pushToast("Word 1 is already solved.", false);
        else if (!sc.isRowFull(WORD1)) pushToast("Word 1 still has empty slots.", true);
        else { modal = MOD_WORD; modalArg = 1; wordInput = ""; }
    }
    if (button(Rectangle{ 813, 528, 138, 44 }, "Form Word 2", C_BLUE, active, 18)) {
        if (sc.isSolved(WORD2)) pushToast("Word 2 is already solved.", false);
        else if (!sc.isRowFull(WORD2)) pushToast("Word 2 still has empty slots.", true);
        else { modal = MOD_WORD; modalArg = 2; wordInput = ""; }
    }
    if (button(Rectangle{ 961, 528, 138, 44 }, accuseMode ? "Cancel" : "Accuse", C_RED, active, 18)) {
        if (accuseMode) accuseMode = false;
        else if (!sc.bothSolved()) pushToast("Solve both words before you accuse someone.", true);
        else accuseMode = true;
    }
    if (button(Rectangle{ 1109, 528, 130, 44 }, "Quit", C_PANEL2, active, 18)) {
        modal = MOD_QUIT;
        modalText = "Leave this case? Your progress will be lost.";
    }

    DrawRectangleRounded(Rectangle{ 665, 584, 580, 106 }, 0.08f, 8, C_BG);
    for (int i = 0; i < 6; i++) {
        Color c = (i == 5) ? C_TEXT : Color{ 120, 128, 160, 255 };
        if (!logLines[i].empty() && logLines[i][0] == '!')
            c = (i == 5) ? C_RED : Color{ 150, 80, 80, 255 };
        string l = logLines[i];
        if (MeasureText(l.c_str(), 14) > 560)
            l = l.substr(0, 78) + "...";
        DrawText(l.c_str(), 676, 590 + i * 16, 14, c);
    }
}

static void drawModal() {
    if (modal == MOD_NONE)
        return;
    DrawRectangle(0, 0, 1280, 720, Color{ 0, 0, 0, 160 });
    Rectangle box = { 340, 220, 600, 270 };
    DrawRectangleRounded(box, 0.06f, 8, C_PANEL);
    DrawRectangleLinesEx(box, 3, C_GOLD);

    if (modal == MOD_WORD) {
        textC("Type Word " + toStr(modalArg), 640, 245, 28, C_GOLD);
        int len = eng->getScrabble().getLength(modalArg == 1 ? WORD1 : WORD2);
        textC("Read the letters from the board (" + toStr(len) + " letters)", 640, 285, 18, C_DIM);
        int ch = GetCharPressed();
        while (ch > 0) {
            if (((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z')) && (int)wordInput.size() < len + 4)
                wordInput += (char)((ch >= 'a') ? ch - 32 : ch);
            ch = GetCharPressed();
        }
        if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !wordInput.empty())
            wordInput.erase(wordInput.size() - 1);
        Rectangle field = { 390, 325, 500, 54 };
        DrawRectangleRounded(field, 0.2f, 8, C_BG);
        DrawRectangleLinesEx(field, 2, C_GOLD);
        string shown = wordInput + ((((int)(clockT * 2)) % 2 == 0) ? "|" : "");
        DrawText(shown.c_str(), 404, 337, 30, C_TEXT);
        bool ok = button(Rectangle{ 390, 410, 240, 52 }, "Submit", C_GREEN, true, 22) || IsKeyPressed(KEY_ENTER);
        bool cancel = button(Rectangle{ 650, 410, 240, 52 }, "Cancel", C_PANEL2, true, 22) || IsKeyPressed(KEY_ESCAPE);
        if (ok && !wordInput.empty()) {
            string w = wordInput;
            int row = modalArg;
            modal = MOD_NONE;
            runAction(2, row, w);
        } else if (cancel) {
            modal = MOD_NONE;
        }
        return;
    }

    textC(modal == MOD_QUIT ? "Quit?" : (modal == MOD_ACCUSE ? "Accuse?" : "Are you sure?"), 640, 245, 30, C_GOLD);
    // wrap text into two lines
    string t = modalText;
    string l1 = t, l2 = "";
    if (MeasureText(t.c_str(), 20) > 540) {
        int cut = (int)t.size() / 2;
        while (cut < (int)t.size() && t[cut] != ' ') cut++;
        l1 = t.substr(0, cut);
        l2 = (cut < (int)t.size()) ? t.substr(cut + 1) : "";
    }
    textC(l1, 640, 305, 20, C_TEXT);
    textC(l2, 640, 332, 20, C_TEXT);
    bool yes = button(Rectangle{ 390, 410, 240, 52 }, "Yes", C_GREEN, true, 22) || IsKeyPressed(KEY_ENTER);
    bool no = button(Rectangle{ 650, 410, 240, 52 }, "No", C_PANEL2, true, 22) || IsKeyPressed(KEY_ESCAPE);
    if (yes) {
        ModalType m = modal;
        int arg = modalArg;
        modal = MOD_NONE;
        if (m == MOD_ROOM) runAction(0, arg, "");
        else if (m == MOD_PERSON) runAction(1, arg, "");
        else if (m == MOD_ACCUSE) runAction(3, arg, "");
        else if (m == MOD_QUIT) {
            eng->backToMenu();
            goScreen(SCR_MENU);
        }
    } else if (no) {
        modal = MOD_NONE;
    }
}

static void drawToastsAndFloats(float dt) {
    for (int i = 0; i < 4; i++) {
        if (toasts[i].life <= 0)
            continue;
        toasts[i].life -= dt;
        if (i >= 1) continue;
        float a = toasts[i].life > 0.5f ? 1.0f : toasts[i].life / 0.5f;
        if (a < 0) a = 0;
        int w = MeasureText(toasts[i].text.c_str(), 18) + 30;
        Rectangle r = { 640.0f - w / 2.0f, 690.0f - i * 30.0f, (float)w, 26 };
        DrawRectangleRounded(r, 0.4f, 8, Fade(toasts[i].bad ? Color{ 120, 36, 44, 255 } : Color{ 30, 100, 76, 255 }, a));
        DrawRectangleLinesEx(r, 2, Fade(toasts[i].bad ? C_RED : C_GREEN, a));
        textC(toasts[i].text, 640, r.y + 4, 18, Fade(WHITE, a));
    }
    for (int i = 0; i < 6; i++) {
        if (floats[i].life <= 0)
            continue;
        floats[i].life -= dt;
        floats[i].y -= 30.0f * dt;
        float a = floats[i].life > 0.5f ? 1.0f : floats[i].life / 0.5f;
        if (a < 0) a = 0;
        DrawText(floats[i].text.c_str(), (int)floats[i].x, (int)floats[i].y, 30, Fade(floats[i].col, a));
    }
}

static void screenPlay(float dt) {
    if (eng->getState() == Won || eng->getState() == Lost) {
        if (eng->getState() == Won)
            startConfetti();
        else
            shake = 0.6f;
        modal = MOD_NONE;
        goScreen(SCR_RESULT);
        return;
    }
    bool active = (modal == MOD_NONE);
    drawTopBar();
    drawCottage(active);
    drawPeople(active);
    drawBoard();
    drawControls(active);

    // hint line
    const Scrabble& sc = eng->getScrabble();
    string hint = "Click rooms and people to collect letters. The Victim needs 80 credibility, the Child 75.";
    if (sc.bothSolved()) hint = "Both words solved! Press Accuse and click the culprit.";
    else if (sc.isRowFull(WORD1) || sc.isRowFull(WORD2)) hint = "A row is complete: press Form Word and type what it spells.";
    textC(hint, 640, 703, 14, C_DIM);

    drawToastsAndFloats(dt);
    drawModal();
}

static void screenResult(float dt) {
    bool won = (eng->getState() == Won);
    drawFallingLetters(0.08f);
    if (confActive) {
        for (int i = 0; i < 200; i++) {
            conf[i].x += conf[i].vx * dt;
            conf[i].y += conf[i].vy * dt;
            conf[i].rot += conf[i].vr * dt;
            if (conf[i].y > 740) { conf[i].y = -10; conf[i].x = rnd01() * 1280.0f; }
            DrawRectanglePro(Rectangle{ conf[i].x, conf[i].y, 12, 7 }, Vector2{ 6, 3 }, conf[i].rot, conf[i].c);
        }
    }
    Rectangle box = { 320, 120, 640, 470 };
    DrawRectangleRounded(Rectangle{ box.x + 4, box.y + 6, box.width, box.height }, 0.05f, 8, Color{ 0, 0, 0, 120 });
    DrawRectangleRounded(box, 0.05f, 8, C_PANEL);
    DrawRectangleLinesEx(box, 4, won ? C_GOLD : C_RED);
    textC(won ? "CASE CLOSED!" : "THE TRAIL WENT COLD", 640, 150, won ? 56 : 44, won ? C_GOLD : C_RED);
    textC(pretty(eng->getDetective().getName()) + (won ? " caught the thief!" : " could not solve it."), 640, 225, 24, C_TEXT);
    textC("The culprit was:", 640, 290, 20, C_DIM);
    textC(pretty(eng->getLastSummary()), 640, 320, 34, C_TEXT);
    textC("Final credibility: " + toStr(eng->getDetective().getCredibility()) + "     Turns used: " + toStr(eng->getDetective().getTurns()), 640, 390, 22, C_TEXT);
    textC("Your score was saved on the leader board.", 640, 430, 16, C_DIM);
    if (button(Rectangle{ 350, 480, 180, 52 }, "Main Menu", C_BLUE, true, 22) || IsKeyPressed(KEY_ENTER)) {
        eng->backToMenu();
        confActive = false;
        goScreen(SCR_MENU);
    }
    if (button(Rectangle{ 550, 480, 180, 52 }, "Play Again", C_GREEN, true, 22)) {
        eng->backToMenu();
        confActive = false;
        playerName = pretty(eng->getDetective().getName());
        for (int i = 0; i < (int)playerName.size(); i++)
            if (playerName[i] == ' ') playerName[i] = '_';
        todayDate = todayString();
        menuError = "";
        goScreen(SCR_NEW);
    }
    if (button(Rectangle{ 750, 480, 180, 52 }, "Leader Board", C_PANEL2, true, 22)) {
        eng->backToMenu();
        confActive = false;
        goScreen(SCR_LEADER);
    }
}

int main() {
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "The Locker Heist");
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);

    LeaderBoard leaderBoard;
    eng = &GameEngine::getInstance();
    eng->setGuiMode(true);
    eng->setLeaderBoard(&leaderBoard);
    todayDate = todayString();
    resetBoardAnim();
    for (int i = 0; i < 4; i++) toasts[i].life = 0;
    for (int i = 0; i < 6; i++) floats[i].life = 0;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        clockT += dt;
        if (fadeIn > 0) fadeIn -= dt * 3.0f;
        if (shake > 0) shake -= dt;

        BeginDrawing();
        ClearBackground(C_BG);
        Camera2D cam = Camera2D();
        cam.zoom = 1.0f;
        if (shake > 0) {
            cam.offset = Vector2{ (rnd01() - 0.5f) * 14.0f * shake, (rnd01() - 0.5f) * 14.0f * shake };
        }
        BeginMode2D(cam);
        switch (screen) {
        case SCR_MENU: screenMenu(); break;
        case SCR_NEW: screenNew(); break;
        case SCR_PLAY: screenPlay(dt); break;
        case SCR_LEADER: screenLeader(); break;
        case SCR_INFO: screenInfo(); break;
        case SCR_RESULT: screenResult(dt); break;
        }
        EndMode2D();
        if (fadeIn > 0)
            DrawRectangle(0, 0, 1280, 720, Fade(BLACK, fadeIn));
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
