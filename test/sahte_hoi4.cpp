// HOI4 gibi log yazan sahte süreç: argüman gün/dk
#include <windows.h>
#include <shlobj.h>
#include <cstdio>
#include <string>
#include "../src/hiz.hpp"
int main(int c, char** v) { double hiz = c > 1 ? atof(v[1]) : 60; int dur = c > 2 ? atoi(v[2]) : 0; char d[MAX_PATH]; SHGetFolderPathA(0, CSIDL_PERSONAL, 0, 0, d); std::string y = d; for (auto* k : {"\\Paradox Interactive", "\\Hearts of Iron IV", "\\logs"}) { y += k; CreateDirectoryA(y.c_str(), 0); }
  FILE* s = fopen((y + "\\system.log").c_str(), "w"); fprintf(s, "[07:57:49][no_game_date]: Using multisampling: 8\n\tFullscreen=no\n\tResolution=2560x1440\n"); fclose(s);
  FILE* f = fopen((y + "\\game.log").c_str(), "w"); SYSTEMTIME t; GetLocalTime(&t); fprintf(f, "[%02d:%02d:%02d][no_game_date]: Resetting game\n\n\t\t[[ Launching SINGLEPLAYER-game ]]\n", t.wHour, t.wMinute, t.wSecond); fflush(f);
  int64_t b = axg::oyunSaatine(1936, 1, 1, 12); double gun = 0; ULONGLONG o = GetTickCount64(), b0 = o;
  while (GetTickCount64() - b0 < (c > 3 ? atoi(v[3]) : 260) * 1000ull) { Sleep(700); ULONGLONG n = GetTickCount64(); double g = (n - b0) / 1000.0; if (!(dur && g > 15 && g < 15 + dur)) gun += hiz * (GetPriorityClass(GetCurrentProcess()) == ABOVE_NORMAL_PRIORITY_CLASS ? 1.08 : 1) * (n - o) / 60000.0; o = n; int64_t x = b + (int64_t)(gun * 24); GetLocalTime(&t); std::string a = axg::tarihYaz(x); fprintf(f, "[%02d:%02d:%02d][%s.%02d]: HOI4TR_KARAR karar=x ulke=GER\n", t.wHour, t.wMinute, t.wSecond, a.c_str(), (int)(x % 24)); fflush(f); } }
