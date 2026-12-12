// CS-Market-Sessions.cpp
// Sierra Chart Market Sessions
//
// A tray under the price graph with three rows:
// - Stocks: Sydney, Tokyo, Hong Kong, India, London and New York exchange hours,
//   US pre and post market, and the Tokyo and Hong Kong lunch breaks
// - Forex: the Sydney, Tokyo, London and New York interbank desks
// - CME: Globex trading, the daily maintenance break and the weekend
//
// Every market keeps its own local hours, so the bands follow each city's clock
// changes whatever time zone the chart uses. Weekends, exchange holidays, early
// closes and CME holiday hours are marked. The region name is a live status line
// with countdowns, and each lane is labeled with its own. Optional extras box each
// exchange's session range on the price graph and alert as markets open.

#include "sierrachart.h"

SCDLLName("Sierra Chart Market Sessions")

//==============================================================================
// Session core
//
// Plain C++ with no Sierra Chart types, so the render harness and tests in
// tools/render can compile the same rules the study runs.
//==============================================================================
namespace MarketSessions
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
    // Exchange holidays
    //
    // Each function takes a local date and returns 0 on a normal day. Codes
    // below EARLY_CLOSE are full closures, codes from it up are early closes.
    // Fixed and rule-based holidays are computed for any year. The lunar
    // holidays in Hong Kong and India are listed for 2026 and 2027 only.
    //--------------------------------------------------------------------------
    const int EARLY_CLOSE = 20;

    struct EasterDates
    {
        int GoodFriday;    // month * 100 + day
        int EasterMonday;
    };

    // Anonymous Gregorian algorithm
    inline EasterDates GetEasterDates(int Year)
    {
        const int A = Year % 19;
        const int B = Year / 100;
        const int C = Year % 100;
        const int D = B / 4;
        const int E = B % 4;
        const int F = (B + 8) / 25;
        const int G = (B - F + 1) / 3;
        const int H = (19 * A + B - D - G + 15) % 30;
        const int I = C / 4;
        const int K = C % 4;
        const int L = (32 + 2 * E + 2 * I - H - K) % 7;
        const int M = (A + 11 * H + 22 * L) / 451;
        const int Month = (H + L - 7 * M + 114) / 31;
        const int Day = (H + L - 7 * M + 114) % 31 + 1;

        const long long Sunday = DaysFromCivil(Year, Month, Day);
        const LocalTime Friday = ToLocalTime((Sunday - 2) * DAY_SECONDS);
        const LocalTime Monday = ToLocalTime((Sunday + 1) * DAY_SECONDS);
        return { Friday.Month * 100 + Friday.Day, Monday.Month * 100 + Monday.Day };
    }

    // New York Stock Exchange and CME
    enum UsHoliday
    {
        US_NEW_YEAR = 1, US_MLK_DAY, US_PRESIDENTS_DAY, US_GOOD_FRIDAY, US_MEMORIAL_DAY, US_JUNETEENTH,
        US_INDEPENDENCE_DAY, US_LABOR_DAY, US_THANKSGIVING, US_CHRISTMAS,
        US_JULY_3 = EARLY_CLOSE, US_BLACK_FRIDAY, US_CHRISTMAS_EVE
    };

    inline int UsHolidayCode(const LocalTime& T)
    {
        const int M = T.Month, D = T.Day, W = T.Weekday;
        if (W == 0 || W == 6)
            return 0;

        switch (M)
        {
        case 1:
            if (D == 1 || (D == 2 && W == 1))
                return US_NEW_YEAR;
            return (W == 1 && D >= 15 && D <= 21) ? US_MLK_DAY : 0;
        case 2:
            return (W == 1 && D >= 15 && D <= 21) ? US_PRESIDENTS_DAY : 0;
        case 3:
        case 4:
            return M * 100 + D == GetEasterDates(T.Year).GoodFriday ? US_GOOD_FRIDAY : 0;
        case 5:
            return (W == 1 && D >= 25) ? US_MEMORIAL_DAY : 0;
        case 6:
            return (T.Year >= 2022 && (D == 19 || (D == 18 && W == 5) || (D == 20 && W == 1))) ? US_JUNETEENTH : 0;
        case 7:
            if (D == 4 || (D == 3 && W == 5) || (D == 5 && W == 1))
                return US_INDEPENDENCE_DAY;
            return (D == 3 && W <= 4) ? US_JULY_3 : 0;
        case 9:
            return (W == 1 && D <= 7) ? US_LABOR_DAY : 0;
        case 11:
            if (W == 4 && D >= 22 && D <= 28)
                return US_THANKSGIVING;
            return (W == 5 && D >= 23 && D <= 29) ? US_BLACK_FRIDAY : 0;
        case 12:
            if (D == 25 || (D == 24 && W == 5) || (D == 26 && W == 1))
                return US_CHRISTMAS;
            return (D == 24 && W <= 4) ? US_CHRISTMAS_EVE : 0;
        }
        return 0;
    }

    // CME closes for the whole day only on these. On other US holidays Globex
    // trades until 13:00 New York time.
    inline bool IsFullCmeHoliday(int Code)
    {
        return Code == US_NEW_YEAR || Code == US_GOOD_FRIDAY || Code == US_CHRISTMAS;
    }

    // London Stock Exchange, England and Wales bank holidays
    enum UkHoliday
    {
        UK_NEW_YEAR = 1, UK_GOOD_FRIDAY, UK_EASTER_MONDAY, UK_EARLY_MAY, UK_SPRING, UK_SUMMER, UK_CHRISTMAS,
        UK_BOXING_DAY, UK_CHRISTMAS_EVE = EARLY_CLOSE, UK_NEW_YEARS_EVE
    };

    inline int UkHolidayCode(const LocalTime& T)
    {
        const int M = T.Month, D = T.Day, W = T.Weekday;
        if (W == 0 || W == 6)
            return 0;

        switch (M)
        {
        case 1:
            return (D == 1 || (W == 1 && (D == 2 || D == 3))) ? UK_NEW_YEAR : 0;
        case 3:
        case 4:
        {
            const EasterDates Easter = GetEasterDates(T.Year);
            if (M * 100 + D == Easter.GoodFriday)
                return UK_GOOD_FRIDAY;
            return M * 100 + D == Easter.EasterMonday ? UK_EASTER_MONDAY : 0;
        }
        case 5:
            if (W == 1 && D <= 7)
                return UK_EARLY_MAY;
            return (W == 1 && D >= 25) ? UK_SPRING : 0;
        case 8:
            return (W == 1 && D >= 25) ? UK_SUMMER : 0;
        case 12:
            if (D == 25 || (D == 27 && (W == 1 || W == 2)))
                return UK_CHRISTMAS;
            if (D == 26 || (D == 28 && (W == 1 || W == 2)))
                return UK_BOXING_DAY;
            if (D == 24)
                return UK_CHRISTMAS_EVE;
            return D == 31 ? UK_NEW_YEARS_EVE : 0;
        }
        return 0;
    }

    // Australian Securities Exchange
    enum AuHoliday
    {
        AU_NEW_YEAR = 1, AU_AUSTRALIA_DAY, AU_GOOD_FRIDAY, AU_EASTER_MONDAY, AU_ANZAC_DAY, AU_KINGS_BIRTHDAY,
        AU_CHRISTMAS, AU_BOXING_DAY, AU_CHRISTMAS_EVE = EARLY_CLOSE, AU_NEW_YEARS_EVE
    };

    inline int AuHolidayCode(const LocalTime& T)
    {
        const int M = T.Month, D = T.Day, W = T.Weekday;
        if (W == 0 || W == 6)
            return 0;

        switch (M)
        {
        case 1:
            if (D == 1 || (W == 1 && (D == 2 || D == 3)))
                return AU_NEW_YEAR;
            return (D == 26 || (W == 1 && (D == 27 || D == 28))) ? AU_AUSTRALIA_DAY : 0;
        case 3:
        case 4:
        {
            const EasterDates Easter = GetEasterDates(T.Year);
            if (M * 100 + D == Easter.GoodFriday)
                return AU_GOOD_FRIDAY;
            if (M * 100 + D == Easter.EasterMonday)
                return AU_EASTER_MONDAY;
            return (M == 4 && D == 25) ? AU_ANZAC_DAY : 0;
        }
        case 6:
            return (W == 1 && D >= 8 && D <= 14) ? AU_KINGS_BIRTHDAY : 0;
        case 12:
            if (D == 25 || (D == 27 && (W == 1 || W == 2)))
                return AU_CHRISTMAS;
            if (D == 26 || (D == 28 && (W == 1 || W == 2)))
                return AU_BOXING_DAY;
            if (D == 24)
                return AU_CHRISTMAS_EVE;
            return D == 31 ? AU_NEW_YEARS_EVE : 0;
        }
        return 0;
    }

    // Tokyo Stock Exchange
    enum JpHoliday
    {
        JP_NEW_YEAR = 1, JP_COMING_OF_AGE, JP_FOUNDATION_DAY, JP_EMPERORS_BIRTHDAY, JP_VERNAL_EQUINOX, JP_SHOWA_DAY,
        JP_GOLDEN_WEEK, JP_MARINE_DAY, JP_MOUNTAIN_DAY, JP_RESPECT_FOR_AGED, JP_AUTUMNAL_EQUINOX, JP_SPORTS_DAY,
        JP_CULTURE_DAY, JP_LABOR_THANKSGIVING, JP_CITIZENS_HOLIDAY
    };

    inline int JpHolidayCode(const LocalTime& T)
    {
        const int Y = T.Year, M = T.Month, D = T.Day, W = T.Weekday;
        if (W == 0 || W == 6)
            return 0;

        switch (M)
        {
        case 1:
            if (D <= 3)
                return JP_NEW_YEAR;
            return (W == 1 && D >= 8 && D <= 14) ? JP_COMING_OF_AGE : 0;
        case 2:
            if (D == 11 || (D == 12 && W == 1))
                return JP_FOUNDATION_DAY;
            return (Y >= 2020 && (D == 23 || (D == 24 && W == 1))) ? JP_EMPERORS_BIRTHDAY : 0;
        case 3:
        {
            const int Equinox = static_cast<int>(floor(20.8431 + 0.242194 * (Y - 1980))) - (Y - 1980) / 4;
            return (D == Equinox || (D == Equinox + 1 && W == 1)) ? JP_VERNAL_EQUINOX : 0;
        }
        case 4:
            return (D == 29 || (D == 30 && W == 1)) ? JP_SHOWA_DAY : 0;
        case 5:
            return (D >= 3 && D <= 5) || (D == 6 && W <= 3) ? JP_GOLDEN_WEEK : 0;
        case 7:
            return (W == 1 && D >= 15 && D <= 21) ? JP_MARINE_DAY : 0;
        case 8:
            return (D == 11 || (D == 12 && W == 1)) ? JP_MOUNTAIN_DAY : 0;
        case 9:
        {
            if (W == 1 && D >= 15 && D <= 21)
                return JP_RESPECT_FOR_AGED;
            const int Equinox = static_cast<int>(floor(23.2488 + 0.242194 * (Y - 1980))) - (Y - 1980) / 4;
            if (D == Equinox || (D == Equinox + 1 && W == 1))
                return JP_AUTUMNAL_EQUINOX;
            // A Tuesday between Respect for the Aged Day and the equinox
            return (W == 2 && D == Equinox - 1 && D - 1 >= 15 && D - 1 <= 21) ? JP_CITIZENS_HOLIDAY : 0;
        }
        case 10:
            return (W == 1 && D >= 8 && D <= 14) ? JP_SPORTS_DAY : 0;
        case 11:
            if (D == 3 || (D == 4 && W == 1))
                return JP_CULTURE_DAY;
            return (D == 23 || (D == 24 && W == 1)) ? JP_LABOR_THANKSGIVING : 0;
        case 12:
            return D == 31 ? JP_NEW_YEAR : 0;
        }
        return 0;
    }

    // Hong Kong Exchanges. Half days close at 12:00 with no afternoon session.
    enum HkHoliday
    {
        HK_NEW_YEAR = 1, HK_GOOD_FRIDAY, HK_EASTER_MONDAY, HK_LABOUR_DAY, HK_HKSAR_DAY, HK_NATIONAL_DAY,
        HK_CHRISTMAS, HK_BOXING_DAY, HK_LUNAR_NEW_YEAR, HK_CHING_MING, HK_BUDDHAS_BIRTHDAY, HK_TUEN_NG,
        HK_MID_AUTUMN, HK_CHUNG_YEUNG,
        HK_LUNAR_NEW_YEARS_EVE = EARLY_CLOSE, HK_CHRISTMAS_EVE, HK_NEW_YEARS_EVE
    };

    // Both exchanges have explicit tables for these two years only.
    constexpr int FIRST_TABLE_YEAR = 2026;
    constexpr int LAST_TABLE_YEAR = 2027;

    inline bool HasHolidayTable(int Year)
    {
        return Year == FIRST_TABLE_YEAR || Year == LAST_TABLE_YEAR;
    }

    inline int HkHolidayCode(const LocalTime& T)
    {
        const int M = T.Month, D = T.Day, W = T.Weekday, MD = M * 100 + D;
        if (W == 0 || W == 6)
            return 0;

        if (T.Year == FIRST_TABLE_YEAR)
        {
            switch (MD)
            {
            case 101: return HK_NEW_YEAR;
            case 216: return HK_LUNAR_NEW_YEARS_EVE;
            case 217: case 218: case 219: return HK_LUNAR_NEW_YEAR;
            case 403: return HK_GOOD_FRIDAY;
            case 406: return HK_CHING_MING;
            case 407: return HK_EASTER_MONDAY;
            case 501: return HK_LABOUR_DAY;
            case 525: return HK_BUDDHAS_BIRTHDAY;
            case 619: return HK_TUEN_NG;
            case 701: return HK_HKSAR_DAY;
            case 1001: return HK_NATIONAL_DAY;
            case 1019: return HK_CHUNG_YEUNG;
            case 1224: return HK_CHRISTMAS_EVE;
            case 1225: return HK_CHRISTMAS;
            case 1231: return HK_NEW_YEARS_EVE;
            }
            return 0;
        }

        if (T.Year == LAST_TABLE_YEAR)
        {
            switch (MD)
            {
            case 101: return HK_NEW_YEAR;
            case 205: return HK_LUNAR_NEW_YEARS_EVE;
            case 208: case 209: return HK_LUNAR_NEW_YEAR;
            case 326: return HK_GOOD_FRIDAY;
            case 329: return HK_EASTER_MONDAY;
            case 405: return HK_CHING_MING;
            case 513: return HK_BUDDHAS_BIRTHDAY;
            case 609: return HK_TUEN_NG;
            case 701: return HK_HKSAR_DAY;
            case 916: return HK_MID_AUTUMN;
            case 1001: return HK_NATIONAL_DAY;
            case 1008: return HK_CHUNG_YEUNG;
            case 1224: return HK_CHRISTMAS_EVE;
            case 1227: return HK_CHRISTMAS;
            case 1231: return HK_NEW_YEARS_EVE;
            }
            return 0;
        }

        // Fixed holidays for other years
        if (M == 1 && (D == 1 || (D == 2 && W == 1)))
            return HK_NEW_YEAR;
        if (M == 3 || M == 4)
        {
            const EasterDates Easter = GetEasterDates(T.Year);
            if (MD == Easter.GoodFriday)
                return HK_GOOD_FRIDAY;
            return MD == Easter.EasterMonday ? HK_EASTER_MONDAY : 0;
        }
        if (M == 5 && (D == 1 || (D == 2 && W == 1)))
            return HK_LABOUR_DAY;
        if (M == 7 && (D == 1 || (D == 2 && W == 1)))
            return HK_HKSAR_DAY;
        if (M == 10 && (D == 1 || (D == 2 && W == 1)))
            return HK_NATIONAL_DAY;
        if (M == 12)
        {
            if (D == 25 || (D == 27 && (W == 1 || W == 2)))
                return HK_CHRISTMAS;
            // A Boxing Day on Saturday has no substitute in Hong Kong
            if (D == 26)
                return HK_BOXING_DAY;
            if (D == 24)
                return HK_CHRISTMAS_EVE;
            if (D == 31)
                return HK_NEW_YEARS_EVE;
        }
        return 0;
    }

    // National Stock Exchange of India
    enum InHoliday
    {
        IN_REPUBLIC_DAY = 1, IN_GOOD_FRIDAY, IN_MAHARASHTRA_DAY, IN_INDEPENDENCE_DAY, IN_GANDHI_JAYANTI,
        IN_CHRISTMAS, IN_HOLI, IN_RAM_NAVAMI, IN_MAHAVIR_JAYANTI, IN_AMBEDKAR_JAYANTI, IN_BAKRI_ID,
        IN_MUHARRAM, IN_GANESH_CHATURTHI, IN_DUSSEHRA, IN_DIWALI, IN_GURU_NANAK_JAYANTI, IN_ID_UL_FITR
    };

    inline int InHolidayCode(const LocalTime& T)
    {
        const int M = T.Month, D = T.Day, W = T.Weekday, MD = M * 100 + D;
        if (W == 0 || W == 6)
            return 0;

        if (T.Year == FIRST_TABLE_YEAR)
        {
            switch (MD)
            {
            case 126: return IN_REPUBLIC_DAY;
            case 303: return IN_HOLI;
            case 326: return IN_RAM_NAVAMI;
            case 331: return IN_MAHAVIR_JAYANTI;
            case 403: return IN_GOOD_FRIDAY;
            case 414: return IN_AMBEDKAR_JAYANTI;
            case 501: return IN_MAHARASHTRA_DAY;
            case 528: return IN_BAKRI_ID;
            case 626: return IN_MUHARRAM;
            case 914: return IN_GANESH_CHATURTHI;
            case 1002: return IN_GANDHI_JAYANTI;
            case 1020: return IN_DUSSEHRA;
            case 1110: return IN_DIWALI;
            case 1124: return IN_GURU_NANAK_JAYANTI;
            case 1225: return IN_CHRISTMAS;
            }
            return 0;
        }

        if (T.Year == LAST_TABLE_YEAR)
        {
            switch (MD)
            {
            case 126: return IN_REPUBLIC_DAY;
            case 310: return IN_ID_UL_FITR;
            case 323: return IN_HOLI;
            case 326: return IN_GOOD_FRIDAY;
            case 414: return IN_AMBEDKAR_JAYANTI;
            case 415: return IN_RAM_NAVAMI;
            case 419: return IN_MAHAVIR_JAYANTI;
            case 517: return IN_BAKRI_ID;
            case 615: return IN_MUHARRAM;
            case 1029: case 1101: return IN_DIWALI;
            }
            return 0;
        }

        // Fixed holidays for other years
        if (MD == 126)
            return IN_REPUBLIC_DAY;
        if (M == 3 || M == 4)
        {
            if (MD == GetEasterDates(T.Year).GoodFriday)
                return IN_GOOD_FRIDAY;
            return MD == 414 ? IN_AMBEDKAR_JAYANTI : 0;
        }
        if (MD == 501)
            return IN_MAHARASHTRA_DAY;
        if (MD == 815)
            return IN_INDEPENDENCE_DAY;
        if (MD == 1002)
            return IN_GANDHI_JAYANTI;
        return MD == 1225 ? IN_CHRISTMAS : 0;
    }

    inline const char* UsHolidayName(int Code)
    {
        switch (Code)
        {
        case US_NEW_YEAR: return "New Year's Day";
        case US_MLK_DAY: return "MLK Day";
        case US_PRESIDENTS_DAY: return "Presidents' Day";
        case US_GOOD_FRIDAY: return "Good Friday";
        case US_MEMORIAL_DAY: return "Memorial Day";
        case US_JUNETEENTH: return "Juneteenth";
        case US_INDEPENDENCE_DAY: return "Independence Day";
        case US_LABOR_DAY: return "Labor Day";
        case US_THANKSGIVING: return "Thanksgiving";
        case US_CHRISTMAS: return "Christmas";
        case US_JULY_3: return "July 3, early close";
        case US_BLACK_FRIDAY: return "Black Friday, early close";
        case US_CHRISTMAS_EVE: return "Christmas Eve, early close";
        }
        return "Holiday";
    }

    inline const char* UkHolidayName(int Code)
    {
        switch (Code)
        {
        case UK_NEW_YEAR: return "New Year's Day";
        case UK_GOOD_FRIDAY: return "Good Friday";
        case UK_EASTER_MONDAY: return "Easter Monday";
        case UK_EARLY_MAY: return "Early May Bank Holiday";
        case UK_SPRING: return "Spring Bank Holiday";
        case UK_SUMMER: return "Summer Bank Holiday";
        case UK_CHRISTMAS: return "Christmas";
        case UK_BOXING_DAY: return "Boxing Day";
        case UK_CHRISTMAS_EVE: return "Christmas Eve, early close";
        case UK_NEW_YEARS_EVE: return "New Year's Eve, early close";
        }
        return "Bank Holiday";
    }

    inline const char* AuHolidayName(int Code)
    {
        switch (Code)
        {
        case AU_NEW_YEAR: return "New Year's Day";
        case AU_AUSTRALIA_DAY: return "Australia Day";
        case AU_GOOD_FRIDAY: return "Good Friday";
        case AU_EASTER_MONDAY: return "Easter Monday";
        case AU_ANZAC_DAY: return "Anzac Day";
        case AU_KINGS_BIRTHDAY: return "King's Birthday";
        case AU_CHRISTMAS: return "Christmas";
        case AU_BOXING_DAY: return "Boxing Day";
        case AU_CHRISTMAS_EVE: return "Christmas Eve, early close";
        case AU_NEW_YEARS_EVE: return "New Year's Eve, early close";
        }
        return "Holiday";
    }

    inline const char* JpHolidayName(int Code)
    {
        switch (Code)
        {
        case JP_NEW_YEAR: return "New Year";
        case JP_COMING_OF_AGE: return "Coming of Age Day";
        case JP_FOUNDATION_DAY: return "Foundation Day";
        case JP_EMPERORS_BIRTHDAY: return "Emperor's Birthday";
        case JP_VERNAL_EQUINOX: return "Vernal Equinox";
        case JP_SHOWA_DAY: return "Showa Day";
        case JP_GOLDEN_WEEK: return "Golden Week";
        case JP_MARINE_DAY: return "Marine Day";
        case JP_MOUNTAIN_DAY: return "Mountain Day";
        case JP_RESPECT_FOR_AGED: return "Respect for the Aged Day";
        case JP_AUTUMNAL_EQUINOX: return "Autumnal Equinox";
        case JP_SPORTS_DAY: return "Sports Day";
        case JP_CULTURE_DAY: return "Culture Day";
        case JP_LABOR_THANKSGIVING: return "Labor Thanksgiving";
        case JP_CITIZENS_HOLIDAY: return "Citizens' Holiday";
        }
        return "Holiday";
    }

    inline const char* HkHolidayName(int Code)
    {
        switch (Code)
        {
        case HK_NEW_YEAR: return "New Year's Day";
        case HK_GOOD_FRIDAY: return "Good Friday";
        case HK_EASTER_MONDAY: return "Easter Monday";
        case HK_LABOUR_DAY: return "Labour Day";
        case HK_HKSAR_DAY: return "HKSAR Day";
        case HK_NATIONAL_DAY: return "National Day";
        case HK_CHRISTMAS: return "Christmas";
        case HK_BOXING_DAY: return "Boxing Day";
        case HK_LUNAR_NEW_YEAR: return "Lunar New Year";
        case HK_CHING_MING: return "Ching Ming";
        case HK_BUDDHAS_BIRTHDAY: return "Buddha's Birthday";
        case HK_TUEN_NG: return "Tuen Ng";
        case HK_MID_AUTUMN: return "Mid-Autumn";
        case HK_CHUNG_YEUNG: return "Chung Yeung";
        case HK_LUNAR_NEW_YEARS_EVE: return "Lunar New Year's Eve, half day";
        case HK_CHRISTMAS_EVE: return "Christmas Eve, half day";
        case HK_NEW_YEARS_EVE: return "New Year's Eve, half day";
        }
        return "Holiday";
    }

    inline const char* InHolidayName(int Code)
    {
        switch (Code)
        {
        case IN_REPUBLIC_DAY: return "Republic Day";
        case IN_GOOD_FRIDAY: return "Good Friday";
        case IN_MAHARASHTRA_DAY: return "Maharashtra Day";
        case IN_INDEPENDENCE_DAY: return "Independence Day";
        case IN_GANDHI_JAYANTI: return "Gandhi Jayanti";
        case IN_CHRISTMAS: return "Christmas";
        case IN_HOLI: return "Holi";
        case IN_RAM_NAVAMI: return "Ram Navami";
        case IN_MAHAVIR_JAYANTI: return "Mahavir Jayanti";
        case IN_AMBEDKAR_JAYANTI: return "Ambedkar Jayanti";
        case IN_BAKRI_ID: return "Bakri Id";
        case IN_MUHARRAM: return "Muharram";
        case IN_GANESH_CHATURTHI: return "Ganesh Chaturthi";
        case IN_DUSSEHRA: return "Dussehra";
        case IN_DIWALI: return "Diwali";
        case IN_GURU_NANAK_JAYANTI: return "Guru Nanak Jayanti";
        case IN_ID_UL_FITR: return "Id-ul-Fitr";
        }
        return "Holiday";
    }

    inline LocalTime NextDay(const LocalTime& T)
    {
        return ToLocalTime((DaysFromCivil(T.Year, T.Month, T.Day) + 1) * DAY_SECONDS + Hm(12, 0));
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
        bool ShowHolidays = true;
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
        // Holidays and early closes in each city's own calendar
        //----------------------------------------------------------------------
        const bool Holidays = Config.ShowHolidays;
        const int UsCode = Holidays ? UsHolidayCode(NewYork) : 0;
        const int UkCode = Holidays ? UkHolidayCode(Now.London) : 0;
        const int AuCode = Holidays ? AuHolidayCode(Now.Sydney) : 0;
        const int HkCode = Holidays ? HkHolidayCode(Now.HongKong) : 0;
        const bool TokyoHoliday = Holidays && JpHolidayCode(Now.Tokyo) > 0;
        const bool IndiaHoliday = Holidays && InHolidayCode(Now.India) > 0;
        const bool UsClosed = UsCode > 0 && UsCode < EARLY_CLOSE;
        const bool UsEarly = UsCode >= EARLY_CLOSE;
        const bool HongKongEarly = HkCode >= EARLY_CLOSE;

        //----------------------------------------------------------------------
        // Stocks
        //----------------------------------------------------------------------
        const bool SydneyHours = InHours(Now.Sydney, Config.Sydney)
            && (AuCode < EARLY_CLOSE || Now.Sydney.Seconds < Hm(14, 10));
        const bool TokyoHours = InHours(Now.Tokyo, Config.Tokyo);
        const bool HongKongHours = InHours(Now.HongKong, Config.HongKong)
            && (!HongKongEarly || Now.HongKong.Seconds < Hm(12, 0));
        const bool IndiaHours = InHours(Now.India, Config.India);
        const bool LondonHours = InHours(Now.London, Config.London)
            && (UkCode < EARLY_CLOSE || Now.London.Seconds < Hm(12, 30));
        const bool NewYorkHours = InHours(NewYork, Config.NewYork);
        const bool NewYorkOpen = !UsClosed && NewYorkHours && (!UsEarly || Seconds < Hm(13, 0));
        const bool PreHours = !UsClosed && Config.ShowExtendedHours && InHours(NewYork, Config.PreMarket);
        const bool PostHours = !UsClosed && Config.ShowExtendedHours && (UsEarly
            ? IsWeekday(NewYork) && Seconds >= Hm(13, 0) && Seconds < Hm(17, 0)
            : InHours(NewYork, Config.PostMarket));

        // The stock week ends after the last New York session on Friday and
        // starts again when the first enabled Asian exchange opens.
        int FridayClose = Config.ShowExtendedHours ? Config.PostMarket.End : Config.NewYork.End;
        if (UsClosed)
            FridayClose = Config.NewYork.End;
        else if (UsEarly)
            FridayClose = Config.ShowExtendedHours ? Hm(17, 0) : Hm(13, 0);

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
                Result.Lanes[LANE_SYDNEY] = (AuCode > 0 && AuCode < EARLY_CLOSE) ? BAND_HOLIDAY : BAND_OPEN;

            if (TokyoHours)
            {
                if (TokyoHoliday)
                    Result.Lanes[LANE_TOKYO] = BAND_HOLIDAY;
                else
                    Result.Lanes[LANE_TOKYO] = Config.ShowLunchBreaks && InHours(Now.Tokyo, Config.TokyoLunch)
                        ? BAND_LUNCH : BAND_OPEN;
            }

            if (HongKongHours)
            {
                if (HkCode > 0 && !HongKongEarly)
                    Result.Lanes[LANE_HONG_KONG] = BAND_HOLIDAY;
                else
                    Result.Lanes[LANE_HONG_KONG] = Config.ShowLunchBreaks && !HongKongEarly
                        && InHours(Now.HongKong, Config.HongKongLunch) ? BAND_LUNCH : BAND_OPEN;
            }

            if (IndiaHours)
                Result.Lanes[LANE_INDIA] = IndiaHoliday ? BAND_HOLIDAY : BAND_OPEN;

            if (LondonHours)
                Result.Lanes[LANE_LONDON] = (UkCode > 0 && UkCode < EARLY_CLOSE) ? BAND_HOLIDAY : BAND_OPEN;

            if (NewYorkOpen)
                Result.Lanes[LANE_NEW_YORK] = BAND_OPEN;
            else if (UsClosed && NewYorkHours)
                Result.Lanes[LANE_NEW_YORK] = BAND_HOLIDAY;
            else if (PreHours)
                Result.Lanes[LANE_NEW_YORK] = BAND_PRE_MARKET;
            else if (PostHours)
                Result.Lanes[LANE_NEW_YORK] = BAND_POST_MARKET;
        }

        //----------------------------------------------------------------------
        // Forex: the interbank week runs from Sunday to Friday 17:00 New York,
        // and closes on New Year's Day and Christmas
        //----------------------------------------------------------------------
        const bool ForexWeekend = (Weekday == 5 && Seconds >= Hm(17, 0)) || Weekday == 6
            || (Weekday == 0 && Seconds < Hm(17, 0));
        const bool ForexHoliday = Holidays && IsWeekday(NewYork)
            && ((NewYork.Month == 1 && NewYork.Day == 1) || (NewYork.Month == 12 && NewYork.Day == 25));

        if (ForexWeekend)
        {
            Result.Rows[ROW_FOREX] = Config.ShowWeekends ? BAND_WEEKEND : BAND_NONE;
        }
        else if (ForexHoliday)
        {
            Result.Rows[ROW_FOREX] = BAND_HOLIDAY;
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

        bool CmeHoliday = false;
        if (Holidays && !CmeWeekend)
        {
            const int Reopen = Config.CmeBreak.End;
            if (IsFullCmeHoliday(UsCode))
                CmeHoliday = Seconds < Reopen;
            else if (UsClosed)
                CmeHoliday = Seconds >= Hm(13, 0) && Seconds < Reopen;
            else if (UsEarly)
                CmeHoliday = Seconds >= Hm(13, 15) && Seconds < Reopen;

            // No evening reopen before a full closure
            if (!CmeHoliday && Seconds >= Config.CmeBreak.Start)
                CmeHoliday = IsFullCmeHoliday(UsHolidayCode(NextDay(NewYork)));
        }

        if (CmeWeekend)
            Result.Lanes[LANE_CME] = Config.ShowWeekends ? BAND_WEEKEND : BAND_NONE;
        else if (CmeHoliday)
            Result.Lanes[LANE_CME] = BAND_HOLIDAY;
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

    // The holiday a lane is closed for, read in the lane's own city
    inline const char* HolidayName(int LaneIndex, const Clocks& Now)
    {
        switch (LaneIndex)
        {
        case LANE_SYDNEY:
            return AuHolidayName(AuHolidayCode(Now.Sydney));
        case LANE_TOKYO:
            return JpHolidayName(JpHolidayCode(Now.Tokyo));
        case LANE_HONG_KONG:
            return HkHolidayName(HkHolidayCode(Now.HongKong));
        case LANE_INDIA:
            return InHolidayName(InHolidayCode(Now.India));
        case LANE_LONDON:
            return UkHolidayName(UkHolidayCode(Now.London));
        case LANE_CME:
        {
            // In the evening the closure belongs to the next day
            const int Today = UsHolidayCode(Now.NewYork);
            const int Tomorrow = UsHolidayCode(NextDay(Now.NewYork));
            if (Now.NewYork.Seconds >= Hm(17, 0) && IsFullCmeHoliday(Tomorrow))
                return UsHolidayName(Tomorrow);
            return UsHolidayName(Today);
        }
        default:
            return UsHolidayName(UsHolidayCode(Now.NewYork));
        }
    }

    // A stock exchange's price box spans its regular session, lunch included
    inline bool InSessionBox(Band Value)
    {
        return Value == BAND_OPEN || Value == BAND_LUNCH;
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

    // A stock exchange's own wall clock
    inline const LocalTime& HubClock(const Clocks& Now, int Hub)
    {
        switch (Hub)
        {
        case LANE_SYDNEY: return Now.Sydney;
        case LANE_TOKYO: return Now.Tokyo;
        case LANE_HONG_KONG: return Now.HongKong;
        case LANE_INDIA: return Now.India;
        case LANE_LONDON: return Now.London;
        default: return Now.NewYork;
        }
    }

    // Whether an exchange's session ended in the gap between two bars, which
    // ends its box. A chart with no bars between sessions shows a closed day
    // only as a gap, so the gap is probed with holidays counted whether or not
    // they are shown, and a new local date also ends the session. The date
    // covers missing data and closures the calendars do not know.
    template <class ClocksAtFunction>
    bool SessionClosedInGap(ClocksAtFunction& ClocksAt, Instant PreviousEnd, Instant NextStart,
        const Settings& Config, int Hub)
    {
        if (NextStart - PreviousEnd < MIN_CLOSURE_GAP_SECONDS)
            return false;

        const LocalTime Before = HubClock(ClocksAt(PreviousEnd - 1), Hub);
        const LocalTime After = HubClock(ClocksAt(NextStart), Hub);
        if (Before.Year != After.Year || Before.Month != After.Month || Before.Day != After.Day)
            return true;

        Settings WithHolidays = Config;
        WithHolidays.ShowHolidays = true;
        return !InSessionBox(Classify(ClocksAt(PreviousEnd + (NextStart - PreviousEnd) / 2), WithHolidays).Lanes[Hub]);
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
    // Colors as 0xRRGGBB
    //--------------------------------------------------------------------------
    namespace Colors
    {
        const unsigned SYDNEY = 0x9A6C1E;
        const unsigned TOKYO = 0x0E7694;
        const unsigned HONG_KONG = 0xBE123C;
        const unsigned INDIA = 0xC2410C;
        const unsigned LONDON = 0x2554BC;
        const unsigned NEW_YORK = 0x16864C;
        const unsigned EXTENDED = 0x114731;
        const unsigned CME = 0x843E12;
        const unsigned PAUSE = 0x445062;
        const unsigned WEEKEND = 0x222A3C;
        const unsigned HOLIDAY = 0x5C2E80;
        const unsigned MUTED_TEXT = 0xA0AEC0;
        const unsigned HOLIDAY_TEXT = 0xE9D5FF;
    }

    // Map only factory colors. A per-bar override leaves saved subgraphs intact.
    inline unsigned BandColor(unsigned Current, unsigned Factory, bool Accessible)
    {
        if (!Accessible || Current != Factory)
            return Current;
        switch (Factory)
        {
        case Colors::SYDNEY: return 0xE69F00;
        case Colors::TOKYO: return 0x56B4E9;
        case Colors::HONG_KONG: return 0xCC79A7;
        case Colors::INDIA: return 0xF0E442;
        case Colors::LONDON: return 0x0072B2;
        case Colors::NEW_YORK: return 0x009E73;
        case Colors::CME: return 0xD55E00;
        case Colors::EXTENDED: return 0x164654;
        default: return Current;
        }
    }

    inline unsigned BandTextColor(Band Value, bool Accessible)
    {
        if (Value == BAND_HOLIDAY)
            return Colors::HOLIDAY_TEXT;
        return Accessible ? 0xF1F5F9 : Colors::MUTED_TEXT;
    }

    // Label colors, brighter than the bands they name
    inline unsigned LaneTextColor(int LaneIndex, bool Accessible = false)
    {
        if (Accessible)
            return 0xF1F5F9;

        static const unsigned TEXT[LANE_COUNT] =
        {
            0xEAB308, 0x22D3EE, 0xFB7185, 0xFB923C, 0x60A5FA, 0x34D399,
            0xEAB308, 0x22D3EE, 0x60A5FA, 0x34D399, 0xFB923C
        };
        return (LaneIndex >= 0 && LaneIndex < LANE_COUNT) ? TEXT[LaneIndex] : Colors::MUTED_TEXT;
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

    inline Layout BuildLayout(const bool RowEnabled[ROW_COUNT], const Settings& Config)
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

    // Appends to a text buffer, cutting off what does not fit
    class TextBuilder
    {
    public:
        TextBuilder(char* Buffer, int Size) : m_Buffer(Buffer), m_Size(Size)
        {
            if (m_Size > 0)
                m_Buffer[0] = '\0';
        }

        TextBuilder& Add(const char* Text)
        {
            const int Used = static_cast<int>(strlen(m_Buffer));
            if (Used < m_Size - 1)
                snprintf(m_Buffer + Used, m_Size - Used, "%s", Text);
            return *this;
        }

        TextBuilder& AddDuration(int Seconds)
        {
            char Duration[32];
            FormatDuration(Seconds, Duration, sizeof(Duration));
            return Add(Duration);
        }

        bool Empty() const
        {
            return m_Buffer[0] == '\0';
        }

    private:
        char* m_Buffer;
        int m_Size;
    };

    // Words written inside the bands
    inline const char* BandWord(Band Value)
    {
        switch (Value)
        {
        case BAND_PRE_MARKET: return "PRE";
        case BAND_POST_MARKET: return "POST";
        case BAND_LUNCH: return "LUNCH";
        case BAND_BREAK: return "BREAK";
        case BAND_WEEKEND: return "WEEKEND";
        default: return "";
        }
    }

    // Use exchange dates at the same instant as the countdowns, including replay.
    inline const char* CalendarWarning(const Clocks& Now, const Settings& Config)
    {
        if (!Config.ShowHolidays)
            return "";
        const bool HK = Config.LaneEnabled[LANE_HONG_KONG] && !HasHolidayTable(Now.HongKong.Year);
        const bool India = Config.LaneEnabled[LANE_INDIA] && !HasHolidayTable(Now.India.Year);
        if (HK && India)
            return " | Partial holidays: HK + India";
        if (HK)
            return " | Partial holidays: HK";
        return India ? " | Partial holidays: India" : "";
    }

    inline void StatusTitle(const Clocks& Now, const Settings& Config, bool Replay, char* Buffer, int Size)
    {
        TextBuilder Title(Buffer, Size);
        Title.Add("Market Sessions").Add(Replay ? " [REPLAY]" : "").Add(CalendarWarning(Now, Config));
    }

    inline const char* ChangeLabel(Band Next)
    {
        if (Next == BAND_LUNCH)
            return "lunch in ";
        if (Next == BAND_BREAK)
            return "break in ";
        return "closes in ";
    }

    inline void LaneStatusText(int LaneIndex, const LaneOutlook& Lane, const Clocks& Now, char* Buffer, int Size)
    {
        TextBuilder Text(Buffer, Size);
        if (RowOfLane(LaneIndex) == ROW_FOREX)
            Text.Add("FX ");
        Text.Add(LaneShortName(LaneIndex)).Add("  ");

        if (Lane.Now == BAND_OPEN)
        {
            if (Lane.ChangeIn >= 0)
                Text.Add(ChangeLabel(Lane.Next)).AddDuration(Lane.ChangeIn);
            else
                Text.Add("open");
            return;
        }

        switch (Lane.Now)
        {
        case BAND_PRE_MARKET: Text.Add("pre-market, "); break;
        case BAND_POST_MARKET: Text.Add("post-market, "); break;
        case BAND_LUNCH: Text.Add("lunch, "); break;
        case BAND_BREAK: Text.Add("break, "); break;
        case BAND_WEEKEND: Text.Add("weekend, "); break;
        case BAND_HOLIDAY: Text.Add(HolidayName(LaneIndex, Now)).Add(", "); break;
        default: break;
        }

        if (Lane.OpenIn >= 0)
            Text.Add(Lane.Now == BAND_LUNCH || Lane.Now == BAND_BREAK ? "resumes in " : "opens in ").AddDuration(Lane.OpenIn);
        else
            Text.Add("closed");
    }

    // Compact mode keeps the next opening and leaves individual close times in the lanes.
    inline void MarketsStatusText(const Outlook& Ahead, const Settings& Config, char* Buffer, int Size, bool Compact = false)
    {
        TextBuilder Text(Buffer, Size);

        bool AnyStocks = false;
        for (int LaneIndex = LANE_SYDNEY; LaneIndex <= LANE_NEW_YORK; ++LaneIndex)
            AnyStocks = AnyStocks || Config.LaneEnabled[LaneIndex];

        if (AnyStocks)
        {
            char Open[256];
            TextBuilder OpenText(Open, sizeof(Open));
            int NextLane = -1;
            for (int LaneIndex = LANE_SYDNEY; LaneIndex <= LANE_NEW_YORK; ++LaneIndex)
            {
                const LaneOutlook& Lane = Ahead.Lanes[LaneIndex];
                if (!Config.LaneEnabled[LaneIndex])
                    continue;

                if (Lane.Now == BAND_OPEN)
                {
                    OpenText.Add(OpenText.Empty() ? "" : ", ").Add(LaneShortName(LaneIndex));
                    if (!Compact && Lane.ChangeIn >= 0)
                        OpenText.Add(" ").Add(ChangeLabel(Lane.Next)).AddDuration(Lane.ChangeIn);
                }
                else if (Lane.OpenIn > 0 && (NextLane < 0 || Lane.OpenIn < Ahead.Lanes[NextLane].OpenIn))
                    NextLane = LaneIndex;
            }

            Text.Add(" | Open: ").Add(OpenText.Empty() ? "none" : Open);
            if (NextLane >= 0)
                Text.Add(" | Next: ").Add(LaneShortName(NextLane)).Add(" in ").AddDuration(Ahead.Lanes[NextLane].OpenIn);
        }

        bool AnyForex = false;
        char Desks[64];
        TextBuilder DeskText(Desks, sizeof(Desks));
        for (int LaneIndex = LANE_FX_SYDNEY; LaneIndex <= LANE_FX_NEW_YORK; ++LaneIndex)
        {
            AnyForex = AnyForex || Config.LaneEnabled[LaneIndex];
            if (Config.LaneEnabled[LaneIndex] && Ahead.Lanes[LaneIndex].Now == BAND_OPEN)
                DeskText.Add(DeskText.Empty() ? "" : "+").Add(LaneShortName(LaneIndex));
        }
        if (AnyForex)
            Text.Add(" | FX: ").Add(DeskText.Empty() ? "closed" : Desks);

        if (Config.LaneEnabled[LANE_CME])
        {
            const LaneOutlook& Cme = Ahead.Lanes[LANE_CME];
            Text.Add(" | CME: ");
            if (Cme.Now == BAND_OPEN)
            {
                Text.Add("open");
                if (!Compact && Cme.ChangeIn >= 0)
                    Text.Add(Cme.Next == BAND_BREAK ? ", break in " : ", closes in ").AddDuration(Cme.ChangeIn);
            }
            else
            {
                Text.Add(Cme.Now == BAND_BREAK ? "break" : "closed");
                if (!Compact && Cme.OpenIn > 0)
                    Text.Add(", opens in ").AddDuration(Cme.OpenIn);
            }
        }
    }
}

#ifndef MARKET_SESSIONS_CORE_ONLY

//==============================================================================
// Sierra Chart glue
//==============================================================================
namespace
{
    using namespace MarketSessions;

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
    // 15-minute steps only when the two differ. A day where the chart's zone and
    // a city both change, such as a US clock-change Sunday on a Chicago chart,
    // can be off for the hours between the two changes. Those hours fall on a
    // weekend, when every market is closed.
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
        PAIR_SYDNEY_HOLIDAY,
        PAIR_TOKYO,
        PAIR_TOKYO_LUNCH,
        PAIR_TOKYO_HOLIDAY,
        PAIR_HONG_KONG,
        PAIR_HONG_KONG_LUNCH,
        PAIR_HONG_KONG_HOLIDAY,
        PAIR_INDIA,
        PAIR_INDIA_HOLIDAY,
        PAIR_LONDON,
        PAIR_LONDON_HOLIDAY,
        PAIR_NEW_YORK_EXTENDED,
        PAIR_NEW_YORK,
        PAIR_NEW_YORK_HOLIDAY,
        PAIR_STOCKS_WEEKEND,
        PAIR_FX_SYDNEY,
        PAIR_FX_TOKYO,
        PAIR_FX_LONDON,
        PAIR_FX_NEW_YORK,
        PAIR_FX_WEEKEND,
        PAIR_FX_HOLIDAY,
        PAIR_CME_OPEN,
        PAIR_CME_BREAK,
        PAIR_CME_HOLIDAY,
        PAIR_CME_WEEKEND,
        PAIR_COUNT
    };

    struct PairStyle
    {
        const char* Name;
        COLORREF Color;
    };

    constexpr COLORREF ToColorRef(unsigned Hex)
    {
        return RGB((Hex >> 16) & 0xFF, (Hex >> 8) & 0xFF, Hex & 0xFF);
    }

    const COLORREF COLOR_SYDNEY = ToColorRef(Colors::SYDNEY);
    const COLORREF COLOR_TOKYO = ToColorRef(Colors::TOKYO);
    const COLORREF COLOR_HONG_KONG = ToColorRef(Colors::HONG_KONG);
    const COLORREF COLOR_INDIA = ToColorRef(Colors::INDIA);
    const COLORREF COLOR_LONDON = ToColorRef(Colors::LONDON);
    const COLORREF COLOR_NEW_YORK = ToColorRef(Colors::NEW_YORK);
    const COLORREF COLOR_EXTENDED = ToColorRef(Colors::EXTENDED);
    const COLORREF COLOR_CME = ToColorRef(Colors::CME);
    const COLORREF COLOR_PAUSE = ToColorRef(Colors::PAUSE);
    const COLORREF COLOR_WEEKEND = ToColorRef(Colors::WEEKEND);
    const COLORREF COLOR_HOLIDAY = ToColorRef(Colors::HOLIDAY);

    const PairStyle PAIR_STYLES[PAIR_COUNT] =
    {
        { "Sydney", COLOR_SYDNEY },
        { "Sydney Holiday", COLOR_HOLIDAY },
        { "Tokyo", COLOR_TOKYO },
        { "Tokyo Lunch", COLOR_PAUSE },
        { "Tokyo Holiday", COLOR_HOLIDAY },
        { "Hong Kong", COLOR_HONG_KONG },
        { "Hong Kong Lunch", COLOR_PAUSE },
        { "Hong Kong Holiday", COLOR_HOLIDAY },
        { "India", COLOR_INDIA },
        { "India Holiday", COLOR_HOLIDAY },
        { "London", COLOR_LONDON },
        { "London Holiday", COLOR_HOLIDAY },
        { "New York Pre and Post", COLOR_EXTENDED },
        { "New York", COLOR_NEW_YORK },
        { "New York Holiday", COLOR_HOLIDAY },
        { "Stocks Weekend", COLOR_WEEKEND },
        { "FX Sydney", COLOR_SYDNEY },
        { "FX Tokyo", COLOR_TOKYO },
        { "FX London", COLOR_LONDON },
        { "FX New York", COLOR_NEW_YORK },
        { "FX Weekend", COLOR_WEEKEND },
        { "FX Holiday", COLOR_HOLIDAY },
        { "CME Globex", COLOR_CME },
        { "CME Break", COLOR_PAUSE },
        { "CME Holiday", COLOR_HOLIDAY },
        { "CME Weekend", COLOR_WEEKEND },
    };

    const COLORREF MUTED_TEXT_COLOR = ToColorRef(Colors::MUTED_TEXT);
    const COLORREF HOLIDAY_TEXT_COLOR = ToColorRef(Colors::HOLIDAY_TEXT);

    int PairForLane(int LaneIndex, Band Value)
    {
        struct LanePairs
        {
            int Open;
            int Lunch;
            int Holiday;
        };
        static const LanePairs PAIRS[LANE_COUNT] =
        {
            { PAIR_SYDNEY, -1, PAIR_SYDNEY_HOLIDAY },
            { PAIR_TOKYO, PAIR_TOKYO_LUNCH, PAIR_TOKYO_HOLIDAY },
            { PAIR_HONG_KONG, PAIR_HONG_KONG_LUNCH, PAIR_HONG_KONG_HOLIDAY },
            { PAIR_INDIA, -1, PAIR_INDIA_HOLIDAY },
            { PAIR_LONDON, -1, PAIR_LONDON_HOLIDAY },
            { PAIR_NEW_YORK, -1, PAIR_NEW_YORK_HOLIDAY },
            { PAIR_FX_SYDNEY, -1, -1 },
            { PAIR_FX_TOKYO, -1, -1 },
            { PAIR_FX_LONDON, -1, -1 },
            { PAIR_FX_NEW_YORK, -1, -1 },
            { PAIR_CME_OPEN, -1, PAIR_CME_HOLIDAY },
        };

        if (LaneIndex < 0 || LaneIndex >= LANE_COUNT)
            return -1;

        switch (Value)
        {
        case BAND_OPEN:
            return PAIRS[LaneIndex].Open;
        case BAND_LUNCH:
            return PAIRS[LaneIndex].Lunch;
        case BAND_HOLIDAY:
            return PAIRS[LaneIndex].Holiday;
        case BAND_PRE_MARKET:
        case BAND_POST_MARKET:
            return LaneIndex == LANE_NEW_YORK ? PAIR_NEW_YORK_EXTENDED : -1;
        case BAND_BREAK:
            return LaneIndex == LANE_CME ? PAIR_CME_BREAK : -1;
        case BAND_WEEKEND:
            return LaneIndex == LANE_CME ? PAIR_CME_WEEKEND : -1;
        default:
            return -1;
        }
    }

    int PairForRow(int RowIndex, Band Value)
    {
        if (RowIndex == ROW_STOCKS)
            return Value == BAND_WEEKEND ? PAIR_STOCKS_WEEKEND : -1;
        if (RowIndex == ROW_FOREX)
            return Value == BAND_WEEKEND ? PAIR_FX_WEEKEND : Value == BAND_HOLIDAY ? PAIR_FX_HOLIDAY : -1;
        return -1;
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

    SCString LaneStatus(int LaneIndex, const LaneOutlook& Lane, const Clocks& Now)
    {
        char Buffer[128];
        LaneStatusText(LaneIndex, Lane, Now, Buffer, sizeof(Buffer));
        return SCString(Buffer);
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
// Market Sessions study
//==============================================================================
SCSFExport scsf_MarketSessions(SCStudyInterfaceRef sc)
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
    SCInputRef Input_ShowHolidays = sc.Input[52];
    SCInputRef Input_ShowBoxes = sc.Input[53];
    SCInputRef Input_BoxDays = sc.Input[54];
    SCInputRef Input_BoxRange = sc.Input[55];
    SCInputRef Input_ShowBoxLabels = sc.Input[56];
    SCInputRef Input_ShowBoxMidline = sc.Input[57];
    SCInputRef Input_BoxTransparency = sc.Input[58];

    // Inputs 59-64 pick the exchanges that get boxes, in lane order
    const int BOX_INPUT_BASE = 59;
    const int BOX_COUNT = LANE_NEW_YORK + 1;

    // Extra array of Subgraph[1], after the rows, holding each bar's box sessions as bits
    const int SESSION_BOX_ARRAY = ROW_COUNT;

    SCInputRef Input_OpenAlert = sc.Input[65];
    SCInputRef Input_Compact = sc.Input[66];
    SCInputRef Input_Accessible = sc.Input[67];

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
        sc.GraphName = "Sierra Chart Market Sessions";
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
        sc.AlertOnlyOncePerBar = true;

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

        Input_Compact.Name = "Compact Status Line";
        Input_Compact.SetYesNo(false);
        Input_Compact.SetDescription("Keep the 24-hour clock and next opening. See lanes for close and break times.");
        Input_Accessible.Name = "Colorblind-Friendly Palette";
        Input_Accessible.SetYesNo(false);
        Input_Accessible.SetDescription("Recolor default bands and boxes only. Custom subgraph colors take priority.");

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

        Input_ShowHolidays.Name = "Show Holidays and Early Closes";
        Input_ShowHolidays.SetYesNo(true);
        Input_ShowHolidays.SetDescription("Exchange holidays and early closes in each city's calendar, and CME holiday hours.");

        Input_ShowBoxes.Name = "Show Session Boxes on Price Graph";
        Input_ShowBoxes.SetYesNo(true);
        Input_ShowBoxes.SetDescription("Box each exchange's session range on the price graph. Hidden on bars of 4 hours and longer.");

        Input_BoxDays.Name = "Session Boxes: Days of History";
        Input_BoxDays.SetInt(5);
        Input_BoxDays.SetIntLimits(1, 60);

        Input_BoxRange.Name = "Session Boxes: Range";
        Input_BoxRange.SetCustomInputStrings("High to Low;Open to Close");
        Input_BoxRange.SetCustomInputIndex(0);

        Input_ShowBoxLabels.Name = "Session Boxes: Show Labels";
        Input_ShowBoxLabels.SetYesNo(true);

        Input_ShowBoxMidline.Name = "Session Boxes: Show Midline";
        Input_ShowBoxMidline.SetYesNo(false);
        Input_ShowBoxMidline.SetDescription("A dotted line at the middle of each box.");

        Input_BoxTransparency.Name = "Session Boxes: Fill Transparency";
        Input_BoxTransparency.SetInt(88);
        Input_BoxTransparency.SetIntLimits(0, 100);

        static const char* const BOX_INPUT_NAMES[BOX_COUNT] =
        {
            "Session Box: Sydney", "Session Box: Tokyo", "Session Box: Hong Kong", "Session Box: India",
            "Session Box: London", "Session Box: New York"
        };
        for (int Hub = 0; Hub < BOX_COUNT; ++Hub)
        {
            sc.Input[BOX_INPUT_BASE + Hub].Name = BOX_INPUT_NAMES[Hub];
            sc.Input[BOX_INPUT_BASE + Hub].SetYesNo(true);
        }

        Input_OpenAlert.Name = "Session Open Alert";
        Input_OpenAlert.SetAlertSoundNumber(0);
        Input_OpenAlert.SetDescription("Alerts as each exchange opens, as the London and New York forex desks start to overlap, and as Globex reopens.");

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
    Config.ShowHolidays = Input_ShowHolidays.GetYesNo() != 0;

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
    auto ClassifyIndex = [&](int Index) -> Snapshot
    {
        const Instant BarStart = ToInstant(sc.BaseDateTimeIn[Index]);
        Snapshot State = ClassifyBar(ClocksAt, BarStart, SecondsPerBar, Config);
        const Instant BarEnd = BarStart + SecondsPerBar;

        // Session boxes follow the sessions themselves, before any closure
        // the bar runs into is marked
        int InBox = 0;
        for (int Hub = 0; Hub < BOX_COUNT; ++Hub)
        {
            if (InSessionBox(State.Lanes[Hub]))
                InBox |= 1 << Hub;
        }
        sc.Subgraph[1].Arrays[SESSION_BOX_ARRAY][Index] = static_cast<float>(InBox);

        // Daily and longer bars always have gaps between them, so only intraday
        // bars mark the closures their gaps cover
        if (BarPeriod.ChartDataType != INTRADAY_DATA)
            return State;

        if (Index + 1 < sc.ArraySize)
            MarkGapAfterBar(ClocksAt, BarEnd, ToInstant(sc.BaseDateTimeIn[Index + 1]), Config, State);
        else if (SecondsPerBar > 0)
            MarkClosureAtLiveBarEnd(ClocksAt, BarEnd, Config, State);

        return State;
    };

    const bool Accessible = Input_Accessible.GetYesNo() != 0;
    auto DisplayColor = [&](int SubgraphIndex) -> COLORREF
    {
        const COLORREF Primary = sc.Subgraph[SubgraphIndex].PrimaryColor;
        const COLORREF Factory = PAIR_STYLES[SubgraphIndex / 2].Color;
        // Swapping red and blue converts in either direction between RGB and COLORREF.
        return ToColorRef(BandColor(ToColorRef(Primary), ToColorRef(Factory), Accessible));
    };

    auto DrawBar = [&](int Index, const Snapshot& State)
    {
        for (int SubgraphIndex = 0; SubgraphIndex < PAIR_COUNT * 2; ++SubgraphIndex)
        {
            sc.Subgraph[SubgraphIndex][Index] = 0.0f;
            sc.Subgraph[SubgraphIndex].DataColor[Index] = Accessible ? DisplayColor(SubgraphIndex) : 0;
        }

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

    //--------------------------------------------------------------------------
    // Alerts on the newest bar as a market opens
    //--------------------------------------------------------------------------
    const int AlertSound = static_cast<int>(Input_OpenAlert.GetAlertSoundNumber());
    if (AlertSound > 0 && sc.Index > 0 && sc.Index == sc.ArraySize - 1 && !sc.IsFullRecalculation)
    {
        auto BandAt = [&](int LaneIndex, int Index)
        {
            return static_cast<Band>(static_cast<int>(
                sc.Subgraph[LaneIndex / MAX_SUBGRAPH_EXTRA_ARRAYS].Arrays[LaneIndex % MAX_SUBGRAPH_EXTRA_ARRAYS][Index]));
        };
        auto Opened = [&](int LaneIndex)
        {
            const Band Before = BandAt(LaneIndex, sc.Index - 1);
            return Lanes.LaneVisible[LaneIndex] && BandAt(LaneIndex, sc.Index) == BAND_OPEN
                && Before != BAND_OPEN && Before != BAND_LUNCH;
        };

        // Sierra Chart keeps one alert per bar, so every open on this bar goes
        // into one message
        SCString Message;
        auto Add = [&](const SCString& Event)
        {
            if (!Message.IsEmpty())
                Message += ", ";
            Message += Event;
        };

        for (int LaneIndex = LANE_SYDNEY; LaneIndex <= LANE_NEW_YORK; ++LaneIndex)
        {
            if (Opened(LaneIndex))
                Add(SCString(LaneFullName(LaneIndex)) + " open");
        }

        const bool Overlap = BandAt(LANE_FX_LONDON, sc.Index) == BAND_OPEN && BandAt(LANE_FX_NEW_YORK, sc.Index) == BAND_OPEN;
        const bool OverlapBefore = BandAt(LANE_FX_LONDON, sc.Index - 1) == BAND_OPEN
            && BandAt(LANE_FX_NEW_YORK, sc.Index - 1) == BAND_OPEN;
        if (Lanes.LaneVisible[LANE_FX_LONDON] && Lanes.LaneVisible[LANE_FX_NEW_YORK] && Overlap && !OverlapBefore)
            Add("London and New York forex overlap");

        if (Opened(LANE_CME))
            Add("CME Globex open");

        if (!Message.IsEmpty())
            sc.SetAlert(AlertSound - 1, Message);
    }

    //--------------------------------------------------------------------------
    // Session boxes on the price graph. Each box is drawn when its session
    // ends, and redrawn on every update while it is live.
    //--------------------------------------------------------------------------
    const bool BoxesAllowed = Input_ShowBoxes.GetYesNo() && BarPeriod.ChartDataType == INTRADAY_DATA
        && (SecondsPerBar == 0 || SecondsPerBar < 4 * 3600);

    if (BoxesAllowed)
    {
        const bool BodyRange = Input_BoxRange.GetIndex() == 1;
        auto Widen = [&](int Index, double& High, double& Low)
        {
            const double Top = BodyRange ? (sc.Open[Index] > sc.Close[Index] ? sc.Open[Index] : sc.Close[Index])
                : sc.High[Index];
            const double Bottom = BodyRange ? (sc.Open[Index] < sc.Close[Index] ? sc.Open[Index] : sc.Close[Index])
                : sc.Low[Index];
            High = Top > High ? Top : High;
            Low = Bottom < Low ? Bottom : Low;
        };
        const Instant Cutoff = ToInstant(sc.BaseDateTimeIn[sc.ArraySize - 1])
            - static_cast<Instant>(Input_BoxDays.GetInt()) * DAY_SECONDS;
        const int BoxBase = 60000000 + (sc.StudyGraphInstanceID % 100) * 60000;

        auto DrawBox = [&](int Hub, int StartIndex, int EndIndex, double High, double Low, bool Live)
        {
            if (ToInstant(sc.BaseDateTimeIn[StartIndex]) < Cutoff)
                return;

            const int LineBase = BoxBase + Hub * 9000 + (sc.BaseDateTimeIn[StartIndex].GetDate() % 3000) * 3;
            const COLORREF Color = DisplayColor(PairForLane(Hub, BAND_OPEN) * 2);

            s_UseTool Box;
            Box.Clear();
            Box.ChartNumber = sc.ChartNumber;
            Box.DrawingType = DRAWING_RECTANGLEHIGHLIGHT;
            Box.Region = 0;
            Box.AddMethod = UTAM_ADD_OR_ADJUST;
            Box.LineNumber = LineBase;
            Box.BeginIndex = StartIndex;
            Box.EndIndex = EndIndex;
            Box.BeginValue = static_cast<float>(High);
            Box.EndValue = static_cast<float>(Low);
            Box.Color = Color;
            Box.SecondaryColor = Color;
            Box.LineWidth = 1;
            Box.TransparencyLevel = Input_BoxTransparency.GetInt();
            Box.DrawUnderneathMainGraph = 1;
            sc.UseTool(Box);

            if (Input_ShowBoxLabels.GetYesNo())
            {
                s_UseTool Label;
                Label.Clear();
                Label.ChartNumber = sc.ChartNumber;
                Label.DrawingType = DRAWING_TEXT;
                Label.Region = 0;
                Label.AddMethod = UTAM_ADD_OR_ADJUST;
                Label.LineNumber = LineBase + 1;
                Label.BeginIndex = StartIndex;
                Label.BeginValue = static_cast<float>(High);
                Label.Text = Live ? SCString(LaneShortName(Hub)) + " live" : SCString(LaneShortName(Hub));
                Label.Color = ToColorRef(LaneTextColor(Hub, Accessible));
                Label.FontSize = 8;
                Label.FontBold = 1;
                Label.TextAlignment = DT_LEFT | DT_BOTTOM;
                sc.UseTool(Label);
            }

            if (Input_ShowBoxMidline.GetYesNo())
            {
                s_UseTool Line;
                Line.Clear();
                Line.ChartNumber = sc.ChartNumber;
                Line.DrawingType = DRAWING_LINE;
                Line.Region = 0;
                Line.AddMethod = UTAM_ADD_OR_ADJUST;
                Line.LineNumber = LineBase + 2;
                Line.BeginIndex = StartIndex;
                Line.EndIndex = EndIndex;
                Line.BeginValue = Line.EndValue = static_cast<float>((High + Low) / 2.0);
                Line.Color = ToColorRef(LaneTextColor(Hub, Accessible));
                Line.LineWidth = 1;
                Line.LineStyle = LINESTYLE_DOT;
                sc.UseTool(Line);
            }
        };

        // The end of the previous bar, or its start on tick, volume and range bars
        const Instant PreviousEnd = sc.Index > 0 ? ToInstant(sc.BaseDateTimeIn[sc.Index - 1]) + SecondsPerBar : 0;
        const Instant ThisStart = ToInstant(sc.BaseDateTimeIn[sc.Index]);
        const int InBox = static_cast<int>(sc.Subgraph[1].Arrays[SESSION_BOX_ARRAY][sc.Index]);

        for (int Hub = 0; Hub < BOX_COUNT; ++Hub)
        {
            int& Active = sc.GetPersistentInt(100 + Hub * 2);
            int& StartIndex = sc.GetPersistentInt(101 + Hub * 2);
            // The range of the session's finished bars. The newest bar is added
            // on each update, and kept only once it is finished, so a bar still
            // forming cannot leave its passing prices behind.
            int& Through = sc.GetPersistentInt(200 + Hub);
            double& High = sc.GetPersistentDouble(100 + Hub * 2);
            double& Low = sc.GetPersistentDouble(101 + Hub * 2);
            auto FinishBefore = [&](int Index)
            {
                for (; Through < Index; ++Through)
                    Widen(Through, High, Low);
            };

            if (sc.Index == 0)
                Active = 0;

            const bool Enabled = sc.Input[BOX_INPUT_BASE + Hub].GetYesNo() && Lanes.LaneVisible[Hub];
            const bool InSession = Enabled && ((InBox >> Hub) & 1) != 0;
            // A gap across a closed session also ends the box, such as the night
            // between two days on a chart with regular hours only
            if (Active && (!InSession
                || (sc.Index > 0 && SessionClosedInGap(ClocksAt, PreviousEnd, ThisStart, Config, Hub))))
            {
                if (StartIndex < sc.Index)
                {
                    FinishBefore(sc.Index);
                    DrawBox(Hub, StartIndex, sc.Index - 1, High, Low, false);
                }
                Active = 0;
            }

            if (!InSession)
                continue;

            if (!Active || sc.Index < StartIndex)
            {
                Active = 1;
                StartIndex = sc.Index;
                Through = sc.Index;
                High = -1.0e300;
                Low = 1.0e300;
            }
            FinishBefore(sc.Index);

            if (sc.Index == sc.ArraySize - 1)
            {
                double LiveHigh = High, LiveLow = Low;
                Widen(sc.Index, LiveHigh, LiveLow);
                DrawBox(Hub, StartIndex, sc.Index, LiveHigh, LiveLow, true);
            }
        }
    }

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
    const Clocks NowClocks = LookAheadClocks(Now);

    //--------------------------------------------------------------------------
    // Status line in the region name
    //--------------------------------------------------------------------------
    const bool Compact = Input_Compact.GetYesNo() != 0;
    char Title[96];
    StatusTitle(NowClocks, Config, sc.IsReplayRunning(), Title, sizeof(Title));
    SCString Header = Title;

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
        Clock.Format(" | %02d:%02d:%02d%s%s", Hour, Minute, Second,
            Label.GetLength() > 0 ? " " : "", Label.GetChars());
        if (!Compact)
        {
            SCString Alternate;
            Alternate.Format(" (%d:%02d:%02d %s)", Hour12, Minute, Second, Hour < 12 ? "AM" : "PM");
            Clock += Alternate;
        }
        Header += Clock;
    }

    char Markets[512];
    MarketsStatusText(Ahead, Config, Markets, sizeof(Markets), Compact);
    Header += Markets;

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

    uint32_t Background = 0;
    uint32_t UnusedWidth = 0;
    SubgraphLineStyles UnusedStyle = LINESTYLE_SOLID;
    sc.GetGraphicsSetting(sc.ChartNumber, n_ACSIL::GRAPHICS_SETTING_CHART_BACKGROUND, Background, UnusedWidth, UnusedStyle);

    auto PlaceText = [&](int LineNumber, int BarIndex, float Value, const SCString& Text, COLORREF Color,
        int FontSize, bool Bold, int Alignment, bool Backed = false)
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
        if (Backed)
        {
            // Back the text with the chart background so it reads over the bands
            Tool.FontBackColor = Background;
            Tool.TransparentLabelBackground = 0;
        }
        sc.UseTool(Tool);
    };

    const int FirstVisible = sc.IndexOfFirstVisibleBar;
    const int LastVisible = sc.IndexOfLastVisibleBar < sc.ArraySize ? sc.IndexOfLastVisibleBar : sc.ArraySize - 1;

    int LabelWidth = 0;
    for (int LaneIndex = 0; LaneIndex < LANE_COUNT; ++LaneIndex)
    {
        if (!Input_ShowLaneLabels.GetYesNo() || !Lanes.LaneVisible[LaneIndex])
        {
            sc.DeleteACSChartDrawing(sc.ChartNumber, TOOL_DELETE_CHARTDRAWING, LaneLabelBase + LaneIndex);
            continue;
        }

        const LaneOutlook& Lane = Ahead.Lanes[LaneIndex];
        const SCString Status = LaneStatus(LaneIndex, Lane, NowClocks);
        const int Width = Status.GetLength() * 8 + 12;
        if (Width > LabelWidth)
            LabelWidth = Width;
        PlaceText(LaneLabelBase + LaneIndex, FirstVisible,
            (Lanes.LaneTop[LaneIndex] + Lanes.LaneBottom[LaneIndex]) / 2.0f, Status,
            Lane.Now == BAND_OPEN ? ToColorRef(LaneTextColor(LaneIndex, Accessible))
            : Lane.Now == BAND_HOLIDAY ? HOLIDAY_TEXT_COLOR : MUTED_TEXT_COLOR, 8, true, DT_LEFT | DT_VCENTER, true);
    }

    // Band labels name the quieter states inside the bands wide enough to hold
    // them. Labels near the left edge would sit under the lane labels.
    int Placed = 0;
    if (Input_ShowBandLabels.GetYesNo() && LastVisible > FirstVisible)
    {
        const int Spacing = sc.ChartBarSpacing > 0 ? sc.ChartBarSpacing : 1;
        const int Reserved = Input_ShowLaneLabels.GetYesNo() ? LabelWidth / Spacing + 1 : 0;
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

                const int Center = (Start + End) / 2;
                const char* Word = BandWord(Value);
                if (Value == BAND_HOLIDAY)
                    Word = HolidayName(IsLane ? Unit : LANE_FX_NEW_YORK, ClocksAt(ToInstant(sc.BaseDateTimeIn[Center])));

                const int Width = (End - Start + 1) * Spacing;
                if (Word[0] != '\0' && Width >= static_cast<int>(strlen(Word)) * 7 + 10)
                {
                    PlaceText(BandLabelBase + Placed, Center, Middle, Word,
                        ToColorRef(BandTextColor(Value, Accessible)), 7, false, DT_CENTER | DT_VCENTER);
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
