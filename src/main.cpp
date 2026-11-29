extern "C" {
#include "raylib.h"
}
#include "raymath.h"
#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

std::vector<std::vector<std::string>> objectspawn; // {string expression, string number}
std::vector<std::vector<int>> posobject; // {int x, int y}
int width = 800, height = 600;

std::random_device rd;
std::mt19937 gen(rd());

// Hide the console window (only work for Release ofc)
#if defined(WIN32) && !defined(_DEBUG)
#pragma comment(linker, "/SUBSYSTEM:windows /ENTRY:mainCRTStartup")
#endif

// Charset (For root symbol and anything else 
const char* charset = "!\"#$%&'()*+,-./"
                      "0123456789"
                      ":;<=>?@"
                      "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                      "[\\]^_`"
                      "abcdefghijklmnopqrstuvwxyz"
                      "{|}~√"
                      "⁰¹²³⁴⁵⁶⁷⁸⁹"
                      "⁻";
int count;
int* cps = LoadCodepoints(reinterpret_cast<const char*>(charset), &count);


typedef enum TextAlignment {
    TEXT_ALIGN_LEFT = 0,
    TEXT_ALIGN_TOP = 0,
    TEXT_ALIGN_CENTRE = 1,
    TEXT_ALIGN_MIDDLE = 1,
    TEXT_ALIGN_RIGHT = 2,
    TEXT_ALIGN_BOTTOM = 2
} TextAlignment;

std::string superscriptnum[10] = {"⁰", "¹", "²", "³", "⁴","⁵", "⁶", "⁷", "⁸", "⁹"};

void Spawn() {
    std::uniform_int_distribution<int> posx(0, width);
    std::uniform_int_distribution<int> posy(0, height);
    posobject.push_back({posx(gen), posy(gen)});
    std::uniform_int_distribution<int> expression(1, 6);
    std::uniform_int_distribution<int> random(0, 1);
    int randgen = random(gen);
    int exp = expression(gen);
    std::string obj;
    std::uniform_int_distribution<int> numgen(exp > 2 ? -9 : 1, 9);
    switch (exp) {
    case 1:
        obj = "+";
        break;
    case 2:
        obj = "-";
        break;
    case 3:
        obj = "*";
        break;
    case 4:
        obj = "/";
        break;
    case 5:
        obj = "^";
        break;
    case 6:
        obj = "√";
        break;
    }
    objectspawn.push_back({obj, std::to_string(numgen(gen))});
}

long double Calculate(std::string exp, int number, long double sum) {
    if (exp == "+") sum += number;
    if (exp == "-") sum -= number;
    if (exp == "*") sum *= number;
    if (exp == "/") sum /= number;
    if (exp == "^") sum = pow(sum, number);
    if (exp == "√") sum = pow(sum, 1.0/number);
    // if (std::isinf(sum)) sum = 0; // bruh nah we need to delete this because this will cause error (in game)
    if (sum == -0) sum = 0;
    return sum;
}

int main() {
    InitWindow(width, height, "Math random");

    Rectangle textContainerRect = {(float)width / 2 - (float)width / 4,(float)height / 2 - (float)height / 3, (float)width / 2, (float)height * 2 / 3};

    if (!IsWindowReady()) {
        std::cerr << "failed to open window" << '\n';
        return 1;
    }

    SetTargetFPS(1000);

    // get assets path from envvar MATH_GAME_ASSETS_DIR
    const char* assetspath = std::getenv("MATH_GAME_ASSETS_DIR");
    if (assetspath == nullptr) { assetspath = "../../../assets"; }

    auto currentDir = std::filesystem::current_path();
    std::filesystem::current_path(assetspath);

    // Inserting textures, fonts
    Texture2D bg1 = LoadTexture("bg1.png");
    Texture2D credits = LoadTexture("creditsbutton.png");
    Texture2D settings = LoadTexture("settingsbutton.png");
    Texture2D playbutton = LoadTexture("play.png");
    Texture2D trashbin = LoadTexture("trash.png");
    Font font1 = LoadFont("fonts/JetBrainsMono-ExtraBold.ttf");
    Font font2 = LoadFont("fonts/JetBrainsMono-MediumItalic.ttf");
    Font font3 = LoadFontEx("fonts/JetBrainsMono-Bold.ttf",60,cps,count);

    // Missing glyph check
    for (int i = 0; i < count; i++) {
        bool found = false;

        for (int j = 0; j < font3.glyphCount; j++) {
            if (font3.glyphs[j].value == cps[i]) {
                found = true;
                break;
            }
        }

        if (!found) printf("Missing: U+%04X\n", cps[i]);
    }
    

    int xcre = 0;
    int xset = 0;

    // The core thing
    long double result = 0;
    int score = 0;

    // Check if play
    bool startgame = false;

    // For button animation
    int beyondlimitcre = 0;
    bool justtouchcreditsbutton = false;
    int beyondlimitset = 0;
    bool justtouchsettingsbutton = false;
    std::filesystem::current_path(currentDir);

    // Menu clones
    const int menuclones = 30;
    Vector2 posistionsmenu[menuclones];
    Vector2 visualposistionsmenu[menuclones];
    float directionmenu[menuclones];
    float visualdirectionmenu[menuclones];
    Vector2 textSizemenu[menuclones];
    float textsizes[menuclones];
    float speeds[menuclones];
    std::string clonetext[menuclones];
    std::string expressions[menuclones];
    float randomturn[menuclones];
    for (int i = 0; i < menuclones; i++) {
        std::uniform_int_distribution<int> posx(0, width);
        std::uniform_int_distribution<int> posy(0, height);
        std::uniform_int_distribution<int> direction(0, 360);
        std::uniform_int_distribution<int> textSize(30, 75);
        std::uniform_int_distribution<int> speed(2, 3);
        std::uniform_int_distribution<int> expression(1, 6);
        std::uniform_int_distribution<int> random(0, 1);
        int randgen = random(gen);
        int exp = expression(gen);
        int number;
        std::uniform_int_distribution<int> numgen(exp > 2 ? -9 : 1, 9);
        number = numgen(gen);
        switch (exp) {
        case 1:
            expressions[i] = "+";
            break;
        case 2:
            expressions[i] = "-";
            break;
        case 3:
            expressions[i] = "*";
            break;
        case 4:
            expressions[i] = "/";
            break;
        case 5:
            expressions[i] = "^";
            break;
        case 6:
            expressions[i] = "√";
            break;
        }


        float x = posx(gen);
        float y = posy(gen);
        float dir = direction(gen);
        float clonespeed = speed(gen);
        textsizes[i] = textSize(gen);
        posistionsmenu[i] = {x, y};
        directionmenu[i] = dir;
        visualdirectionmenu[i] = dir;
        if (expressions[i] == "√") {
            if (number < 0) clonetext[i] = "⁻" + superscriptnum[number * (-1)] + "√";
            else clonetext[i] = superscriptnum[number] + "√";
        } else {
            if (number < 0) clonetext[i] = expressions[i] + "(" + std::to_string(number) + ")";
            else clonetext[i] = expressions[i] + std::to_string(number);
        }
        textSizemenu[i] = MeasureTextEx(font3, clonetext[i].c_str(), textsizes[i], 2);
        speeds[i] = clonespeed;
        if (randgen == 0) randomturn[i] = 0.05;
        else randomturn[i] = -0.05;
    }

    // Spawn random
    float timer = 0;
    float spawnTime = 0.5;

    int clones = 0;

    // Intialize alignment variables
    TextAlignment hAlign = TEXT_ALIGN_CENTRE;
    TextAlignment vAlign = TEXT_ALIGN_MIDDLE;

    // Trash
    Vector2 trashpos = {730, 530};

    while (!WindowShouldClose()) {
        if (IsWindowResized()) {
            // callback for window resizing (should change width/height but i'm lazy)
            width = GetScreenWidth();
            height = GetScreenHeight();
        }

        // Make the title move while moving the mouse (parallax)
        Vector2 mousePos = GetMousePosition();
        float mouseX = mousePos.x;
        float mouseY = mousePos.y;

        Vector2 titlepos = {180 + (mouseX / 20), 160 + (mouseY / 20)};
        Vector2 playpos = {325 + (mouseX / 20), 290 + (mouseY / 20)};
        Vector2 menubgpos = {-55 + (mouseX / 50), -50 + (mouseY / 50)};
        Vector2 creditspos = {-95, 53};
        Vector2 creditstextpos = {-105, 62};
        Vector2 settingspos = {-95, 120};
        Vector2 settingstextpos = {-108, 132};

        // Rectangle representing the button's bounds
        Rectangle textureBoundscredits = {creditspos.x, creditspos.y, (float)credits.width, (float)credits.height};
        Rectangle textureBoundssettings = {settingspos.x, settingspos.y, (float)settings.width, (float)settings.height};
        Rectangle textureBoundsplayb = {playpos.x, playpos.y, (float)playbutton.width, (float)playbutton.height};
        Rectangle textureBoundstrashbin = {trashpos.x, trashpos.y, (float)trashbin.width*0.275, (float)trashbin.height*0.275};

        // Define boolean checks if mouse was hovered on sth
        bool mouseOvercredits = CheckCollisionPointRec(mousePos, textureBoundscredits);
        bool mouseOversettings = CheckCollisionPointRec(mousePos, textureBoundssettings);
        bool mouseOverplayb = CheckCollisionPointRec(mousePos, textureBoundsplayb);
        bool mouseOvertrashbin = CheckCollisionPointRec(mousePos, textureBoundstrashbin);

        // Check credits button touch and animation
        if (mouseOvercredits) {
            justtouchcreditsbutton = true;
            if (beyondlimitcre == 0) {
                xcre += 1;
                creditspos.x += xcre;
                creditstextpos.x += xcre;
                if (creditspos.x > 0) beyondlimitcre = 1;
            } else {
                creditspos.x = 0;
                creditstextpos.x = 3;
            }
            if (!mouseOvercredits) {
                xcre -= 1;
                creditspos.x += xcre;
                creditstextpos.x += xcre;
                if (creditspos.x <= -95) beyondlimitcre = 1;
            }
        } else {
            beyondlimitcre = 0;
            if (justtouchcreditsbutton) {
                xcre -= 1;
                creditspos.x += xcre;
                creditstextpos.x += xcre;
                if (creditspos.x <= -95) justtouchcreditsbutton = false;
            } else {
                creditspos.x = -95;
                creditstextpos.x = -105;
            }
        }

        // Check options button touch and animation
        if (mouseOversettings) {
            justtouchsettingsbutton = true;
            if (beyondlimitset == 0) {
                xset += 1;
                settingspos.x += xset;
                settingstextpos.x += xset;
                if (settingspos.x > 0) beyondlimitset = 1;
            } else {
                settingspos.x = 0;
                settingstextpos.x = 3;
            }
            if (!mouseOversettings) {
                xset -= 1;
                settingspos.x += xset;
                settingstextpos.x += xset;
                if (settingspos.x <= -95) beyondlimitset = 1;
            }
        } else {
            beyondlimitset = 0;
            if (justtouchsettingsbutton) {
                xset -= 1;
                settingspos.x += xset;
                settingstextpos.x += xset;
                if (settingspos.x <= -95) justtouchsettingsbutton = false;
            } else {
                settingspos.x = -95;
                settingstextpos.x = -108;
            }
        }

        // Check if play button got pressed
        if (mouseOverplayb && IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
            startgame = true;

        std::stringstream ss;

        // String
        int gamefontSize = 60;
        ss << std::setprecision(30) << result;
        std::string stringresult = std::to_string(result);
        stringresult = ss.str();
        Vector2 gametextSize = MeasureTextEx(font3, stringresult.c_str(), (float)gamefontSize, 2.0);
        Vector2 resulttextPos = {textContainerRect.x + Lerp(0.0f, textContainerRect.width - gametextSize.x, ((float)hAlign) * 0.5f), textContainerRect.y + Lerp(0.0f, textContainerRect.height - gametextSize.y, ((float)vAlign) * 0.5f)};

        Rectangle sumrec = {(float)resulttextPos.x, (float)resulttextPos.y, (float)gametextSize.x, (float)gamefontSize};

        std::vector<Rectangle> objectspawnbounds(clones);

        // Gameplay or Menu run
        if (startgame) {
            timer += GetFrameTime();
            if (timer >= spawnTime) {
                Spawn();
                std::random_device rd;
                std::mt19937 gen(rd());
                std::uniform_int_distribution<int> timerand(1, 2);
                spawnTime = timerand(gen);
                timer = 0;
                clones += 1;
            }
            objectspawnbounds.push_back({});
            for (int i = 0; i < clones; i++) {
                std::string spawnr;
                if (objectspawn[i][0] == "√") {
                    if (stod(objectspawn[i][1]) < 0)
                        spawnr = "⁻" + superscriptnum[stoi(objectspawn[i][1]) * (-1)] + "√";
                    else spawnr = superscriptnum[stoi(objectspawn[i][1])] + "√";
                } else {
                    if (stod(objectspawn[i][1]) < 0) spawnr = objectspawn[i][0] + "(" + objectspawn[i][1] + ")";
                    else spawnr = objectspawn[i][0] + objectspawn[i][1];
                }
                objectspawnbounds[i] = {
                    (float)posobject[i][0], (float)posobject[i][1],
                    (float)MeasureText(spawnr.c_str(), gamefontSize),
                    (float)gamefontSize}; // Buggy
                if (CheckCollisionPointRec(mousePos, objectspawnbounds[i]) && IsMouseButtonDown(MOUSE_LEFT_BUTTON)) { // Drag
                    posobject[i][0] = mousePos.x - ((float)MeasureText(spawnr.c_str(), gamefontSize) / 2);
                    posobject[i][1] = mousePos.y - ((float)gamefontSize / 2);
                }
                if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
                    if (CheckCollisionRecs(sumrec, objectspawnbounds[i])) { // Check if drop
                        result = Calculate(objectspawn[i][0], stoi(objectspawn[i][1]), result);
                        objectspawn.erase(objectspawn.begin() + i);
                        posobject.erase(posobject.begin() + i);
                        objectspawnbounds.erase(objectspawnbounds.begin() + i);
                        clones -= 1;
                        break;
                    }
                    if (CheckCollisionRecs(textureBoundstrashbin, objectspawnbounds[i])) { // Trash
                        objectspawn.erase(objectspawn.begin() + i);
                        posobject.erase(posobject.begin() + i);
                        objectspawnbounds.erase(objectspawnbounds.begin() + i);
                        clones -= 1;
                        break;
                    }
                }
            }
            // Move the trashbin
            if (mouseOvertrashbin && IsMouseButtonDown(MOUSE_LEFT_BUTTON))
                trashpos = {mousePos.x - textureBoundstrashbin.width / 2,
                            mousePos.y - textureBoundstrashbin.height / 2};
            if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
                for (int i = 0; i < clones; i++)
                    if (CheckCollisionRecs(textureBoundstrashbin, objectspawnbounds[i])) { // Trash
                        objectspawn.erase(objectspawn.begin() + i);
                        posobject.erase(posobject.begin() + i);
                        objectspawnbounds.erase(objectspawnbounds.begin() + i);
                        clones -= 1;
                        break;
                    }
                if (CheckCollisionRecs(textureBoundstrashbin, sumrec)) {
                    std::cout << "WHY DID YOU DELETE THE CORE NOW THE GAME TRASHED ITSELF :SOB:" << "\n";
                    break;
                }
            }
        } else {
            for (int i = 0; i < menuclones; i++) {
                visualdirectionmenu[i] += randomturn[i];
                float radians = directionmenu[i] * DEG2RAD;
                Vector2 dir = {cosf(radians), sinf(radians)};
                posistionsmenu[i].x += dir.x / speeds[i];
                posistionsmenu[i].y += dir.y / speeds[i];
                if (posistionsmenu[i].x <= 0 || posistionsmenu[i].x >= width) {
                    dir.x = -dir.x;
                    randomturn[i] = -randomturn[i];
                }
                if (posistionsmenu[i].y <= 0 || posistionsmenu[i].y >= height) {
                    dir.y = -dir.y;
                    randomturn[i] = -randomturn[i];
                }
                directionmenu[i] = atan2f(dir.y, dir.x) * RAD2DEG;
                visualposistionsmenu[i].x = posistionsmenu[i].x + (mouseX / 40);
                visualposistionsmenu[i].y = posistionsmenu[i].y + (mouseX / 40);
            }
        }

        // Draw
        BeginDrawing();
        ClearBackground(RAYWHITE);
        if (startgame) {
            DrawTextureEx(bg1, {1, 0}, 0, 1, WHITE);
            DrawTextEx(font3, stringresult.c_str(), {(float)resulttextPos.x, (float)resulttextPos.y}, gamefontSize, 2, RED);
            if (objectspawn.size() != 0)
                for (int i = 0; i < objectspawn.size(); i++) {
                    std::string spawn;
                    if (objectspawn[i][0] == "√") {
                        if (stod(objectspawn[i][1]) < 0) spawn = "⁻" + superscriptnum[stoi(objectspawn[i][1]) * (-1)] + "√";
                        else spawn = superscriptnum[stoi(objectspawn[i][1])] + "√";
                    } else {
                        if (stod(objectspawn[i][1]) < 0) spawn = objectspawn[i][0] + "(" + objectspawn[i][1] + ")";
                        else spawn = objectspawn[i][0] + objectspawn[i][1];
                    }
                    Vector2 spawnpos = {posobject[i][0], posobject[i][1]};
                    if (CheckCollisionPointRec(mousePos, objectspawnbounds[i])) {
                        DrawTextEx(font3, spawn.c_str(), spawnpos, gamefontSize, 2, MAROON);
                    } else {
                        DrawTextEx(font3, spawn.c_str(), spawnpos, gamefontSize, 2, BLACK);
                    }
                }
            DrawTextureEx(trashbin, trashpos, 0, 0.275, WHITE);
        } else {
            DrawTextureEx(bg1, menubgpos, 0, 1.1 * (width - 799), WHITE);
            for (int i = 0; i < menuclones; i++) {
                Vector2 origin = {textSizemenu[i].x / 2, textSizemenu[i].y / 2};
                DrawTextPro(font3, clonetext[i].c_str(), visualposistionsmenu[i], origin, visualdirectionmenu[i], textsizes[i], 2, BLACK);
            }
            DrawTextureEx(credits, creditspos, 0, 1, WHITE);
            DrawTextureEx(settings, settingspos, 0, 1, WHITE);
            DrawTextureEx(playbutton, playpos, 0, 1, WHITE);
            DrawTextEx(font1, "Math random", titlepos, 85, 2, RED);
            DrawTextEx(font2, "Credits", creditstextpos, 30, 2, WHITE);
            DrawTextEx(font2, "Settings", settingstextpos, 27, 2, WHITE);
        }
        EndDrawing();
    }

    UnloadTexture(bg1);
    UnloadTexture(credits);
    UnloadTexture(settings);
    UnloadTexture(playbutton);
    UnloadTexture(trashbin);
    UnloadFont(font1);
    UnloadFont(font2);
    UnloadFont(font3);

    CloseWindow();

    return 0;
}
