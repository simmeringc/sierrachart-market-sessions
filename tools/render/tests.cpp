// Tests for the session core in CS-Market-Sessions.cpp.
// Build and run: make test

#include "zones.h"

#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <utility>
#include <vector>

using namespace MarketSessions;
using Zones::At;

static int Failures = 0;
static int Checks = 0;

#define CHECK(Condition) Check((Condition), #Condition, __LINE__)
#define CHECK_EQ(Actual, Expected) CheckEqual(static_cast<long long>(Actual), static_cast<long long>(Expected), #Actual, __LINE__)

static void Check(bool Passed, const char* Text, int Line)
{
    ++Checks;
    if (!Passed)
    {
        ++Failures;
        std::printf("FAIL line %d: %s\n", Line, Text);
    }
}

static void CheckEqual(long long Actual, long long Expected, const char* Text, int Line)
{
    ++Checks;
    if (Actual != Expected)
    {
        ++Failures;
        std::printf("FAIL line %d: %s is %lld, expected %lld\n", Line, Text, Actual, Expected);
    }
}

static Zones::ChartClocks ClocksAt;
static const Settings Defaults;

static Snapshot At_(int Year, int Month, int Day, int Hour, int Minute, const Settings& Config = Defaults)
{
    return Classify(ClocksAt(At(Year, Month, Day, Hour, Minute)), Config);
}

static LocalTime Date(int Year, int Month, int Day)
{
    return ToLocalTime(DaysFromCivil(Year, Month, Day) * DAY_SECONDS);
}

static void TestCalendar()
{
    for (long long Day = -800000; Day < 800000; Day += 37)
    {
        const LocalTime Time = ToLocalTime(Day * DAY_SECONDS + 1234);
        CHECK_EQ(DaysFromCivil(Time.Year, Time.Month, Time.Day), Day);
        CHECK_EQ(Time.Seconds, 1234);
    }

    const LocalTime Wednesday = Date(2026, 12, 9);
    CHECK_EQ(Wednesday.Weekday, 3);
    CHECK_EQ(Date(1970, 1, 1).Weekday, 4);
    CHECK_EQ(Date(2000, 2, 29).Weekday, 2);
    CHECK_EQ(NextDay(Date(2026, 12, 31)).Year, 2027);
    CHECK_EQ(NextDay(Date(2028, 2, 28)).Day, 29);

    CHECK_EQ(GetEasterDates(2024).GoodFriday, 329);
    CHECK_EQ(GetEasterDates(2024).EasterMonday, 401);
    CHECK_EQ(GetEasterDates(2026).GoodFriday, 403);
    CHECK_EQ(GetEasterDates(2026).EasterMonday, 406);
    CHECK_EQ(GetEasterDates(2027).GoodFriday, 326);
    CHECK_EQ(GetEasterDates(2027).EasterMonday, 329);
}

static void TestHolidays()
{
    CHECK_EQ(UsHolidayCode(Date(2026, 1, 19)), US_MLK_DAY);
    CHECK_EQ(UsHolidayCode(Date(2026, 4, 3)), US_GOOD_FRIDAY);
    CHECK_EQ(UsHolidayCode(Date(2026, 7, 3)), US_INDEPENDENCE_DAY);  // Saturday the 4th, observed Friday
    CHECK_EQ(UsHolidayCode(Date(2026, 11, 26)), US_THANKSGIVING);
    CHECK_EQ(UsHolidayCode(Date(2026, 11, 27)), US_BLACK_FRIDAY);
    CHECK_EQ(UsHolidayCode(Date(2026, 12, 24)), US_CHRISTMAS_EVE);
    CHECK_EQ(UsHolidayCode(Date(2027, 12, 24)), US_CHRISTMAS);       // Saturday the 25th, observed Friday
    CHECK_EQ(UsHolidayCode(Date(2026, 12, 9)), 0);

    CHECK_EQ(UkHolidayCode(Date(2026, 12, 28)), UK_BOXING_DAY);      // Saturday the 26th, observed Monday
    CHECK_EQ(UkHolidayCode(Date(2026, 8, 31)), UK_SUMMER);
    CHECK_EQ(AuHolidayCode(Date(2026, 1, 26)), AU_AUSTRALIA_DAY);
    CHECK_EQ(AuHolidayCode(Date(2026, 6, 8)), AU_KINGS_BIRTHDAY);
    CHECK_EQ(JpHolidayCode(Date(2026, 9, 22)), JP_CITIZENS_HOLIDAY);
    CHECK_EQ(JpHolidayCode(Date(2026, 3, 20)), JP_VERNAL_EQUINOX);
    CHECK_EQ(JpHolidayCode(Date(2026, 5, 6)), JP_GOLDEN_WEEK);
    CHECK_EQ(HkHolidayCode(Date(2026, 2, 17)), HK_LUNAR_NEW_YEAR);
    CHECK_EQ(HkHolidayCode(Date(2026, 12, 24)), HK_CHRISTMAS_EVE);
    // Outside the tables: a Saturday Boxing Day has no Monday substitute
    CHECK_EQ(HkHolidayCode(Date(2020, 12, 28)), 0);
    CHECK_EQ(InHolidayCode(Date(2026, 11, 10)), IN_DIWALI);

    CHECK(std::strcmp(UsHolidayName(US_THANKSGIVING), "Thanksgiving") == 0);
}

static void TestZones()
{
    // US clocks change on 8 March 2026, UK clocks on 29 March
    CHECK_EQ(Zones::NewYork(Zones::UtcFromChart(At(2026, 3, 9, 12, 0))), -4 * 3600);
    CHECK_EQ(Zones::London(Zones::UtcFromChart(At(2026, 3, 9, 12, 0))), 0);
    CHECK_EQ(Zones::London(Zones::UtcFromChart(At(2026, 4, 7, 12, 0))), 3600);
    CHECK_EQ(Zones::Sydney(Zones::UtcFromChart(At(2026, 12, 9, 12, 0))), 11 * 3600);
    CHECK_EQ(Zones::Sydney(Zones::UtcFromChart(At(2026, 6, 9, 12, 0))), 10 * 3600);
    CHECK_EQ(Zones::ChartFromUtc(Zones::UtcFromChart(At(2026, 7, 1, 9, 30))), At(2026, 7, 1, 9, 30));
    CHECK_EQ(ClocksAt(At(2026, 12, 8, 20, 0)).Tokyo.Seconds, Hm(10, 0));
    CHECK_EQ(ClocksAt(At(2026, 12, 8, 20, 0)).Tokyo.Day, 9);
}

static void TestSessions()
{
    // A Tuesday morning in New York
    Snapshot State = At_(2026, 12, 8, 10, 0);
    CHECK_EQ(State.Lanes[LANE_NEW_YORK], BAND_OPEN);
    CHECK_EQ(State.Lanes[LANE_LONDON], BAND_OPEN);
    CHECK_EQ(State.Lanes[LANE_TOKYO], BAND_NONE);
    CHECK_EQ(State.Lanes[LANE_FX_LONDON], BAND_OPEN);
    CHECK_EQ(State.Lanes[LANE_FX_NEW_YORK], BAND_OPEN);
    CHECK_EQ(State.Lanes[LANE_CME], BAND_OPEN);

    CHECK_EQ(At_(2026, 12, 8, 9, 0).Lanes[LANE_NEW_YORK], BAND_PRE_MARKET);
    CHECK_EQ(At_(2026, 12, 8, 16, 30).Lanes[LANE_NEW_YORK], BAND_POST_MARKET);
    CHECK_EQ(At_(2026, 12, 8, 17, 30).Lanes[LANE_CME], BAND_BREAK);
    CHECK_EQ(At_(2026, 12, 8, 18, 0).Lanes[LANE_CME], BAND_OPEN);

    // Tokyo runs past New York midnight, with lunch at 21:30 ET in winter
    CHECK_EQ(At_(2026, 12, 8, 19, 30).Lanes[LANE_TOKYO], BAND_OPEN);
    CHECK_EQ(At_(2026, 12, 8, 21, 45).Lanes[LANE_TOKYO], BAND_LUNCH);
    CHECK_EQ(At_(2026, 12, 9, 0, 30).Lanes[LANE_TOKYO], BAND_OPEN);
    CHECK_EQ(At_(2026, 12, 9, 1, 30).Lanes[LANE_TOKYO], BAND_NONE);
    CHECK_EQ(At_(2026, 12, 8, 23, 15).Lanes[LANE_HONG_KONG], BAND_LUNCH);
    CHECK_EQ(At_(2026, 12, 8, 23, 0).Lanes[LANE_INDIA], BAND_OPEN);

    Settings NoLunch;
    NoLunch.ShowLunchBreaks = false;
    CHECK_EQ(At_(2026, 12, 8, 21, 45, NoLunch).Lanes[LANE_TOKYO], BAND_OPEN);

    // London follows its own clock change: 04:00 ET before 29 March, 03:00 after
    CHECK_EQ(At_(2026, 3, 10, 3, 30).Lanes[LANE_LONDON], BAND_NONE);
    CHECK_EQ(At_(2026, 3, 10, 4, 0).Lanes[LANE_LONDON], BAND_OPEN);
    CHECK_EQ(At_(2026, 4, 7, 3, 30).Lanes[LANE_LONDON], BAND_OPEN);

    // Sydney opens at 18:00 ET in December and 20:00 ET in June
    CHECK_EQ(At_(2026, 12, 8, 18, 30).Lanes[LANE_SYDNEY], BAND_OPEN);
    CHECK_EQ(At_(2026, 6, 9, 18, 30).Lanes[LANE_SYDNEY], BAND_NONE);
    CHECK_EQ(At_(2026, 6, 9, 20, 30).Lanes[LANE_SYDNEY], BAND_OPEN);

    // Weekends
    State = At_(2026, 12, 5, 12, 0);
    CHECK_EQ(State.Rows[ROW_STOCKS], BAND_WEEKEND);
    CHECK_EQ(State.Rows[ROW_FOREX], BAND_WEEKEND);
    CHECK_EQ(State.Lanes[LANE_CME], BAND_WEEKEND);
    CHECK_EQ(EffectiveBand(State, LANE_LONDON), BAND_WEEKEND);
    CHECK_EQ(At_(2026, 12, 4, 17, 0).Lanes[LANE_CME], BAND_WEEKEND);
    CHECK_EQ(At_(2026, 12, 4, 17, 0).Rows[ROW_STOCKS], BAND_NONE);   // post market until 20:00
    CHECK_EQ(At_(2026, 12, 6, 17, 30).Rows[ROW_FOREX], BAND_NONE);
    CHECK_EQ(At_(2026, 12, 6, 17, 30).Lanes[LANE_CME], BAND_WEEKEND);
    CHECK_EQ(At_(2026, 12, 6, 18, 30).Rows[ROW_STOCKS], BAND_NONE);  // Sydney is open, Monday there
    CHECK_EQ(At_(2026, 12, 6, 18, 30).Lanes[LANE_SYDNEY], BAND_OPEN);

    Settings Hidden;
    Hidden.LaneEnabled[LANE_TOKYO] = false;
    CHECK_EQ(At_(2026, 12, 8, 19, 30, Hidden).Lanes[LANE_TOKYO], BAND_NONE);
}

static void TestHolidaySessions()
{
    // Thanksgiving: New York shut, Globex halts at 13:00
    Snapshot State = At_(2026, 11, 26, 11, 0);
    CHECK_EQ(State.Lanes[LANE_NEW_YORK], BAND_HOLIDAY);
    CHECK_EQ(State.Lanes[LANE_CME], BAND_OPEN);
    CHECK_EQ(At_(2026, 11, 26, 14, 0).Lanes[LANE_CME], BAND_HOLIDAY);
    CHECK_EQ(At_(2026, 11, 26, 18, 0).Lanes[LANE_CME], BAND_OPEN);
    CHECK_EQ(At_(2026, 11, 26, 11, 0).Lanes[LANE_FX_NEW_YORK], BAND_OPEN);

    // Black Friday: New York closes at 13:00 and post market runs to 17:00
    CHECK_EQ(At_(2026, 11, 27, 12, 0).Lanes[LANE_NEW_YORK], BAND_OPEN);
    CHECK_EQ(At_(2026, 11, 27, 13, 30).Lanes[LANE_NEW_YORK], BAND_POST_MARKET);
    CHECK_EQ(At_(2026, 11, 27, 13, 30).Lanes[LANE_CME], BAND_HOLIDAY);
    CHECK_EQ(At_(2026, 11, 27, 17, 30).Rows[ROW_STOCKS], BAND_WEEKEND);

    // Christmas Eve: early close, then no evening reopen before Christmas
    CHECK_EQ(At_(2026, 12, 24, 13, 0).Lanes[LANE_CME], BAND_OPEN);
    CHECK_EQ(At_(2026, 12, 24, 13, 30).Lanes[LANE_CME], BAND_HOLIDAY);
    CHECK_EQ(At_(2026, 12, 24, 19, 0).Lanes[LANE_CME], BAND_HOLIDAY);
    CHECK_EQ(At_(2026, 12, 25, 10, 0).Rows[ROW_FOREX], BAND_HOLIDAY);
    CHECK(std::strcmp(HolidayName(LANE_CME, ClocksAt(At(2026, 12, 24, 19, 0))), "Christmas") == 0);

    // Boxing Day observed in London, while New York trades
    State = At_(2026, 12, 28, 6, 0);
    CHECK_EQ(State.Lanes[LANE_LONDON], BAND_HOLIDAY);
    CHECK(std::strcmp(HolidayName(LANE_LONDON, ClocksAt(At(2026, 12, 28, 6, 0))), "Boxing Day") == 0);
    CHECK_EQ(At_(2026, 12, 28, 10, 0).Lanes[LANE_NEW_YORK], BAND_OPEN);

    // Hong Kong half day on Christmas Eve: morning only, no lunch break
    CHECK_EQ(At_(2026, 12, 23, 21, 0).Lanes[LANE_HONG_KONG], BAND_OPEN);   // 10:00 HKT
    CHECK_EQ(At_(2026, 12, 23, 23, 30).Lanes[LANE_HONG_KONG], BAND_NONE);  // 12:30 HKT

    // Tokyo's Citizens' Holiday, Tuesday 22 September 2026
    CHECK_EQ(At_(2026, 9, 21, 21, 0).Lanes[LANE_TOKYO], BAND_HOLIDAY);

    Settings NoHolidays;
    NoHolidays.ShowHolidays = false;
    CHECK_EQ(At_(2026, 11, 26, 11, 0, NoHolidays).Lanes[LANE_NEW_YORK], BAND_OPEN);
    CHECK_EQ(At_(2026, 11, 26, 14, 0, NoHolidays).Lanes[LANE_CME], BAND_OPEN);
}

// Runs the study's box rule over a sequence of bars and returns each box as
// its first and last bar
static std::vector<std::pair<int, int>> Boxes(const std::vector<Instant>& Starts, int Hub, const Settings& Config)
{
    std::vector<std::pair<int, int>> Result;
    int Start = -1;
    for (int Index = 0; Index < static_cast<int>(Starts.size()); ++Index)
    {
        const bool In = InSessionBox(ClassifyBar(ClocksAt, Starts[Index], 300, Config).Lanes[Hub]);
        if (Start >= 0 && (!In || SessionClosedInGap(ClocksAt, Starts[Index - 1] + 300, Starts[Index], Config, Hub)))
        {
            Result.push_back({ Start, Index - 1 });
            Start = -1;
        }
        if (In && Start < 0)
            Start = Index;
    }
    if (Start >= 0)
        Result.push_back({ Start, static_cast<int>(Starts.size()) - 1 });
    return Result;
}

// 5-minute bars from Start to End, New York time, on each listed day
static std::vector<Instant> Session(std::initializer_list<int> Days, int Year, int Month, int StartHour,
    int StartMinute, int EndHour, int EndMinute)
{
    std::vector<Instant> Starts;
    for (int Day : Days)
    {
        for (Instant Time = At(Year, Month, Day, StartHour, StartMinute); Time < At(Year, Month, Day, EndHour, EndMinute);
             Time += 300)
            Starts.push_back(Time);
    }
    return Starts;
}

static void TestSessionBoxes()
{
    // A regular-hours chart: one New York box per day
    const std::vector<Instant> Week = Session({ 7, 8, 9 }, 2026, 12, 9, 30, 16, 0);
    const auto Daily = Boxes(Week, LANE_NEW_YORK, Defaults);
    CHECK_EQ(static_cast<int>(Daily.size()), 3);
    CHECK_EQ(Daily[1].first, 78);
    CHECK_EQ(Daily[1].second, 155);

    // Without pre and post market, Friday keeps its last bar
    Settings Regular;
    Regular.ShowExtendedHours = false;
    const auto Friday = Boxes(Session({ 4 }, 2026, 12, 9, 30, 16, 0), LANE_NEW_YORK, Regular);
    CHECK_EQ(static_cast<int>(Friday.size()), 1);
    CHECK_EQ(Friday[0].second, 77);

    // Thanksgiving splits the week even when holidays are hidden
    Settings NoHolidays;
    NoHolidays.ShowHolidays = false;
    const std::vector<Instant> Thanksgiving = Session({ 25, 27 }, 2026, 11, 9, 30, 16, 0);
    CHECK_EQ(static_cast<int>(Boxes(Thanksgiving, LANE_NEW_YORK, NoHolidays).size()), 2);
    CHECK_EQ(static_cast<int>(Boxes(Thanksgiving, LANE_NEW_YORK, Defaults).size()), 2);

    // A missing day of data splits too
    CHECK_EQ(static_cast<int>(Boxes(Session({ 7, 9 }, 2026, 12, 9, 30, 16, 0), LANE_NEW_YORK, Defaults).size()), 2);

    // The Tokyo lunch break, with no bars during it, stays inside one box
    std::vector<Instant> Tokyo = Session({ 8 }, 2026, 12, 19, 0, 21, 30);
    const std::vector<Instant> Afternoon = Session({ 8 }, 2026, 12, 22, 30, 23, 59);
    Tokyo.insert(Tokyo.end(), Afternoon.begin(), Afternoon.end());
    for (const Settings& Config : { Defaults, Regular })
    {
        const auto Lunch = Boxes(Tokyo, LANE_TOKYO, Config);
        CHECK_EQ(static_cast<int>(Lunch.size()), 1);
    }

    // ES through the maintenance break: the break ends no session box
    const auto Overnight = Boxes(Session({ 8 }, 2026, 12, 0, 0, 23, 55), LANE_LONDON, Defaults);
    CHECK_EQ(static_cast<int>(Overnight.size()), 1);
}

static void TestBars()
{
    // The last bar before the maintenance break carries it
    Snapshot Bar = ClassifyBar(ClocksAt, At(2026, 12, 8, 16, 55), 300, Defaults);
    CHECK_EQ(Bar.Lanes[LANE_CME], BAND_OPEN);
    MarkGapAfterBar(ClocksAt, At(2026, 12, 8, 17, 0), At(2026, 12, 8, 18, 0), Defaults, Bar);
    CHECK_EQ(Bar.Lanes[LANE_CME], BAND_BREAK);

    // Also after a few quiet minutes
    Bar = ClassifyBar(ClocksAt, At(2026, 12, 8, 16, 45), 300, Defaults);
    MarkGapAfterBar(ClocksAt, At(2026, 12, 8, 16, 50), At(2026, 12, 8, 18, 0), Defaults, Bar);
    CHECK_EQ(Bar.Lanes[LANE_CME], BAND_BREAK);

    // A short gap in an open market is not a closure
    Bar = ClassifyBar(ClocksAt, At(2026, 12, 8, 3, 0), 300, Defaults);
    MarkGapAfterBar(ClocksAt, At(2026, 12, 8, 3, 5), At(2026, 12, 8, 3, 25), Defaults, Bar);
    CHECK_EQ(Bar.Lanes[LANE_CME], BAND_OPEN);
    CHECK_EQ(Bar.Lanes[LANE_LONDON], BAND_OPEN);

    // The Friday close carries the weekend in every row
    Bar = ClassifyBar(ClocksAt, At(2026, 12, 4, 16, 55), 300, Defaults);
    CHECK_EQ(Bar.Lanes[LANE_NEW_YORK], BAND_POST_MARKET);
    MarkGapAfterBar(ClocksAt, At(2026, 12, 4, 17, 0), At(2026, 12, 6, 18, 0), Defaults, Bar);
    CHECK_EQ(Bar.Lanes[LANE_CME], BAND_WEEKEND);
    CHECK_EQ(Bar.Rows[ROW_STOCKS], BAND_WEEKEND);
    CHECK_EQ(Bar.Rows[ROW_FOREX], BAND_WEEKEND);
    CHECK_EQ(Bar.Lanes[LANE_NEW_YORK], BAND_NONE);

    // A live bar running into the break
    Bar = ClassifyBar(ClocksAt, At(2026, 12, 8, 16, 55), 300, Defaults);
    MarkClosureAtLiveBarEnd(ClocksAt, At(2026, 12, 8, 17, 0), Defaults, Bar);
    CHECK_EQ(Bar.Lanes[LANE_CME], BAND_BREAK);

    // Bars are classified at their midpoint
    CHECK_EQ(ClassifyBar(ClocksAt, At(2026, 12, 8, 9, 25), 300, Defaults).Lanes[LANE_NEW_YORK], BAND_PRE_MARKET);
    CHECK_EQ(ClassifyBar(ClocksAt, At(2026, 12, 8, 9, 30), 300, Defaults).Lanes[LANE_NEW_YORK], BAND_OPEN);

    // A four-hour bar that reaches into the break
    CHECK_EQ(ClassifyBar(ClocksAt, At(2026, 12, 8, 14, 0), 4 * 3600, Defaults).Lanes[LANE_CME], BAND_BREAK);
}

static void TestLookAhead()
{
    const Instant Now = At(2026, 12, 8, 10, 0) + 30;
    const Outlook Ahead = LookAhead(ClocksAt, Now, Defaults);

    CHECK_EQ(Ahead.Lanes[LANE_NEW_YORK].Now, BAND_OPEN);
    CHECK_EQ(Ahead.Lanes[LANE_NEW_YORK].OpenIn, 0);
    CHECK_EQ(Ahead.Lanes[LANE_NEW_YORK].ChangeIn, 6 * 3600 - 30);
    CHECK_EQ(Ahead.Lanes[LANE_NEW_YORK].Next, BAND_POST_MARKET);
    CHECK_EQ(Ahead.Lanes[LANE_LONDON].ChangeIn, Hm(1, 30) - 30);
    CHECK_EQ(Ahead.Lanes[LANE_TOKYO].OpenIn, 9 * 3600 - 30);
    CHECK_EQ(Ahead.Lanes[LANE_CME].ChangeIn, 7 * 3600 - 30);
    CHECK_EQ(Ahead.Lanes[LANE_CME].Next, BAND_BREAK);

    char Text[512];
    LaneStatusText(LANE_NEW_YORK, Ahead.Lanes[LANE_NEW_YORK], ClocksAt(Now), Text, sizeof(Text));
    CHECK(std::strcmp(Text, "NY  closes in 5:59:30") == 0);
    LaneStatusText(LANE_TOKYO, Ahead.Lanes[LANE_TOKYO], ClocksAt(Now), Text, sizeof(Text));
    CHECK(std::strcmp(Text, "TKY  opens in 8:59:30") == 0);
    MarketsStatusText(Ahead, Defaults, Text, sizeof(Text));
    CHECK(std::strcmp(Text, " | Open: LDN closes in 1:29:30, NY closes in 5:59:30 | Next: SYD in 7:59:30 | FX: LDN+NY | CME: open, break in 6:59:30") == 0);

    MarketsStatusText(Ahead, Defaults, Text, sizeof(Text), true);
    CHECK(std::strcmp(Text, " | Open: LDN, NY | Next: SYD in 7:59:30 | FX: LDN+NY | CME: open") == 0);

    char Small[12];
    MarketsStatusText(Ahead, Defaults, Small, sizeof(Small));
    CHECK_EQ(std::strlen(Small), sizeof(Small) - 1);

    // From Friday afternoon, London's next open is Monday 03:00 ET
    const Outlook Weekend = LookAhead(ClocksAt, At(2026, 12, 4, 15, 0), Defaults);
    CHECK_EQ(Weekend.Lanes[LANE_LONDON].OpenIn, 2 * DAY_SECONDS + 12 * 3600);
    CHECK_EQ(Weekend.Lanes[LANE_CME].Next, BAND_WEEKEND);

    // Through a holiday: Christmas Day 2026 is a Friday
    const Outlook Christmas = LookAhead(ClocksAt, At(2026, 12, 24, 14, 0), Defaults);
    CHECK_EQ(Christmas.Lanes[LANE_CME].Now, BAND_HOLIDAY);
    CHECK_EQ(Christmas.Lanes[LANE_CME].OpenIn, At(2026, 12, 27, 18, 0) - At(2026, 12, 24, 14, 0));
    LaneStatusText(LANE_CME, Christmas.Lanes[LANE_CME], ClocksAt(At(2026, 12, 24, 14, 0)), Text, sizeof(Text));
    CHECK(std::strcmp(Text, "CME  Christmas Eve, early close, opens in 3d 4:00:00") == 0);
}

static void TestPresentation()
{
    // Hong Kong and India enter January at 11:00 and 13:30 New York time.
    const Instant Start = At(2025, 12, 31, 11, 0);
    const Instant End = At(2027, 12, 31, 11, 0);
    const int Offset = Hm(2, 30);
    Settings Config;
    auto Warning = [&](Instant Time) { return CalendarWarning(ClocksAt(Time), Config); };
    CHECK(std::strcmp(Warning(Start - 1), " | Partial holidays: HK + India") == 0);
    CHECK(std::strcmp(Warning(Start), " | Partial holidays: India") == 0);
    CHECK(std::strcmp(Warning(Start + Offset - 1), " | Partial holidays: India") == 0);
    CHECK(!*Warning(Start + Offset));
    CHECK(!*Warning(End - 1));
    CHECK(std::strcmp(Warning(End), " | Partial holidays: HK") == 0);
    CHECK(std::strcmp(Warning(End + Offset - 1), " | Partial holidays: HK") == 0);
    CHECK(std::strcmp(Warning(End + Offset), " | Partial holidays: HK + India") == 0);
    Config.LaneEnabled[LANE_HONG_KONG] = false;
    CHECK(!*Warning(End));
    Config.LaneEnabled[LANE_INDIA] = false;
    CHECK(!*Warning(Start - 1));
    Config = Defaults;
    Config.ShowHolidays = false;
    CHECK(!*Warning(Start - 1));
    CHECK_EQ(HkHolidayCode(Date(2027, 2, 8)), HK_LUNAR_NEW_YEAR);
    CHECK_EQ(InHolidayCode(Date(2027, 10, 29)), IN_DIWALI);
    CHECK_EQ(HkHolidayCode(Date(2025, 4, 21)), HK_EASTER_MONDAY);
    CHECK_EQ(InHolidayCode(Date(2028, 1, 26)), IN_REPUBLIC_DAY);

    CHECK_EQ(BandColor(Colors::LONDON, Colors::LONDON, false), Colors::LONDON);
    CHECK_EQ(BandColor(Colors::LONDON, Colors::LONDON, true), 0x0072B2);
    CHECK_EQ(BandColor(Colors::TOKYO, Colors::LONDON, true), Colors::TOKYO);
    CHECK_EQ(BandColor(0, Colors::LONDON, true), 0);

    char Text[128];
    const Instant Lunch = At(2026, 12, 8, 21, 30);
    for (Instant Time : {Lunch - 1, Lunch})
    {
        const Outlook Ahead = LookAhead(ClocksAt, Time, Defaults);
        LaneStatusText(LANE_TOKYO, Ahead.Lanes[LANE_TOKYO], ClocksAt(Time), Text, sizeof(Text));
        CHECK(std::strcmp(Text, Time == Lunch ? "TKY  lunch, resumes in 1:00:00" : "TKY  lunch in 0:01") == 0);
    }
}

static void TestText()
{
    char Buffer[32];
    FormatDuration(59, Buffer, sizeof(Buffer));
    CHECK(std::strcmp(Buffer, "0:59") == 0);
    FormatDuration(3 * 3600 + 5 * 60 + 9, Buffer, sizeof(Buffer));
    CHECK(std::strcmp(Buffer, "3:05:09") == 0);
    FormatDuration(2 * DAY_SECONDS + 4 * 3600, Buffer, sizeof(Buffer));
    CHECK(std::strcmp(Buffer, "2d 4:00:00") == 0);
    FormatDuration(-5, Buffer, sizeof(Buffer));
    CHECK(std::strcmp(Buffer, "0:00") == 0);
}

int main()
{
    TestCalendar();
    TestHolidays();
    TestZones();
    TestSessions();
    TestHolidaySessions();
    TestBars();
    TestSessionBoxes();
    TestLookAhead();
    TestPresentation();
    TestText();

    std::printf("%d checks, %d failed\n", Checks, Failures);
    return Failures == 0 ? 0 : 1;
}
