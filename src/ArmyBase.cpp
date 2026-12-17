#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <vector>
#include <string>

extern "C" {
    void scriptRegister(void* module, void(*LP_SCRIPT_MAIN)());
    void scriptWait(unsigned long time);
    void nativeInit(uint64_t hash);
    void nativePush64(uint64_t val);
    uint64_t* nativeCall();
}

const float BASE_X = 2350.0f;
const float BASE_Y = 3100.0f;
const float BASE_Z = 48.0f;

const float PRISON_CELL_X = BASE_X + 18.0f;
const float PRISON_CELL_Y = BASE_Y - 15.0f;
const float PRISON_CELL_Z = BASE_Z + 0.5f;

std::vector<int> spawnedObjects;
bool isBaseSpawned = false;
bool blipCreated = false;
int mainGateObj = 0;
int prisonDoorObj = 0;
bool prisonDoorOpen = false;

bool menuOpen = false;
int menuPage = 0;
int menuCursor = 0;
int selectedTargetPed = 0;
std::string selectedTargetName = "";

struct NearbyPlayer {
    int ped;
    std::string name;
};
std::vector<NearbyPlayer> nearbyList;

uint64_t f2u(float f) {
    uint64_t u = 0;
    __builtin_memcpy(&u, &f, sizeof(float));
    return u;
}

uint32_t GetHashKey(const char* str) {
    uint32_t hash = 0;
    while (*str) {
        char c = *str++;
        if (c >= 'A' && c <= 'Z') c += 32;
        hash += (uint8_t)c;
        hash += (hash << 10);
        hash ^= (hash >> 6);
    }
    hash += (hash << 3);
    hash ^= (hash >> 11);
    hash += (hash << 15);
    return hash;
}

bool IsArmyRole() {
    FILE* f = fopen("shadaxu_role.txt", "r");
    if (!f) return true;
    char buf[128] = {0};
    fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    if (strstr(buf, "ARMY") || strstr(buf, "GENERAL COMMANDER")) {
        return true;
    }
    return false;
}

void DrawText2D(const char* text, float x, float y, float scale, int r, int g, int b) {
    nativeInit(0x66E0276CC5F6B9DAULL);
    nativePush64(4);
    nativeCall();

    nativeInit(0x07C837F9A01C34C9ULL);
    nativePush64(f2u(scale));
    nativePush64(f2u(scale));
    nativeCall();

    nativeInit(0xBE6B23FFA53FB442ULL);
    nativePush64(r);
    nativePush64(g);
    nativePush64(b);
    nativePush64(255);
    nativeCall();

    nativeInit(0x2513DFB0FB8400FEULL);
    nativeCall();

    nativeInit(0x25FBB336DF1804CBULL);
    nativePush64((uint64_t)"STRING");
    nativeCall();

    nativeInit(0x6C188BE134E074AAULL);
    nativePush64((uint64_t)text);
    nativeCall();

    nativeInit(0xCD015E5BB0D96A57ULL);
    nativePush64(f2u(x));
    nativePush64(f2u(y));
    nativeCall();
}

void DrawRect2D(float x, float y, float w, float h, int r, int g, int b, int a) {
    nativeInit(0x3A618A217E5154F0ULL);
    nativePush64(f2u(x));
    nativePush64(f2u(y));
    nativePush64(f2u(w));
    nativePush64(f2u(h));
    nativePush64(r);
    nativePush64(g);
    nativePush64(b);
    nativePush64(a);
    nativeCall();
}

void DrawHelpText(const char* text) {
    nativeInit(0x8509B634FBE7DA11ULL);
    nativePush64((uint64_t)"STRING");
    nativeCall();

    nativeInit(0x6C188BE134E074AAULL);
    nativePush64((uint64_t)text);
    nativeCall();

    nativeInit(0x238FFE5C7B0498A6ULL);
    nativePush64(0);
    nativePush64(0);
    nativePush64(1);
    nativePush64(-1);
    nativeCall();
}
int SpawnProp(const char* modelName, float x, float y, float z, float heading, bool ground) {
    uint32_t hash = GetHashKey(modelName);
    nativeInit(0x963D27A58DF860ACULL);
    nativePush64(hash);
    nativeCall();

    int tries = 0;
    while (tries < 40) {
        nativeInit(0x98A4EB5D89A0C952ULL);
        nativePush64(hash);
        if (*reinterpret_cast<int*>(nativeCall())) break;
        scriptWait(5);
        tries++;
    }

    nativeInit(0x509D5878EB39E842ULL);
    nativePush64(hash);
    nativePush64(f2u(x));
    nativePush64(f2u(y));
    nativePush64(f2u(z));
    nativePush64(1);
    nativePush64(1);
    nativePush64(0);
    int obj = *reinterpret_cast<int*>(nativeCall());

    if (obj != 0) {
        nativeInit(0x8E2530AA8ADA980EULL);
        nativePush64(obj);
        nativePush64(f2u(heading));
        nativeCall();

        if (ground) {
            nativeInit(0x58A850EAEE20FAA3ULL);
            nativePush64(obj);
            nativeCall();
        }

        nativeInit(0x428CA6DBD1094446ULL);
        nativePush64(obj);
        nativePush64(1);
        nativeCall();

        spawnedObjects.push_back(obj);
    }
    return obj;
}

void BuildHighWallBase() {
    if (isBaseSpawned) return;

    for (int i = -3; i <= 3; i++) {
        SpawnProp("prop_conc_blocks01a", BASE_X + (i * 10.0f), BASE_Y + 35.0f, BASE_Z, 0.0f, true);
        SpawnProp("prop_conc_blocks01a", BASE_X + (i * 10.0f), BASE_Y + 35.0f, BASE_Z + 3.2f, 0.0f, false);

        if (i != 0) {
            SpawnProp("prop_conc_blocks01a", BASE_X + (i * 10.0f), BASE_Y - 35.0f, BASE_Z, 0.0f, true);
            SpawnProp("prop_conc_blocks01a", BASE_X + (i * 10.0f), BASE_Y - 35.0f, BASE_Z + 3.2f, 0.0f, false);
        }

        SpawnProp("prop_conc_blocks01a", BASE_X + 35.0f, BASE_Y + (i * 10.0f), BASE_Z, 90.0f, true);
        SpawnProp("prop_conc_blocks01a", BASE_X + 35.0f, BASE_Y + (i * 10.0f), BASE_Z + 3.2f, 90.0f, false);
        SpawnProp("prop_conc_blocks01a", BASE_X - 35.0f, BASE_Y + (i * 10.0f), BASE_Z, 90.0f, true);
        SpawnProp("prop_conc_blocks01a", BASE_X - 35.0f, BASE_Y + (i * 10.0f), BASE_Z + 3.2f, 90.0f, false);
    }

    mainGateObj = SpawnProp("prop_sec_gate_01d", BASE_X, BASE_Y - 35.0f, BASE_Z, 0.0f, true);

    SpawnProp("prop_air_tower_01", BASE_X + 28.0f, BASE_Y + 28.0f, BASE_Z, 180.0f, true);
    SpawnProp("prop_air_tower_01", BASE_X - 28.0f, BASE_Y - 28.0f, BASE_Z, 0.0f, true);
    SpawnProp("prop_helipad_01", BASE_X - 15.0f, BASE_Y + 10.0f, BASE_Z, 0.0f, true);

    SpawnProp("prop_conc_blocks01a", PRISON_CELL_X, PRISON_CELL_Y + 5.0f, BASE_Z, 0.0f, true);
    SpawnProp("prop_conc_blocks01a", PRISON_CELL_X + 5.0f, PRISON_CELL_Y, BASE_Z, 90.0f, true);
    SpawnProp("prop_conc_blocks01a", PRISON_CELL_X - 5.0f, PRISON_CELL_Y, BASE_Z, 90.0f, true);
    SpawnProp("prop_flatbed_trailer", PRISON_CELL_X, PRISON_CELL_Y, BASE_Z + 3.8f, 0.0f, false);
    prisonDoorObj = SpawnProp("prop_fnclink_03gate1", PRISON_CELL_X - 2.0f, PRISON_CELL_Y - 5.0f, BASE_Z, 0.0f, true);

    isBaseSpawned = true;
}

void CleanupBaseObjects() {
    if (!isBaseSpawned) return;
    for (int i = 0; i < (int)spawnedObjects.size(); i++) {
        int obj = spawnedObjects[i];
        nativeInit(0x539E0AE3E6634B9FULL);
        nativePush64((uint64_t)&obj);
        nativeCall();
    }
    spawnedObjects.clear();
    mainGateObj = 0;
    prisonDoorObj = 0;
    isBaseSpawned = false;
}
void UpdateNearbyPlayers(int myPed, float px, float py) {
    nearbyList.clear();
    for (int i = 0; i < 32; i++) {
        nativeInit(0x43A66C31C68491C0ULL);
        nativePush64(i);
        int targetPed = *reinterpret_cast<int*>(nativeCall());

        if (targetPed != 0 && targetPed != myPed) {
            nativeInit(0x3FEF770D40960D5AULL);
            nativePush64(targetPed);
            nativePush64(1);
            uint64_t* c = nativeCall();
            float tx, ty;
            __builtin_memcpy(&tx, &c[0], sizeof(float));
            __builtin_memcpy(&ty, &c[1], sizeof(float));

            float d = sqrtf((px - tx) * (px - tx) + (py - ty) * (py - ty));
            if (d < 15.0f) {
                nativeInit(0x6D0DE6A7B5DA71F8ULL);
                nativePush64(i);
                const char* pName = reinterpret_cast<const char*>(*nativeCall());
                NearbyPlayer np;
                np.ped = targetPed;
                np.name = pName ? pName : ("Player_" + std::to_string(i));
                nearbyList.push_back(np);
            }
        }
    }
}

void RenderArrestMenu() {
    if (!menuOpen) return;

    DrawRect2D(0.18f, 0.30f, 0.28f, 0.42f, 15, 20, 15, 210);
    DrawRect2D(0.18f, 0.11f, 0.28f, 0.045f, 20, 110, 40, 240);

    if (menuPage == 0) {
        DrawText2D("ARMY - KASA NZIKAKAN", 0.05f, 0.095f, 0.42f, 255, 255, 255);
        if (nearbyList.empty()) {
            DrawText2D("Hich kasik lera niya!", 0.05f, 0.16f, 0.38f, 200, 200, 200);
        } else {
            for (int i = 0; i < (int)nearbyList.size(); i++) {
                float yPos = 0.15f + (i * 0.04f);
                if (i == menuCursor) DrawRect2D(0.18f, yPos + 0.015f, 0.27f, 0.035f, 40, 180, 60, 180);
                DrawText2D(nearbyList[i].name.c_str(), 0.05f, yPos, 0.38f, 255, 255, 255);
            }
        }
    } else if (menuPage == 1) {
        DrawText2D(selectedTargetName.c_str(), 0.05f, 0.095f, 0.42f, 255, 255, 255);
        const char* opt1 = "1. DASTGIR KRDN (ZINDAN)";
        const char* opt2 = "2. LESANDNAWAY CHAK";
        for (int i = 0; i < 2; i++) {
            float yPos = 0.16f + (i * 0.045f);
            if (i == menuCursor) DrawRect2D(0.18f, yPos + 0.015f, 0.27f, 0.038f, 40, 180, 60, 180);
            DrawText2D(i == 0 ? opt1 : opt2, 0.05f, yPos, 0.38f, 255, 255, 255);
        }
    } else if (menuPage == 2) {
        DrawText2D("KATI ZINDAN HALBZHERA", 0.05f, 0.095f, 0.42f, 255, 255, 255);
        for (int i = 0; i < 5; i++) {
            float yPos = 0.15f + (i * 0.04f);
            if (i == menuCursor) DrawRect2D(0.18f, yPos + 0.015f, 0.27f, 0.035f, 40, 180, 60, 180);
            std::string label = std::to_string((i + 1) * 5) + " Xulak";
            DrawText2D(label.c_str(), 0.05f, yPos, 0.38f, 255, 255, 255);
        }
    }

    DrawText2D("[DOWN] Xwarawa | [A] Halbzharn | [X] Garanawa", 0.05f, 0.47f, 0.32f, 220, 220, 220);

    nativeInit(0x580417101DDB492FULL);
    nativePush64(0);
    nativePush64(173);
    if (*reinterpret_cast<int*>(nativeCall())) {
        int maxItems = (menuPage == 0) ? (int)nearbyList.size() : (menuPage == 1 ? 2 : 5);
        if (maxItems > 0) menuCursor = (menuCursor + 1) % maxItems;
    }

    nativeInit(0x580417101DDB492FULL);
    nativePush64(0);
    nativePush64(177);
    if (*reinterpret_cast<int*>(nativeCall())) {
        if (menuPage > 0) {
            menuPage--;
            menuCursor = 0;
        } else {
            menuOpen = false;
        }
    }

    nativeInit(0x580417101DDB492FULL);
    nativePush64(0);
    nativePush64(176);
    if (*reinterpret_cast<int*>(nativeCall())) {
        if (menuPage == 0 && !nearbyList.empty()) {
            selectedTargetPed = nearbyList[menuCursor].ped;
            selectedTargetName = nearbyList[menuCursor].name;
            menuPage = 1;
            menuCursor = 0;
        } else if (menuPage == 1) {
            if (menuCursor == 0) {
                menuPage = 2;
                menuCursor = 0;
            } else if (menuCursor == 1) {
                nativeInit(0xF25DF915FA38C5F3ULL);
                nativePush64(selectedTargetPed);
                nativePush64(1);
                nativeCall();
                DrawHelpText("Chakakani lesandrayawa!");
                menuOpen = false;
            }
        } else if (menuPage == 2) {
            int mins = (menuCursor + 1) * 5;
            nativeInit(0xF25DF915FA38C5F3ULL);
            nativePush64(selectedTargetPed);
            nativePush64(1);
            nativeCall();

            nativeInit(0x06843DA7060A026BULL);
            nativePush64(selectedTargetPed);
            nativePush64(f2u(PRISON_CELL_X));
            nativePush64(f2u(PRISON_CELL_Y));
            nativePush64(f2u(PRISON_CELL_Z));
            nativePush64(0);
            nativePush64(0);
            nativePush64(0);
            nativePush64(1);
            nativeCall();

            std::string msg = "Zindani kra bo " + std::to_string(mins) + " Xulak!";
            DrawHelpText(msg.c_str());
            menuOpen = false;
        }
    }
}

void ScriptMain() {
    while (true) {
        if (!blipCreated) {
            nativeInit(0x5A039BB0BCA604B6ULL);
            nativePush64(f2u(BASE_X));
            nativePush64(f2u(BASE_Y));
            nativePush64(f2u(BASE_Z));
            int blip = *reinterpret_cast<int*>(nativeCall());

            nativeInit(0xDF735600A4696DAFULL);
            nativePush64(blip);
            nativePush64(478);
            nativeCall();

            nativeInit(0x03D7FB09E75D6B7EULL);
            nativePush64(blip);
            nativePush64(2);
            nativeCall();

            blipCreated = true;
        }

        nativeInit(0xD80958FC74E988A6ULL);
        int ped = *reinterpret_cast<int*>(nativeCall());

        nativeInit(0x3FEF770D40960D5AULL);
        nativePush64(ped);
        nativePush64(1);
        uint64_t* coords = nativeCall();
        float px, py;
        __builtin_memcpy(&px, &coords[0], sizeof(float));
        __builtin_memcpy(&py, &coords[1], sizeof(float));

        float dist = sqrtf((px - BASE_X) * (px - BASE_X) + (py - BASE_Y) * (py - BASE_Y));
        bool isArmy = IsArmyRole();

        if (dist < 350.0f) {
            BuildHighWallBase();

            if (mainGateObj != 0) {
                float gateDist = sqrtf((px - BASE_X) * (px - BASE_X) + (py - (BASE_Y - 35.0f)) * (py - (BASE_Y - 35.0f)));
                float targetZ = (isArmy && gateDist < 14.0f) ? (BASE_Z - 4.5f) : BASE_Z;
                nativeInit(0x06843DA7060A026BULL);
                nativePush64(mainGateObj);
                nativePush64(f2u(BASE_X));
                nativePush64(f2u(BASE_Y - 35.0f));
                nativePush64(f2u(targetZ));
                nativePush64(0);
                nativePush64(0);
                nativePush64(0);
                nativePush64(0);
                nativeCall();
            }

            if (isArmy) {
                nativeInit(0x580417101DDB492FULL);
                nativePush64(0);
                nativePush64(199);
                if (*reinterpret_cast<int*>(nativeCall())) {
                    menuOpen = !menuOpen;
                    menuPage = 0;
                    menuCursor = 0;
                    if (menuOpen) UpdateNearbyPlayers(ped, px, py);
                }
                RenderArrestMenu();

                float dDist = sqrtf((px - PRISON_CELL_X) * (px - PRISON_CELL_X) + (py - (PRISON_CELL_Y - 5.0f)) * (py - (PRISON_CELL_Y - 5.0f)));
                if (dDist < 3.5f && prisonDoorObj != 0) {
                    DrawHelpText("~INPUT_CONTEXT~ bo krdnawa/daxstni dargay Zindan");
                    nativeInit(0x580417101DDB492FULL);
                    nativePush64(0);
                    nativePush64(51);
                    if (*reinterpret_cast<int*>(nativeCall())) {
                        prisonDoorOpen = !prisonDoorOpen;
                        nativeInit(0x8E2530AA8ADA980EULL);
                        nativePush64(prisonDoorObj);
                        nativePush64(f2u(prisonDoorOpen ? 90.0f : 0.0f));
                        nativeCall();
                    }
                }
            }
        } else {
            CleanupBaseObjects();
        }

        scriptWait(0);
    }
}

__attribute__((constructor))
void Initialize() {
    scriptRegister(nullptr, ScriptMain);
}
