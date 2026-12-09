// CS-Market-Schedule.cpp
// Market Schedule for Sierra Chart
//
// A tray under the price graph with three rows:
// - Stocks: Sydney, Tokyo, Hong Kong, India, London and New York exchange hours,
//   US pre and post market, and the Tokyo and Hong Kong lunch breaks
// - Forex: the Sydney, Tokyo, London and New York interbank desks
// - CME: Globex trading, the daily maintenance break and the weekend
//
// Every market keeps its own local hours, so the bands follow each city's clock
// changes whatever time zone the chart uses. The region name is a live status
// line with countdowns, and each lane is labeled with its own.

#include "sierrachart.h"

SCDLLName("Market Schedule")

//==============================================================================
// Schedule core
//
// Plain C++ with no Sierra Chart types, so the render harness and tests in
// tools/render can compile the same rules the study runs.
//==============================================================================
namespace MarketSchedule
{
    // Seconds since 1970-01-01 00:00 on whatever clock the caller uses
    typedef long long Instant;

    const int DAY_SECONDS = 86400;

    constexpr int Hm(int Hour, int Minute)
    {
        return Hour * 3600 + Minute * 60;
    }

    //--------------------------------------------------------------------------
    // Calendar arithmetic
    //--------------------------------------------------------------------------
    struct LocalTime
    {
        int Year = 1970;
        int Month = 1;
        int Day = 1;
        int Weekday = 4;  // 0 = Sunday
        int Seconds = 0;  // since local midnight
    };

    // Days since 1970-01-01 for a proleptic Gregorian date
    inline long long DaysFromCivil(int Year, int Month, int Day)
    {
        const int Y = Year - (Month <= 2 ? 1 : 0);
        const long long Era = (Y >= 0 ? Y : Y - 399) / 400;
        const int YearOfEra = static_cast<int>(Y - Era * 400);
        const int ShiftedMonth = Month > 2 ? Month - 3 : Month + 9;
        const int DayOfYear = (153 * ShiftedMonth + 2) / 5 + Day - 1;
        const int DayOfEra = YearOfEra * 365 + YearOfEra / 4 - YearOfEra / 100 + DayOfYear;
        return Era * 146097 + DayOfEra - 719468;
    }

    inline LocalTime ToLocalTime(Instant LocalSeconds)
    {
        long long Days = LocalSeconds / DAY_SECONDS;
        long long Remainder = LocalSeconds % DAY_SECONDS;
        if (Remainder < 0)
        {
            Remainder += DAY_SECONDS;
            --Days;
        }

        LocalTime Result;
        Result.Seconds = static_cast<int>(Remainder);
        Result.Weekday = static_cast<int>(((Days % 7) + 11) % 7);

        const long long Shifted = Days + 719468;
        const long long Era = (Shifted >= 0 ? Shifted : Shifted - 146096) / 146097;
        const int DayOfEra = static_cast<int>(Shifted - Era * 146097);
        const int YearOfEra = (DayOfEra - DayOfEra / 1460 + DayOfEra / 36524 - DayOfEra / 146096) / 365;
        const int DayOfYear = DayOfEra - (365 * YearOfEra + YearOfEra / 4 - YearOfEra / 100);
        const int ShiftedMonth = (5 * DayOfYear + 2) / 153;

        Result.Day = DayOfYear - (153 * ShiftedMonth + 2) / 5 + 1;
        Result.Month = ShiftedMonth < 10 ? ShiftedMonth + 3 : ShiftedMonth - 9;
        Result.Year = static_cast<int>(YearOfEra + Era * 400) + (Result.Month <= 2 ? 1 : 0);
        return Result;
    }

    //--------------------------------------------------------------------------
    // Markets, lanes and bands
    //--------------------------------------------------------------------------
    // Local wall clocks of the six exchange cities at one instant
    struct Clocks
    {
        LocalTime NewYork;
        LocalTime London;
        LocalTime Sydney;
        LocalTime Tokyo;
        LocalTime HongKong;
        LocalTime India;
    };

    enum Lane
    {
        LANE_SYDNEY,
        LANE_TOKYO,
        LANE_HONG_KONG,
        LANE_INDIA,
        LANE_LONDON,
        LANE_NEW_YORK,
        LANE_FX_SYDNEY,
        LANE_FX_TOKYO,
        LANE_FX_LONDON,
        LANE_FX_NEW_YORK,
        LANE_CME,
        LANE_COUNT
    };

    enum Row
    {
        ROW_STOCKS,
        ROW_FOREX,
        ROW_CME,
        ROW_COUNT
    };

    enum Band
    {
        BAND_NONE,
        BAND_OPEN,
        BAND_PRE_MARKET,
        BAND_POST_MARKET,
        BAND_LUNCH,
        BAND_HOLIDAY,
        BAND_WEEKEND,
        BAND_BREAK
    };

    inline Row RowOfLane(int LaneIndex)
    {
        if (LaneIndex <= LANE_NEW_YORK)
            return ROW_STOCKS;
        if (LaneIndex <= LANE_FX_NEW_YORK)
            return ROW_FOREX;
        return ROW_CME;
    }

    inline const char* LaneShortName(int LaneIndex)
    {
        static const char* const Names[LANE_COUNT] =
            { "SYD", "TKY", "HK", "IND", "LDN", "NY", "SYD", "TKY", "LDN", "NY", "CME" };
        return (LaneIndex >= 0 && LaneIndex < LANE_COUNT) ? Names[LaneIndex] : "";
    }

    inline const char* LaneFullName(int LaneIndex)
    {
        static const char* const Names[LANE_COUNT] =
        {
            "Sydney (ASX)", "Tokyo (TSE)", "Hong Kong (HKEX)", "India (NSE)", "London (LSE)",
            "New York (NYSE)", "Sydney forex", "Tokyo forex", "London forex", "New York forex",
            "CME Globex"
        };
        return (LaneIndex >= 0 && LaneIndex < LANE_COUNT) ? Names[LaneIndex] : "";
    }

    // Opening hours in seconds after local midnight. Exchange hours never wrap
    // past midnight in their own city, so Start must be before End.
    struct Hours
    {
        int Start;
        int End;
    };

    inline bool IsWeekday(const LocalTime& Time)
    {
        return Time.Weekday >= 1 && Time.Weekday <= 5;
    }

    inline bool InHours(const LocalTime& Time, const Hours& Window)
    {
        return IsWeekday(Time) && Window.Start < Window.End
            && Time.Seconds >= Window.Start && Time.Seconds < Window.End;
    }

    struct Settings
    {
        // Exchanges, each in its own city's time
        Hours Sydney { Hm(10, 0), Hm(16, 0) };
        Hours Tokyo { Hm(9, 0), Hm(15, 30) };
        Hours HongKong { Hm(9, 30), Hm(16, 0) };
        Hours India { Hm(9, 15), Hm(15, 30) };
        Hours London { Hm(8, 0), Hm(16, 30) };
        Hours NewYork { Hm(9, 30), Hm(16, 0) };
        Hours PreMarket { Hm(4, 0), Hm(9, 30) };
        Hours PostMarket { Hm(16, 0), Hm(20, 0) };
        Hours TokyoLunch { Hm(11, 30), Hm(12, 30) };
        Hours HongKongLunch { Hm(12, 0), Hm(13, 0) };

        // Interbank forex desks, each in its own city's time
        Hours FxSydney { Hm(8, 0), Hm(17, 0) };
        Hours FxTokyo { Hm(9, 0), Hm(18, 0) };
        Hours FxLondon { Hm(8, 0), Hm(17, 0) };
        Hours FxNewYork { Hm(8, 0), Hm(17, 0) };

        // CME Globex daily maintenance break in New York time. The week also
        // closes on Friday at its start and opens on Sunday at its end.
        Hours CmeBreak { Hm(17, 0), Hm(18, 0) };

        bool LaneEnabled[LANE_COUNT] = { true, true, true, true, true, true, true, true, true, true, true };
        bool ShowExtendedHours = true;
        bool ShowLunchBreaks = true;
        bool ShowWeekends = true;
    };

    // What each lane shows at one instant. A row closure (weekend, or a forex
    // holiday) covers the whole row and leaves its lanes empty.
    struct Snapshot
    {
        Band Lanes[LANE_COUNT] = {};
        Band Rows[ROW_COUNT] = {};
    };

    inline Band EffectiveBand(const Snapshot& State, int LaneIndex)
    {
        const Band RowBand = State.Rows[RowOfLane(LaneIndex)];
        return RowBand != BAND_NONE ? RowBand : State.Lanes[LaneIndex];
    }

    inline bool IsCmeBreak(const LocalTime& NewYork, const Settings& Config)
    {
        return NewYork.Weekday >= 1 && NewYork.Weekday <= 4
            && NewYork.Seconds >= Config.CmeBreak.Start && NewYork.Seconds < Config.CmeBreak.End;
    }

    inline Snapshot Classify(const Clocks& Now, const Settings& Config)
    {
        Snapshot Result;
        const bool* Enabled = Config.LaneEnabled;
        const LocalTime& NewYork = Now.NewYork;
        const int Weekday = NewYork.Weekday;
        const int Seconds = NewYork.Seconds;

        //----------------------------------------------------------------------
        // Stocks
        //----------------------------------------------------------------------
        const bool SydneyHours = InHours(Now.Sydney, Config.Sydney);
        const bool TokyoHours = InHours(Now.Tokyo, Config.Tokyo);
        const bool HongKongHours = InHours(Now.HongKong, Config.HongKong);
        const bool IndiaHours = InHours(Now.India, Config.India);
        const bool LondonHours = InHours(Now.London, Config.London);
        const bool NewYorkHours = InHours(NewYork, Config.NewYork);
        const bool PreHours = Config.ShowExtendedHours && InHours(NewYork, Config.PreMarket);
        const bool PostHours = Config.ShowExtendedHours && InHours(NewYork, Config.PostMarket);

        // The stock week ends after the last New York session on Friday and
        // starts again when the first enabled Asian exchange opens.
        const int FridayClose = Config.ShowExtendedHours ? Config.PostMarket.End : Config.NewYork.End;
        const bool AsiaOpen = (Enabled[LANE_SYDNEY] && SydneyHours) || (Enabled[LANE_TOKYO] && TokyoHours)
            || (Enabled[LANE_HONG_KONG] && HongKongHours) || (Enabled[LANE_INDIA] && IndiaHours);
        const bool StocksWeekend = (Weekday == 5 && Seconds >= FridayClose) || Weekday == 6
            || (Weekday == 0 && !AsiaOpen);

        if (StocksWeekend)
        {
            Result.Rows[ROW_STOCKS] = Config.ShowWeekends ? BAND_WEEKEND : BAND_NONE;
        }
        else
        {
            if (SydneyHours)
                Result.Lanes[LANE_SYDNEY] = BAND_OPEN;

            if (TokyoHours)
                Result.Lanes[LANE_TOKYO] = Config.ShowLunchBreaks && InHours(Now.Tokyo, Config.TokyoLunch)
                    ? BAND_LUNCH : BAND_OPEN;

            if (HongKongHours)
                Result.Lanes[LANE_HONG_KONG] = Config.ShowLunchBreaks && InHours(Now.HongKong, Config.HongKongLunch)
                    ? BAND_LUNCH : BAND_OPEN;

            if (IndiaHours)
                Result.Lanes[LANE_INDIA] = BAND_OPEN;

            if (LondonHours)
                Result.Lanes[LANE_LONDON] = BAND_OPEN;

            if (NewYorkHours)
                Result.Lanes[LANE_NEW_YORK] = BAND_OPEN;
            else if (PreHours)
                Result.Lanes[LANE_NEW_YORK] = BAND_PRE_MARKET;
            else if (PostHours)
                Result.Lanes[LANE_NEW_YORK] = BAND_POST_MARKET;
        }

        //----------------------------------------------------------------------
        // Forex: the interbank week runs from Sunday to Friday 17:00 New York
        //----------------------------------------------------------------------
        const bool ForexWeekend = (Weekday == 5 && Seconds >= Hm(17, 0)) || Weekday == 6
            || (Weekday == 0 && Seconds < Hm(17, 0));

        if (ForexWeekend)
        {
            Result.Rows[ROW_FOREX] = Config.ShowWeekends ? BAND_WEEKEND : BAND_NONE;
        }
        else
        {
            if (InHours(Now.Sydney, Config.FxSydney))
                Result.Lanes[LANE_FX_SYDNEY] = BAND_OPEN;
            if (InHours(Now.Tokyo, Config.FxTokyo))
                Result.Lanes[LANE_FX_TOKYO] = BAND_OPEN;
            if (InHours(Now.London, Config.FxLondon))
                Result.Lanes[LANE_FX_LONDON] = BAND_OPEN;
            if (InHours(NewYork, Config.FxNewYork))
                Result.Lanes[LANE_FX_NEW_YORK] = BAND_OPEN;
        }

        //----------------------------------------------------------------------
        // CME Globex
        //----------------------------------------------------------------------
        const bool CmeWeekend = (Weekday == 5 && Seconds >= Config.CmeBreak.Start) || Weekday == 6
            || (Weekday == 0 && Seconds < Config.CmeBreak.End);

        if (CmeWeekend)
            Result.Lanes[LANE_CME] = Config.ShowWeekends ? BAND_WEEKEND : BAND_NONE;
        else if (IsCmeBreak(NewYork, Config))
            Result.Lanes[LANE_CME] = BAND_BREAK;
        else
            Result.Lanes[LANE_CME] = BAND_OPEN;

        for (int LaneIndex = 0; LaneIndex < LANE_COUNT; ++LaneIndex)
        {
            if (!Enabled[LaneIndex])
                Result.Lanes[LaneIndex] = BAND_NONE;
        }

        return Result;
    }

    //--------------------------------------------------------------------------
    // Bars
    //--------------------------------------------------------------------------
    // A bar is classified at its midpoint. Long bars that reach into the CME
    // break are marked for it too.
    template <class ClocksAtFunction>
    Snapshot ClassifyBar(ClocksAtFunction& ClocksAt, Instant BarStart, int BarSeconds, const Settings& Config)
    {
        Snapshot Result = Classify(ClocksAt(BarStart + BarSeconds / 2), Config);

        if (BarSeconds > 1800 && Result.Lanes[LANE_CME] == BAND_OPEN)
        {
            if (IsCmeBreak(ClocksAt(BarStart).NewYork, Config)
                || IsCmeBreak(ClocksAt(BarStart + BarSeconds - 1).NewYork, Config))
                Result.Lanes[LANE_CME] = BAND_BREAK;
        }

        return Result;
    }

    // No bars print while a market is closed, so a closure would leave no trace
    // on a bar-based chart. The bar before the closure carries it instead.
    // Probe is the middle of the gap after the bar, or the end of a live bar.
    inline void MarkClosure(const Snapshot& AtProbe, Snapshot& Bar)
    {
        const Band Cme = AtProbe.Lanes[LANE_CME];
        if (Cme == BAND_BREAK || Cme == BAND_HOLIDAY || Cme == BAND_WEEKEND)
            Bar.Lanes[LANE_CME] = Cme;

        for (int RowIndex = ROW_STOCKS; RowIndex <= ROW_FOREX; ++RowIndex)
        {
            if (AtProbe.Rows[RowIndex] == BAND_NONE)
                continue;

            Bar.Rows[RowIndex] = AtProbe.Rows[RowIndex];
            for (int LaneIndex = 0; LaneIndex < LANE_COUNT; ++LaneIndex)
            {
                if (RowOfLane(LaneIndex) == RowIndex)
                    Bar.Lanes[LaneIndex] = BAND_NONE;
            }
        }
    }

    // Gaps shorter than this are quiet markets, not closures
    const int MIN_CLOSURE_GAP_SECONDS = 600;

    template <class ClocksAtFunction>
    void MarkGapAfterBar(ClocksAtFunction& ClocksAt, Instant BarEnd, Instant NextBarStart,
        const Settings& Config, Snapshot& Bar)
    {
        if (NextBarStart - BarEnd < MIN_CLOSURE_GAP_SECONDS)
            return;

        MarkClosure(Classify(ClocksAt(BarEnd + (NextBarStart - BarEnd) / 2), Config), Bar);
    }

    template <class ClocksAtFunction>
    void MarkClosureAtLiveBarEnd(ClocksAtFunction& ClocksAt, Instant BarEnd, const Settings& Config, Snapshot& Bar)
    {
        MarkClosure(Classify(ClocksAt(BarEnd), Config), Bar);
    }

    //--------------------------------------------------------------------------
    // Looking ahead from now
    //--------------------------------------------------------------------------
    struct LaneOutlook
    {
        Band Now = BAND_NONE;
        Band Next = BAND_NONE;
        int ChangeIn = -1;  // seconds until the band changes, -1 past the horizon
        int OpenIn = -1;    // seconds until the next regular session, 0 while open
    };

    struct Outlook
    {
        LaneOutlook Lanes[LANE_COUNT];
    };

    const int LOOKAHEAD_DAYS = 8;

    // Walks forward in five-minute steps and settles each change to the minute.
    // Sessions start and end on whole minutes, so that is exact.
    template <class ClocksAtFunction>
    Outlook LookAhead(ClocksAtFunction& ClocksAt, Instant Now, const Settings& Config)
    {
        Outlook Result;
        const Snapshot Current = Classify(ClocksAt(Now), Config);

        int Pending = 0;
        bool ChangeFound[LANE_COUNT] = {};
        bool OpenFound[LANE_COUNT] = {};
        for (int LaneIndex = 0; LaneIndex < LANE_COUNT; ++LaneIndex)
        {
            LaneOutlook& Lane = Result.Lanes[LaneIndex];
            Lane.Now = EffectiveBand(Current, LaneIndex);
            if (!Config.LaneEnabled[LaneIndex])
            {
                ChangeFound[LaneIndex] = OpenFound[LaneIndex] = true;
                continue;
            }

            if (Lane.Now == BAND_OPEN)
            {
                Lane.OpenIn = 0;
                OpenFound[LaneIndex] = true;
            }
            Pending += 2 - (OpenFound[LaneIndex] ? 1 : 0);
        }

        auto Visit = [&](Instant When)
        {
            const Snapshot State = Classify(ClocksAt(When), Config);
            for (int LaneIndex = 0; LaneIndex < LANE_COUNT; ++LaneIndex)
            {
                LaneOutlook& Lane = Result.Lanes[LaneIndex];
                const Band Value = EffectiveBand(State, LaneIndex);
                if (!ChangeFound[LaneIndex] && Value != Lane.Now)
                {
                    ChangeFound[LaneIndex] = true;
                    Lane.ChangeIn = static_cast<int>(When - Now);
                    Lane.Next = Value;
                    --Pending;
                }
                if (!OpenFound[LaneIndex] && Value == BAND_OPEN)
                {
                    OpenFound[LaneIndex] = true;
                    Lane.OpenIn = static_cast<int>(When - Now);
                    --Pending;
                }
            }
        };

        const Instant FirstMinute = (Now / 60 + 1) * 60;
        const Instant Horizon = Now + static_cast<Instant>(LOOKAHEAD_DAYS) * DAY_SECONDS;
        Snapshot Previous = Current;
        Instant PreviousTime = Now;

        for (Instant When = FirstMinute; When <= Horizon && Pending > 0; When += 300)
        {
            const Snapshot State = Classify(ClocksAt(When), Config);

            bool Changed = false;
            for (int LaneIndex = 0; LaneIndex < LANE_COUNT && !Changed; ++LaneIndex)
                Changed = EffectiveBand(State, LaneIndex) != EffectiveBand(Previous, LaneIndex);

            if (Changed)
            {
                // Settle every minute since the last step, in order
                for (Instant Minute = (PreviousTime / 60 + 1) * 60; Minute <= When; Minute += 60)
                    Visit(Minute);
            }

            Previous = State;
            PreviousTime = When;
        }

        return Result;
    }

    //--------------------------------------------------------------------------
    // Text
    //--------------------------------------------------------------------------
    // "2d 4:05:09", "4:05:09" or "5:09"
    inline void FormatDuration(int TotalSeconds, char* Buffer, int BufferSize)
    {
        if (TotalSeconds < 0)
            TotalSeconds = 0;

        const int Days = TotalSeconds / DAY_SECONDS;
        const int Hours = (TotalSeconds % DAY_SECONDS) / 3600;
        const int Minutes = (TotalSeconds % 3600) / 60;
        const int Seconds = TotalSeconds % 60;

        if (Days > 0)
            snprintf(Buffer, BufferSize, "%dd %d:%02d:%02d", Days, Hours, Minutes, Seconds);
        else if (Hours > 0)
            snprintf(Buffer, BufferSize, "%d:%02d:%02d", Hours, Minutes, Seconds);
        else
            snprintf(Buffer, BufferSize, "%d:%02d", Minutes, Seconds);
    }
}

#ifndef MARKET_SCHEDULE_CORE_ONLY

//==============================================================================
// Sierra Chart glue
//==============================================================================
namespace
{
    using namespace MarketSchedule;

    // Seconds from the Sierra Chart epoch (1899-12-30) to 1970-01-01
    const Instant SIERRA_EPOCH_OFFSET = 25569LL * DAY_SECONDS;

    Instant ToInstant(const SCDateTime& DateTime)
    {
        return DateTime.GetSecondsSinceBaseDate() - SIERRA_EPOCH_OFFSET;
    }

    SCDateTime ToDateTime(Instant Value)
    {
        const Instant SinceBase = Value + SIERRA_EPOCH_OFFSET;
        return SCDateTime(static_cast<int>(SinceBase / DAY_SECONDS), static_cast<int>(SinceBase % DAY_SECONDS));
    }

    const int CITY_COUNT = 6;
    const TimeZonesEnum CITY_ZONES[CITY_COUNT] =
        { TIMEZONE_NEW_YORK, TIMEZONE_LONDON, TIMEZONE_SYDNEY, TIMEZONE_TOKYO, TIMEZONE_HONG_KONG, TIMEZONE_NEW_DELHI };

    // Converts chart time to each city's wall clock. An offset only changes at a
    // clock change, so each chart day is measured at both ends and searched in
    // 15-minute steps only when the two differ.
    class CityClockCache
    {
    public:
        Clocks At(SCStudyInterfaceRef sc, Instant ChartTime)
        {
            Clocks Result;
            LocalTime* Targets[CITY_COUNT] =
                { &Result.NewYork, &Result.London, &Result.Sydney, &Result.Tokyo, &Result.HongKong, &Result.India };

            for (int City = 0; City < CITY_COUNT; ++City)
                *Targets[City] = ToLocalTime(ChartTime + OffsetAt(sc, City, ChartTime));

            return Result;
        }

        void Reset()
        {
            for (int City = 0; City < CITY_COUNT; ++City)
                m_Days[City].Start = -1;
        }

    private:
        struct DayOffsets
        {
            Instant Start = -1;
            Instant SwitchAt = 0;
            int Before = 0;
            int After = 0;
        };

        static int Measure(SCStudyInterfaceRef sc, int City, Instant ChartTime)
        {
            const SCDateTime Local = sc.ConvertDateTimeFromChartTimeZone(ToDateTime(ChartTime), CITY_ZONES[City]);
            return static_cast<int>(ToInstant(Local) - ChartTime);
        }

        int OffsetAt(SCStudyInterfaceRef sc, int City, Instant ChartTime)
        {
            const Instant DayStart = ChartTime - ((ChartTime % DAY_SECONDS) + DAY_SECONDS) % DAY_SECONDS;
            DayOffsets& Day = m_Days[City];

            if (Day.Start != DayStart)
            {
                Day.Start = DayStart;
                Day.Before = Measure(sc, City, DayStart);
                Day.After = Measure(sc, City, DayStart + DAY_SECONDS);
                Day.SwitchAt = DayStart + DAY_SECONDS;

                if (Day.Before != Day.After)
                {
                    Instant Low = DayStart;
                    Instant High = DayStart + DAY_SECONDS;
                    while (High - Low > 900)
                    {
                        const Instant Middle = Low + ((High - Low) / 1800) * 900;
                        if (Measure(sc, City, Middle) == Day.Before)
                            Low = Middle;
                        else
                            High = Middle;
                    }
                    Day.SwitchAt = High;
                }
            }

            return ChartTime < Day.SwitchAt ? Day.Before : Day.After;
        }

        DayOffsets m_Days[CITY_COUNT];
    };

    //--------------------------------------------------------------------------
    // Bands: each is a pair of fill-rectangle subgraphs, top then bottom
    //--------------------------------------------------------------------------
    enum Pair
    {
        PAIR_SYDNEY,
        PAIR_TOKYO,
        PAIR_TOKYO_LUNCH,
        PAIR_HONG_KONG,
        PAIR_HONG_KONG_LUNCH,
        PAIR_INDIA,
        PAIR_LONDON,
        PAIR_NEW_YORK_EXTENDED,
        PAIR_NEW_YORK,
        PAIR_STOCKS_WEEKEND,
        PAIR_FX_SYDNEY,
        PAIR_FX_TOKYO,
        PAIR_FX_LONDON,
        PAIR_FX_NEW_YORK,
        PAIR_FX_WEEKEND,
        PAIR_CME_OPEN,
        PAIR_CME_BREAK,
        PAIR_CME_WEEKEND,
        PAIR_COUNT
    };

    struct PairStyle
    {
        const char* Name;
        COLORREF Color;
    };

    const COLORREF COLOR_SYDNEY = RGB(154, 108, 30);
    const COLORREF COLOR_TOKYO = RGB(14, 118, 148);
    const COLORREF COLOR_HONG_KONG = RGB(190, 18, 60);
    const COLORREF COLOR_INDIA = RGB(194, 65, 12);
    const COLORREF COLOR_LONDON = RGB(37, 84, 188);
    const COLORREF COLOR_NEW_YORK = RGB(22, 134, 76);
    const COLORREF COLOR_EXTENDED = RGB(17, 71, 49);
    const COLORREF COLOR_CME = RGB(132, 62, 18);
    const COLORREF COLOR_PAUSE = RGB(68, 80, 98);
    const COLORREF COLOR_WEEKEND = RGB(34, 42, 60);

    const PairStyle PAIR_STYLES[PAIR_COUNT] =
    {
        { "Sydney", COLOR_SYDNEY },
        { "Tokyo", COLOR_TOKYO },
        { "Tokyo Lunch", COLOR_PAUSE },
        { "Hong Kong", COLOR_HONG_KONG },
        { "Hong Kong Lunch", COLOR_PAUSE },
        { "India", COLOR_INDIA },
        { "London", COLOR_LONDON },
        { "New York Pre and Post", COLOR_EXTENDED },
        { "New York", COLOR_NEW_YORK },
        { "Stocks Weekend", COLOR_WEEKEND },
        { "FX Sydney", COLOR_SYDNEY },
        { "FX Tokyo", COLOR_TOKYO },
        { "FX London", COLOR_LONDON },
        { "FX New York", COLOR_NEW_YORK },
        { "FX Weekend", COLOR_WEEKEND },
        { "CME Globex", COLOR_CME },
        { "CME Break", COLOR_PAUSE },
        { "CME Weekend", COLOR_WEEKEND },
    };

    // Label colors, brighter than the bands they name
    const COLORREF LANE_TEXT_COLORS[LANE_COUNT] =
    {
        RGB(234, 179, 8), RGB(34, 211, 238), RGB(251, 113, 133), RGB(251, 146, 60), RGB(96, 165, 250),
        RGB(52, 211, 153), RGB(234, 179, 8), RGB(34, 211, 238), RGB(96, 165, 250), RGB(52, 211, 153),
        RGB(251, 146, 60)
    };
    const COLORREF MUTED_TEXT_COLOR = RGB(160, 174, 192);

    int PairForLane(int LaneIndex, Band Value)
    {
        switch (LaneIndex)
        {
        case LANE_SYDNEY:
            return Value == BAND_OPEN ? PAIR_SYDNEY : -1;
        case LANE_TOKYO:
            return Value == BAND_OPEN ? PAIR_TOKYO : Value == BAND_LUNCH ? PAIR_TOKYO_LUNCH : -1;
        case LANE_HONG_KONG:
            return Value == BAND_OPEN ? PAIR_HONG_KONG : Value == BAND_LUNCH ? PAIR_HONG_KONG_LUNCH : -1;
        case LANE_INDIA:
            return Value == BAND_OPEN ? PAIR_INDIA : -1;
        case LANE_LONDON:
            return Value == BAND_OPEN ? PAIR_LONDON : -1;
        case LANE_NEW_YORK:
            if (Value == BAND_OPEN)
                return PAIR_NEW_YORK;
            return (Value == BAND_PRE_MARKET || Value == BAND_POST_MARKET) ? PAIR_NEW_YORK_EXTENDED : -1;
        case LANE_FX_SYDNEY:
            return Value == BAND_OPEN ? PAIR_FX_SYDNEY : -1;
        case LANE_FX_TOKYO:
            return Value == BAND_OPEN ? PAIR_FX_TOKYO : -1;
        case LANE_FX_LONDON:
            return Value == BAND_OPEN ? PAIR_FX_LONDON : -1;
        case LANE_FX_NEW_YORK:
            return Value == BAND_OPEN ? PAIR_FX_NEW_YORK : -1;
        case LANE_CME:
            if (Value == BAND_OPEN)
                return PAIR_CME_OPEN;
            if (Value == BAND_BREAK)
                return PAIR_CME_BREAK;
            return Value == BAND_WEEKEND ? PAIR_CME_WEEKEND : -1;
        }
        return -1;
    }

    int PairForRow(int RowIndex, Band Value)
    {
        if (RowIndex == ROW_STOCKS)
            return Value == BAND_WEEKEND ? PAIR_STOCKS_WEEKEND : -1;
        if (RowIndex == ROW_FOREX)
            return Value == BAND_WEEKEND ? PAIR_FX_WEEKEND : -1;
        return -1;
    }

    //--------------------------------------------------------------------------
    // Layout: rows from the top are stocks, forex and CME, one lane per market
    //--------------------------------------------------------------------------
    struct Layout
    {
        bool LaneVisible[LANE_COUNT] = {};
        float LaneBottom[LANE_COUNT] = {};
        float LaneTop[LANE_COUNT] = {};
        bool RowVisible[ROW_COUNT] = {};
        float RowBottom[ROW_COUNT] = {};
        float RowTop[ROW_COUNT] = {};
        float ScaleTop = 1.0f;
    };

    Layout BuildLayout(const bool RowEnabled[ROW_COUNT], const Settings& Config)
    {
        const float LANE_HEIGHT = 1.0f;
        const float LANE_GAP = 0.18f;
        const float ROW_GAP = 0.7f;

        Layout Result;
        float Y = 0.3f;

        for (int RowIndex = ROW_COUNT - 1; RowIndex >= 0; --RowIndex)
        {
            bool Any = false;
            for (int LaneIndex = LANE_COUNT - 1; LaneIndex >= 0; --LaneIndex)
            {
                if (RowOfLane(LaneIndex) != RowIndex || !RowEnabled[RowIndex] || !Config.LaneEnabled[LaneIndex])
                    continue;

                if (!Any)
                    Result.RowBottom[RowIndex] = Y;

                Any = true;
                Result.LaneVisible[LaneIndex] = true;
                Result.LaneBottom[LaneIndex] = Y;
                Result.LaneTop[LaneIndex] = Y + LANE_HEIGHT;
                Result.RowTop[RowIndex] = Y + LANE_HEIGHT;
                Y += LANE_HEIGHT + LANE_GAP;
            }

            if (Any)
            {
                Result.RowVisible[RowIndex] = true;
                Y += ROW_GAP - LANE_GAP;
            }
        }

        Result.ScaleTop = Y > 1.0f ? Y - ROW_GAP + 0.5f : 1.0f;
        return Result;
    }

    //--------------------------------------------------------------------------
    // Text
    //--------------------------------------------------------------------------
    SCString Duration(int Seconds)
    {
        char Buffer[32];
        FormatDuration(Seconds, Buffer, sizeof(Buffer));
        return SCString(Buffer);
    }

    const char* BandWord(Band Value)
    {
        switch (Value)
        {
        case BAND_PRE_MARKET:
            return "PRE";
        case BAND_POST_MARKET:
            return "POST";
        case BAND_LUNCH:
            return "LUNCH";
        case BAND_BREAK:
            return "BREAK";
        case BAND_WEEKEND:
            return "WEEKEND";
        default:
            return "";
        }
    }

    // "LDN  1:17:53 left", "TKY  opens in 8:17:53", "NY  pre-market, opens in 2:10:00"
    SCString LaneStatus(int LaneIndex, const LaneOutlook& Lane)
    {
        SCString Text = LaneShortName(LaneIndex);
        Text += "  ";

        if (Lane.Now == BAND_OPEN)
        {
            if (Lane.ChangeIn >= 0)
            {
                Text += Duration(Lane.ChangeIn);
                Text += " left";
            }
            else
                Text += "open";
            return Text;
        }

        switch (Lane.Now)
        {
        case BAND_PRE_MARKET:
            Text += "pre-market, ";
            break;
        case BAND_POST_MARKET:
            Text += "post-market, ";
            break;
        case BAND_LUNCH:
            Text += "lunch, ";
            break;
        case BAND_BREAK:
            Text += "break, ";
            break;
        case BAND_WEEKEND:
            Text += "weekend, ";
            break;
        default:
            break;
        }

        if (Lane.OpenIn >= 0)
        {
            Text += "opens in ";
            Text += Duration(Lane.OpenIn);
        }
        else
            Text += "closed";

        return Text;
    }

    struct ZoneLabel
    {
        TimeZonesEnum Zone;
        const char* Label;
    };

    // Zones the clock can name on its own, checked in January and July
    const ZoneLabel KNOWN_ZONES[] =
    {
        { TIMEZONE_NEW_YORK, "ET" }, { TIMEZONE_CHICAGO, "CT" }, { TIMEZONE_DENVER, "MT" },
        { TIMEZONE_PHOENIX_ARIZONA, "MST" }, { TIMEZONE_LOS_ANGELES, "PT" }, { TIMEZONE_UTC, "UTC" },
        { TIMEZONE_LONDON, "UK" }, { TIMEZONE_BRUSSELS, "CET" }, { TIMEZONE_NEW_DELHI, "IST" },
        { TIMEZONE_HONG_KONG, "HKT" }, { TIMEZONE_TOKYO, "JST" }, { TIMEZONE_SYDNEY, "AET" },
    };

    int DetectChartZone(SCStudyInterfaceRef sc, int Year)
    {
        const int ZoneCount = sizeof(KNOWN_ZONES) / sizeof(KNOWN_ZONES[0]);
        const SCDateTime Winter(static_cast<int>(DaysFromCivil(Year, 1, 15) + 25569), Hm(12, 0));
        const SCDateTime Summer(static_cast<int>(DaysFromCivil(Year, 7, 15) + 25569), Hm(12, 0));

        for (int Index = 0; Index < ZoneCount; ++Index)
        {
            if (sc.ConvertDateTimeFromChartTimeZone(Winter, KNOWN_ZONES[Index].Zone) == Winter
                && sc.ConvertDateTimeFromChartTimeZone(Summer, KNOWN_ZONES[Index].Zone) == Summer)
                return Index;
        }
        return -1;
    }
}

//==============================================================================
// Market Schedule study
//==============================================================================
SCSFExport scsf_MarketSchedule(SCStudyInterfaceRef sc)
{
    //--------------------------------------------------------------------------
    // Inputs
    //--------------------------------------------------------------------------
    SCInputRef Input_ShowStocks = sc.Input[0];
    SCInputRef Input_ShowForex = sc.Input[1];
    SCInputRef Input_ShowCme = sc.Input[2];
    SCInputRef Input_ShowLaneLabels = sc.Input[3];
    SCInputRef Input_ShowBandLabels = sc.Input[4];
    SCInputRef Input_ShowClock = sc.Input[5];
    SCInputRef Input_ClockLabel = sc.Input[6];
    SCInputRef Input_ShowBarCountdown = sc.Input[7];
    SCInputRef Input_ShowWeekends = sc.Input[8];
    SCInputRef Input_ShowExtendedHours = sc.Input[9];
    SCInputRef Input_ShowLunchBreaks = sc.Input[10];

    // Inputs 11-21 switch each lane on or off, in lane order
    const int LANE_INPUT_BASE = 11;

    // Inputs 22-51 hold the hours, an open and a close for each window
    enum HoursInput
    {
        HOURS_SYDNEY,
        HOURS_TOKYO,
        HOURS_TOKYO_LUNCH,
        HOURS_HONG_KONG,
        HOURS_HONG_KONG_LUNCH,
        HOURS_INDIA,
        HOURS_LONDON,
        HOURS_NEW_YORK,
        HOURS_PRE_MARKET,
        HOURS_POST_MARKET,
        HOURS_FX_SYDNEY,
        HOURS_FX_TOKYO,
        HOURS_FX_LONDON,
        HOURS_FX_NEW_YORK,
        HOURS_CME_BREAK,
        HOURS_COUNT
    };
    const int HOURS_INPUT_BASE = 22;

    const Settings Defaults;
    Hours Settings::* const HOURS_FIELDS[HOURS_COUNT] =
    {
        &Settings::Sydney, &Settings::Tokyo, &Settings::TokyoLunch, &Settings::HongKong,
        &Settings::HongKongLunch, &Settings::India, &Settings::London, &Settings::NewYork,
        &Settings::PreMarket, &Settings::PostMarket, &Settings::FxSydney, &Settings::FxTokyo,
        &Settings::FxLondon, &Settings::FxNewYork, &Settings::CmeBreak
    };

    if (sc.SetDefaults)
    {
        sc.GraphName = "Market Schedule";
        sc.StudyDescription =
            "Stock exchange, forex desk and CME Globex hours as bands under the price graph. "
            "Each market follows its own local clock, so the bands stay right through every "
            "clock change in any chart time zone. The region name is a live status line.";

        sc.GraphRegion = 1;
        sc.AutoLoop = 1;
        sc.UpdateAlways = 1;
        sc.DrawZeros = false;
        sc.DisplayStudyInputValues = false;
        sc.ScaleRangeType = SCALE_USERDEFINED;
        sc.ScaleRangeBottom = 0.0f;
        sc.ScaleRangeTop = 15.0f;

        for (int PairIndex = 0; PairIndex < PAIR_COUNT; ++PairIndex)
        {
            SCSubgraphRef Top = sc.Subgraph[PairIndex * 2];
            SCSubgraphRef Bottom = sc.Subgraph[PairIndex * 2 + 1];

            Top.Name = PAIR_STYLES[PairIndex].Name;
            Top.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_TOP;
            Top.PrimaryColor = PAIR_STYLES[PairIndex].Color;
            Top.DrawZeros = false;
            Top.LineLabel = 0;

            Bottom.Name = SCString(PAIR_STYLES[PairIndex].Name) + " Bottom";
            Bottom.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_BOTTOM;
            Bottom.PrimaryColor = PAIR_STYLES[PairIndex].Color;
            Bottom.DrawZeros = false;
            Bottom.LineLabel = 0;
        }

        Input_ShowStocks.Name = "Show Stocks Row";
        Input_ShowStocks.SetYesNo(true);
        Input_ShowForex.Name = "Show Forex Row";
        Input_ShowForex.SetYesNo(true);
        Input_ShowCme.Name = "Show CME Row";
        Input_ShowCme.SetYesNo(true);

        Input_ShowLaneLabels.Name = "Show Lane Labels";
        Input_ShowLaneLabels.SetYesNo(true);
        Input_ShowLaneLabels.SetDescription("Name each lane at the left edge with its countdown.");

        Input_ShowBandLabels.Name = "Show Band Labels";
        Input_ShowBandLabels.SetYesNo(true);
        Input_ShowBandLabels.SetDescription("Write PRE, POST, LUNCH, BREAK and WEEKEND inside bands wide enough to hold them.");

        Input_ShowClock.Name = "Show Clock";
        Input_ShowClock.SetYesNo(true);

        Input_ClockLabel.Name = "Clock Time Zone Label";
        Input_ClockLabel.SetString("Auto");
        Input_ClockLabel.SetDescription("Auto names the chart's time zone when it is a common one. Any other text is shown as is.");

        Input_ShowBarCountdown.Name = "Show Bar Countdown";
        Input_ShowBarCountdown.SetYesNo(true);

        Input_ShowWeekends.Name = "Show Weekends";
        Input_ShowWeekends.SetYesNo(true);

        Input_ShowExtendedHours.Name = "Show US Pre and Post Market";
        Input_ShowExtendedHours.SetYesNo(true);

        Input_ShowLunchBreaks.Name = "Show Tokyo and Hong Kong Lunch";
        Input_ShowLunchBreaks.SetYesNo(true);

        static const char* const LANE_INPUT_NAMES[LANE_COUNT] =
        {
            "Stocks: Sydney (ASX)", "Stocks: Tokyo (TSE)", "Stocks: Hong Kong (HKEX)", "Stocks: India (NSE)",
            "Stocks: London (LSE)", "Stocks: New York (NYSE)", "Forex: Sydney", "Forex: Tokyo",
            "Forex: London", "Forex: New York", "CME: Globex"
        };
        for (int LaneIndex = 0; LaneIndex < LANE_COUNT; ++LaneIndex)
        {
            sc.Input[LANE_INPUT_BASE + LaneIndex].Name = LANE_INPUT_NAMES[LaneIndex];
            sc.Input[LANE_INPUT_BASE + LaneIndex].SetYesNo(true);
        }

        static const char* const HOURS_NAMES[HOURS_COUNT] =
        {
            "Sydney (ASX), Sydney Time", "Tokyo (TSE), Tokyo Time", "Tokyo Lunch, Tokyo Time",
            "Hong Kong (HKEX), Hong Kong Time", "Hong Kong Lunch, Hong Kong Time", "India (NSE), India Time",
            "London (LSE), London Time", "New York (NYSE), New York Time", "US Pre-Market, New York Time",
            "US Post-Market, New York Time", "Forex Sydney, Sydney Time", "Forex Tokyo, Tokyo Time",
            "Forex London, London Time", "Forex New York, New York Time", "CME Break, New York Time"
        };
        for (int HoursIndex = 0; HoursIndex < HOURS_COUNT; ++HoursIndex)
        {
            const Hours& Window = Defaults.*HOURS_FIELDS[HoursIndex];
            SCInputRef Open = sc.Input[HOURS_INPUT_BASE + HoursIndex * 2];
            SCInputRef Close = sc.Input[HOURS_INPUT_BASE + HoursIndex * 2 + 1];

            Open.Name.Format("%s: Start", HOURS_NAMES[HoursIndex]);
            Open.SetTime(Window.Start);
            Close.Name.Format("%s: End", HOURS_NAMES[HoursIndex]);
            Close.SetTime(Window.End);
        }

        return;
    }

    //--------------------------------------------------------------------------
    // Settings and per-chart state
    //--------------------------------------------------------------------------
    Settings Config;
    for (int LaneIndex = 0; LaneIndex < LANE_COUNT; ++LaneIndex)
        Config.LaneEnabled[LaneIndex] = sc.Input[LANE_INPUT_BASE + LaneIndex].GetYesNo() != 0;
    for (int HoursIndex = 0; HoursIndex < HOURS_COUNT; ++HoursIndex)
    {
        Hours& Window = Config.*HOURS_FIELDS[HoursIndex];
        Window.Start = sc.Input[HOURS_INPUT_BASE + HoursIndex * 2].GetTime();
        Window.End = sc.Input[HOURS_INPUT_BASE + HoursIndex * 2 + 1].GetTime();
    }
    Config.ShowExtendedHours = Input_ShowExtendedHours.GetYesNo() != 0;
    Config.ShowLunchBreaks = Input_ShowLunchBreaks.GetYesNo() != 0;
    Config.ShowWeekends = Input_ShowWeekends.GetYesNo() != 0;

    const bool RowEnabled[ROW_COUNT] =
        { Input_ShowStocks.GetYesNo() != 0, Input_ShowForex.GetYesNo() != 0, Input_ShowCme.GetYesNo() != 0 };

    // A lane in a hidden row is not classified at all
    for (int LaneIndex = 0; LaneIndex < LANE_COUNT; ++LaneIndex)
    {
        if (!RowEnabled[RowOfLane(LaneIndex)])
            Config.LaneEnabled[LaneIndex] = false;
    }

    const Layout Lanes = BuildLayout(RowEnabled, Config);

    CityClockCache*& Cache = reinterpret_cast<CityClockCache*&>(sc.GetPersistentPointer(1));
    if (sc.LastCallToFunction)
    {
        delete Cache;
        Cache = nullptr;
        return;
    }
    if (Cache == nullptr)
        Cache = new CityClockCache;

    int& ChartZoneIndex = sc.GetPersistentInt(1);
    int& BandLabelCount = sc.GetPersistentInt(2);

    if (sc.Index == 0)
    {
        Cache->Reset();
        sc.ScaleRangeTop = Lanes.ScaleTop;
        sc.ScaleRangeBottom = 0.0f;
        ChartZoneIndex = DetectChartZone(sc, sc.BaseDateTimeIn[sc.ArraySize - 1].GetYear());
        BandLabelCount = 0;
    }

    auto ClocksAt = [&](Instant ChartTime) { return Cache->At(sc, ChartTime); };

    //--------------------------------------------------------------------------
    // Bar length in seconds for time-based bars, 0 for tick, volume, range and daily bars
    //--------------------------------------------------------------------------
    n_ACSIL::s_BarPeriod BarPeriod;
    sc.GetBarPeriodParameters(BarPeriod);
    const int SecondsPerBar = (BarPeriod.ChartDataType == INTRADAY_DATA
        && BarPeriod.IntradayChartBarPeriodType == IBPT_DAYS_MINS_SECS)
        ? BarPeriod.IntradayChartBarPeriodParameter1 : 0;

    //--------------------------------------------------------------------------
    // Classify the bar and draw its bands
    //--------------------------------------------------------------------------
    SCFloatArrayRef StoredBands = sc.Subgraph[0].Arrays[0];
    (void)StoredBands;

    auto ClassifyIndex = [&](int Index) -> Snapshot
    {
        const Instant BarStart = ToInstant(sc.BaseDateTimeIn[Index]);
        Snapshot State = ClassifyBar(ClocksAt, BarStart, SecondsPerBar, Config);
        const Instant BarEnd = BarStart + SecondsPerBar;

        if (Index + 1 < sc.ArraySize)
            MarkGapAfterBar(ClocksAt, BarEnd, ToInstant(sc.BaseDateTimeIn[Index + 1]), Config, State);
        else if (SecondsPerBar > 0)
            MarkClosureAtLiveBarEnd(ClocksAt, BarEnd, Config, State);

        return State;
    };

    auto DrawBar = [&](int Index, const Snapshot& State)
    {
        for (int SubgraphIndex = 0; SubgraphIndex < PAIR_COUNT * 2; ++SubgraphIndex)
            sc.Subgraph[SubgraphIndex][Index] = 0.0f;

        for (int LaneIndex = 0; LaneIndex < LANE_COUNT; ++LaneIndex)
        {
            sc.Subgraph[LaneIndex / MAX_SUBGRAPH_EXTRA_ARRAYS].Arrays[LaneIndex % MAX_SUBGRAPH_EXTRA_ARRAYS][Index] =
                static_cast<float>(State.Lanes[LaneIndex]);

            const int PairIndex = PairForLane(LaneIndex, State.Lanes[LaneIndex]);
            if (PairIndex < 0 || !Lanes.LaneVisible[LaneIndex])
                continue;

            sc.Subgraph[PairIndex * 2][Index] = Lanes.LaneTop[LaneIndex];
            sc.Subgraph[PairIndex * 2 + 1][Index] = Lanes.LaneBottom[LaneIndex];
        }

        for (int RowIndex = 0; RowIndex < ROW_COUNT; ++RowIndex)
        {
            sc.Subgraph[1].Arrays[RowIndex][Index] = static_cast<float>(State.Rows[RowIndex]);

            const int PairIndex = PairForRow(RowIndex, State.Rows[RowIndex]);
            if (PairIndex < 0 || !Lanes.RowVisible[RowIndex])
                continue;

            sc.Subgraph[PairIndex * 2][Index] = Lanes.RowTop[RowIndex];
            sc.Subgraph[PairIndex * 2 + 1][Index] = Lanes.RowBottom[RowIndex];
        }
    };

    DrawBar(sc.Index, ClassifyIndex(sc.Index));

    // A new bar settles the closure mark on the bar before it
    if (sc.Index > 0 && sc.Index == sc.UpdateStartIndex && !sc.IsFullRecalculation)
        DrawBar(sc.Index - 1, ClassifyIndex(sc.Index - 1));

    if (sc.Index != sc.ArraySize - 1)
        return;

    //--------------------------------------------------------------------------
    // Now: replay time during bar replay, otherwise the system clock converted
    // from UTC, because bar times are in the chart's time zone
    //--------------------------------------------------------------------------
    SCDateTime NowDateTime;
    if (sc.IsReplayRunning())
        NowDateTime = sc.CurrentDateTimeForReplay;
    else
    {
        SCDateTime NowUTC;
        NowUTC.SetFromUNIXTimeInSeconds(time(nullptr));
        NowDateTime = sc.ConvertDateTimeUTCToChartTimeZone(NowUTC);
    }
    const Instant Now = ToInstant(NowDateTime);

    CityClockCache LookAheadCache;
    auto LookAheadClocks = [&](Instant ChartTime) { return LookAheadCache.At(sc, ChartTime); };
    const Outlook Ahead = LookAhead(LookAheadClocks, Now, Config);

    //--------------------------------------------------------------------------
    // Status line in the region name
    //--------------------------------------------------------------------------
    SCString Header = "Market Schedule";
    if (sc.IsReplayRunning())
        Header += " [REPLAY]";

    if (Input_ShowClock.GetYesNo())
    {
        const int Seconds = NowDateTime.GetTimeInSeconds();
        const int Hour = Seconds / 3600;
        const int Minute = (Seconds % 3600) / 60;
        const int Second = Seconds % 60;
        const int Hour12 = Hour % 12 == 0 ? 12 : Hour % 12;

        SCString Label = Input_ClockLabel.GetString();
        if (Label.CompareNoCase("Auto") == 0)
            Label = ChartZoneIndex >= 0 ? KNOWN_ZONES[ChartZoneIndex].Label : "";

        SCString Clock;
        Clock.Format(" | %02d:%02d:%02d%s%s (%d:%02d:%02d %s)", Hour, Minute, Second,
            Label.GetLength() > 0 ? " " : "", Label.GetChars(), Hour12, Minute, Second, Hour < 12 ? "AM" : "PM");
        Header += Clock;
    }

    if (RowEnabled[ROW_STOCKS])
    {
        SCString Open;
        int NextLane = -1;
        for (int LaneIndex = LANE_SYDNEY; LaneIndex <= LANE_NEW_YORK; ++LaneIndex)
        {
            const LaneOutlook& Lane = Ahead.Lanes[LaneIndex];
            if (!Config.LaneEnabled[LaneIndex])
                continue;

            if (Lane.Now == BAND_OPEN)
            {
                Open += Open.GetLength() > 0 ? ", " : "";
                Open += LaneShortName(LaneIndex);
                if (Lane.ChangeIn >= 0)
                {
                    Open += " ";
                    Open += Duration(Lane.ChangeIn);
                }
            }
            else if (Lane.OpenIn > 0 && (NextLane < 0 || Lane.OpenIn < Ahead.Lanes[NextLane].OpenIn))
                NextLane = LaneIndex;
        }

        Header += " | Open: ";
        Header += Open.GetLength() > 0 ? Open : SCString("none");
        if (NextLane >= 0)
        {
            Header += " | Next: ";
            Header += LaneShortName(NextLane);
            Header += " in ";
            Header += Duration(Ahead.Lanes[NextLane].OpenIn);
        }
    }

    if (RowEnabled[ROW_FOREX])
    {
        SCString Desks;
        for (int LaneIndex = LANE_FX_SYDNEY; LaneIndex <= LANE_FX_NEW_YORK; ++LaneIndex)
        {
            if (Config.LaneEnabled[LaneIndex] && Ahead.Lanes[LaneIndex].Now == BAND_OPEN)
            {
                Desks += Desks.GetLength() > 0 ? "+" : "";
                Desks += LaneShortName(LaneIndex);
            }
        }
        Header += " | FX: ";
        Header += Desks.GetLength() > 0 ? Desks : SCString("closed");
    }

    if (RowEnabled[ROW_CME] && Config.LaneEnabled[LANE_CME])
    {
        Header += " | CME: ";
        const LaneOutlook& Cme = Ahead.Lanes[LANE_CME];
        if (Cme.Now == BAND_OPEN)
        {
            Header += "open";
            if (Cme.ChangeIn >= 0)
            {
                Header += Cme.Next == BAND_BREAK ? ", break in " : ", closes in ";
                Header += Duration(Cme.ChangeIn);
            }
        }
        else
        {
            Header += Cme.Now == BAND_BREAK ? "break" : "closed";
            if (Cme.OpenIn > 0)
            {
                Header += ", opens in ";
                Header += Duration(Cme.OpenIn);
            }
        }
    }

    if (Input_ShowBarCountdown.GetYesNo() && SecondsPerBar > 0)
    {
        int Remaining = static_cast<int>(ToInstant(sc.BaseDateTimeIn[sc.ArraySize - 1]) + SecondsPerBar - Now);
        if (Remaining < 0)
            Remaining = 0;
        if (Remaining > SecondsPerBar)
            Remaining = SecondsPerBar;

        Header += " | Bar: ";
        Header += Duration(Remaining);
    }

    sc.GraphName = Header;

    //--------------------------------------------------------------------------
    // Labels. Line numbers are unique to this study instance.
    //--------------------------------------------------------------------------
    const int LabelBase = 49000000 + (sc.StudyGraphInstanceID % 100) * 10000;
    const int LaneLabelBase = LabelBase;
    const int BandLabelBase = LabelBase + 100;
    const int MAX_BAND_LABELS = 9000;

    auto PlaceText = [&](int LineNumber, int BarIndex, float Value, const SCString& Text, COLORREF Color,
        int FontSize, bool Bold, int Alignment)
    {
        s_UseTool Tool;
        Tool.Clear();
        Tool.ChartNumber = sc.ChartNumber;
        Tool.DrawingType = DRAWING_TEXT;
        Tool.Region = sc.GraphRegion;
        Tool.AddMethod = UTAM_ADD_OR_ADJUST;
        Tool.LineNumber = LineNumber;
        Tool.BeginIndex = BarIndex;
        Tool.BeginValue = Value;
        Tool.Text = Text;
        Tool.Color = Color;
        Tool.FontSize = FontSize;
        Tool.FontBold = Bold ? 1 : 0;
        Tool.TextAlignment = Alignment;
        sc.UseTool(Tool);
    };

    const int FirstVisible = sc.IndexOfFirstVisibleBar;
    const int LastVisible = sc.IndexOfLastVisibleBar < sc.ArraySize ? sc.IndexOfLastVisibleBar : sc.ArraySize - 1;

    for (int LaneIndex = 0; LaneIndex < LANE_COUNT; ++LaneIndex)
    {
        if (!Input_ShowLaneLabels.GetYesNo() || !Lanes.LaneVisible[LaneIndex])
        {
            sc.DeleteACSChartDrawing(sc.ChartNumber, TOOL_DELETE_CHARTDRAWING, LaneLabelBase + LaneIndex);
            continue;
        }

        const LaneOutlook& Lane = Ahead.Lanes[LaneIndex];
        PlaceText(LaneLabelBase + LaneIndex, FirstVisible,
            (Lanes.LaneTop[LaneIndex] + Lanes.LaneBottom[LaneIndex]) / 2.0f, LaneStatus(LaneIndex, Lane),
            Lane.Now == BAND_OPEN ? LANE_TEXT_COLORS[LaneIndex] : MUTED_TEXT_COLOR, 8, true, DT_LEFT | DT_VCENTER);
    }

    // Band labels name the quieter states inside the bands wide enough to hold
    // them. Labels near the left edge would sit under the lane labels.
    int Placed = 0;
    if (Input_ShowBandLabels.GetYesNo() && LastVisible > FirstVisible)
    {
        const int Spacing = sc.ChartBarSpacing > 0 ? sc.ChartBarSpacing : 1;
        const int Reserved = Input_ShowLaneLabels.GetYesNo() ? 190 / Spacing + 1 : 0;
        const int From = FirstVisible + Reserved;

        auto StoredBand = [&](int Unit, int Index) -> Band
        {
            if (Unit < LANE_COUNT)
                return static_cast<Band>(static_cast<int>(
                    sc.Subgraph[Unit / MAX_SUBGRAPH_EXTRA_ARRAYS].Arrays[Unit % MAX_SUBGRAPH_EXTRA_ARRAYS][Index]));
            return static_cast<Band>(static_cast<int>(sc.Subgraph[1].Arrays[Unit - LANE_COUNT][Index]));
        };

        // Units are the lanes, then the stocks and forex rows
        for (int Unit = 0; Unit < LANE_COUNT + 2 && Placed < MAX_BAND_LABELS; ++Unit)
        {
            const bool IsLane = Unit < LANE_COUNT;
            if (IsLane ? !Lanes.LaneVisible[Unit] : !Lanes.RowVisible[Unit - LANE_COUNT])
                continue;

            const float Middle = IsLane ? (Lanes.LaneTop[Unit] + Lanes.LaneBottom[Unit]) / 2.0f
                : (Lanes.RowTop[Unit - LANE_COUNT] + Lanes.RowBottom[Unit - LANE_COUNT]) / 2.0f;

            int Start = From;
            while (Start <= LastVisible && Placed < MAX_BAND_LABELS)
            {
                const Band Value = StoredBand(Unit, Start);
                int End = Start;
                while (End + 1 <= LastVisible && StoredBand(Unit, End + 1) == Value)
                    ++End;

                const char* Word = BandWord(Value);
                const int Width = (End - Start + 1) * Spacing;
                if (Word[0] != '\0' && Width >= static_cast<int>(strlen(Word)) * 7 + 10)
                {
                    PlaceText(BandLabelBase + Placed, (Start + End) / 2, Middle, Word, MUTED_TEXT_COLOR, 7, false,
                        DT_CENTER | DT_VCENTER);
                    ++Placed;
                }

                Start = End + 1;
            }
        }
    }

    for (int Stale = Placed; Stale < BandLabelCount; ++Stale)
        sc.DeleteACSChartDrawing(sc.ChartNumber, TOOL_DELETE_CHARTDRAWING, BandLabelBase + Stale);
    BandLabelCount = Placed;
}

#endif
