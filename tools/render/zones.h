// Rule-based time zones for the tools. Inside Sierra Chart the study asks
// Sierra Chart for these conversions instead.
#pragma once

#include "../../CS-Market-Schedule.cpp"

namespace Zones
{
    using MarketSchedule::DAY_SECONDS;
    using MarketSchedule::DaysFromCivil;
    using MarketSchedule::Instant;
    using MarketSchedule::ToLocalTime;

    // Day number of the Nth Sunday of a month, or the last one when N is 0
    inline long long SundayOf(int Year, int Month, int N)
    {
        if (N == 0)
        {
            const int NextMonth = Month == 12 ? 1 : Month + 1;
            const int NextYear = Month == 12 ? Year + 1 : Year;
            long long Day = DaysFromCivil(NextYear, NextMonth, 1) - 1;
            while (ToLocalTime(Day * DAY_SECONDS).Weekday != 0)
                --Day;
            return Day;
        }

        long long Day = DaysFromCivil(Year, Month, 1);
        while (ToLocalTime(Day * DAY_SECONDS).Weekday != 0)
            ++Day;
        return Day + (N - 1) * 7;
    }

    inline int YearOf(Instant Utc)
    {
        return ToLocalTime(Utc).Year;
    }

    // UTC offsets in seconds
    inline int NewYork(Instant Utc)
    {
        const int Year = YearOf(Utc);
        const Instant Start = SundayOf(Year, 3, 2) * DAY_SECONDS + 7 * 3600;  // 02:00 EST
        const Instant End = SundayOf(Year, 11, 1) * DAY_SECONDS + 6 * 3600;   // 02:00 EDT
        return (Utc >= Start && Utc < End) ? -4 * 3600 : -5 * 3600;
    }

    inline int London(Instant Utc)
    {
        const int Year = YearOf(Utc);
        const Instant Start = SundayOf(Year, 3, 0) * DAY_SECONDS + 3600;  // 01:00 UTC
        const Instant End = SundayOf(Year, 10, 0) * DAY_SECONDS + 3600;
        return (Utc >= Start && Utc < End) ? 3600 : 0;
    }

    inline int Sydney(Instant Utc)
    {
        const int Year = YearOf(Utc);
        const Instant End = SundayOf(Year, 4, 1) * DAY_SECONDS - 8 * 3600;    // 03:00 AEDT
        const Instant Start = SundayOf(Year, 10, 1) * DAY_SECONDS - 8 * 3600; // 02:00 AEST
        return (Utc < End || Utc >= Start) ? 11 * 3600 : 10 * 3600;
    }

    // Chart time is New York time, as on a US futures chart
    inline Instant UtcFromChart(Instant Chart)
    {
        const Instant Standard = Chart + 5 * 3600;
        return NewYork(Standard - 3600) == -4 * 3600 ? Chart + 4 * 3600 : Standard;
    }

    inline Instant ChartFromUtc(Instant Utc)
    {
        return Utc + NewYork(Utc);
    }

    struct ChartClocks
    {
        MarketSchedule::Clocks operator()(Instant Chart) const
        {
            const Instant Utc = UtcFromChart(Chart);
            MarketSchedule::Clocks Result;
            Result.NewYork = ToLocalTime(Utc + NewYork(Utc));
            Result.London = ToLocalTime(Utc + London(Utc));
            Result.Sydney = ToLocalTime(Utc + Sydney(Utc));
            Result.Tokyo = ToLocalTime(Utc + 9 * 3600);
            Result.HongKong = ToLocalTime(Utc + 8 * 3600);
            Result.India = ToLocalTime(Utc + 5 * 3600 + 1800);
            return Result;
        }
    };

    // Chart time for a New York wall clock
    inline Instant At(int Year, int Month, int Day, int Hour, int Minute)
    {
        return DaysFromCivil(Year, Month, Day) * DAY_SECONDS + Hour * 3600 + Minute * 60;
    }
}
