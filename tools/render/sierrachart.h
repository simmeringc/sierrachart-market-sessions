// Stand-in for Sierra Chart's header, used only by the tools in this folder.
// It lets them include CS-Market-Sessions.cpp and compile its session core
// without Sierra Chart. The study function itself is left out.
#pragma once

#include <cmath>
#include <cstdio>
#include <cstring>

#define SCDLLName(Name)
#define MARKET_SESSIONS_CORE_ONLY
