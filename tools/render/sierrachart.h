// Stand-in for Sierra Chart's header, used only by the tools in this folder.
// It lets them include CS-Market-Schedule.cpp and compile its schedule core
// without Sierra Chart. The study function itself is left out.
#pragma once

#include <cmath>
#include <cstdio>
#include <cstring>

#define SCDLLName(Name)
#define MARKET_SCHEDULE_CORE_ONLY
