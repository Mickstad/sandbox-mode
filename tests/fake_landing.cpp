// The start screen as a test wants it: SIM_LANDING holds "s" when it was shown, "w" when the sandbox was picked,
// "c" when the copy is made and "f" when it can't be.
#include "../src/landing.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
namespace landing {
static bool has(char c) { const char* v = getenv("SIM_LANDING"); return v && strchr(v, c); }
void begin(const Host&, bool) {}
void end() {}
bool shown() { return has('s'); }
bool wanted() { return has('w'); }
int copied() { return has('c') ? 1 : has('f') ? -1 : 0; }
}
