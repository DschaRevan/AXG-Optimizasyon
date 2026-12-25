#include <windows.h>
#include <string.h>
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR a, int) { HANDLE e = CreateEventA(0, TRUE, FALSE, "sahte-onedrive"); if (strstr(a, "/shutdown")) { SetEvent(e); return 0; } ResetEvent(e); WaitForSingleObject(e, INFINITE); return 0; }
