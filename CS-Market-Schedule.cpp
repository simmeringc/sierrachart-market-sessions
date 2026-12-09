// CS-Market-Schedule.cpp
// Market Schedule Indicator
//
// This indicator displays trading sessions and market schedule information in its own
// dedicated chart region. It visualizes the current trading session (Sydney, Tokyo,
// London, New York) and its history across every loaded bar, with live countdowns
// to the end of each active session and the start of the next.
//
// Trading Sessions (defaults in US Eastern Time):
// - Sydney Session: 5:00 PM - 2:00 AM ET (crosses midnight)
// - Tokyo Session: 7:00 PM - 4:00 AM ET (crosses midnight)
// - London Session: 3:00 AM - 12:00 PM ET
// - New York Session: 8:00 AM - 5:00 PM ET
//
// CME Schedule Events:
// - Day Close: 4:15 PM - 4:30 PM ET (CME: 3:15-3:30 PM CT)
// - Post-Close: 4:30 PM - 5:00 PM ET (CME: 3:30-4:00 PM CT)
// - Maintenance: 5:00 PM - 6:00 PM ET (CME: 4:00-5:00 PM CT)
//
// Each session and window is drawn as a colored horizontal band in its own lane.

#include "sierrachart.h"

SCDLLName("Market Schedule")

//==============================================================================
// Market Schedule Indicator
//==============================================================================
SCSFExport scsf_MarketSchedule(SCStudyInterfaceRef sc)
{
    //--------------------------------------------------------------------------
    // Subgraph References - Session Bands (using fill pairs: TOP then BOTTOM)
    //--------------------------------------------------------------------------
    // Sydney Session (Y-level 1-2)
    SCSubgraphRef Subgraph_SydneyTop = sc.Subgraph[0];
    SCSubgraphRef Subgraph_SydneyBottom = sc.Subgraph[1];

    // Tokyo Session (Y-level 2-3)
    SCSubgraphRef Subgraph_TokyoTop = sc.Subgraph[2];
    SCSubgraphRef Subgraph_TokyoBottom = sc.Subgraph[3];

    // London Session (Y-level 3-4)
    SCSubgraphRef Subgraph_LondonTop = sc.Subgraph[4];
    SCSubgraphRef Subgraph_LondonBottom = sc.Subgraph[5];

    // New York Session (Y-level 4-5)
    SCSubgraphRef Subgraph_NewYorkTop = sc.Subgraph[6];
    SCSubgraphRef Subgraph_NewYorkBottom = sc.Subgraph[7];

    // Day Close (Y-level 8-9)
    SCSubgraphRef Subgraph_DayCloseTop = sc.Subgraph[8];
    SCSubgraphRef Subgraph_DayCloseBottom = sc.Subgraph[9];

    // Post-Close (Y-level 7-8)
    SCSubgraphRef Subgraph_PostCloseTop = sc.Subgraph[10];
    SCSubgraphRef Subgraph_PostCloseBottom = sc.Subgraph[11];

    // Maintenance (Y-level 6-7)
    SCSubgraphRef Subgraph_MaintenanceTop = sc.Subgraph[12];
    SCSubgraphRef Subgraph_MaintenanceBottom = sc.Subgraph[13];

    //--------------------------------------------------------------------------
    // Input References - Display Settings
    //--------------------------------------------------------------------------
    SCInputRef Input_ShowLabels = sc.Input[0];
    SCInputRef Input_EnableClock = sc.Input[1];
    SCInputRef Input_ClockTimezoneLabel = sc.Input[2];
    // Inputs 3 and 4 are retired; their slots stay empty so saved settings keep their order
    SCInputRef Input_EnableBarCountdown = sc.Input[5];

    //--------------------------------------------------------------------------
    // Input References - New York Session
    //--------------------------------------------------------------------------
    SCInputRef Input_EnableNewYorkSession = sc.Input[6];
    SCInputRef Input_NewYorkStart = sc.Input[7];
    SCInputRef Input_NewYorkEnd = sc.Input[8];
    SCInputRef Input_NewYorkColor = sc.Input[9];

    //--------------------------------------------------------------------------
    // Input References - London Session
    //--------------------------------------------------------------------------
    SCInputRef Input_EnableLondonSession = sc.Input[10];
    SCInputRef Input_LondonStart = sc.Input[11];
    SCInputRef Input_LondonEnd = sc.Input[12];
    SCInputRef Input_LondonColor = sc.Input[13];

    //--------------------------------------------------------------------------
    // Input References - Tokyo Session
    //--------------------------------------------------------------------------
    SCInputRef Input_EnableTokyoSession = sc.Input[14];
    SCInputRef Input_TokyoStart = sc.Input[15];
    SCInputRef Input_TokyoEnd = sc.Input[16];
    SCInputRef Input_TokyoColor = sc.Input[17];

    //--------------------------------------------------------------------------
    // Input References - Sydney Session
    //--------------------------------------------------------------------------
    SCInputRef Input_EnableSydneySession = sc.Input[18];
    SCInputRef Input_SydneyStart = sc.Input[19];
    SCInputRef Input_SydneyEnd = sc.Input[20];
    SCInputRef Input_SydneyColor = sc.Input[21];

    //--------------------------------------------------------------------------
    // Input References - CME Schedule
    //--------------------------------------------------------------------------
    SCInputRef Input_EnableCMESchedule = sc.Input[22];
    SCInputRef Input_DayCloseStart = sc.Input[23];
    SCInputRef Input_DayCloseEnd = sc.Input[24];
    SCInputRef Input_PostCloseEnd = sc.Input[25];
    SCInputRef Input_MaintenanceEnd = sc.Input[26];
    SCInputRef Input_DayCloseColor = sc.Input[27];
    SCInputRef Input_PostCloseColor = sc.Input[28];
    SCInputRef Input_MaintenanceColor = sc.Input[29];

    //--------------------------------------------------------------------------
    // SetDefaults Block
    //--------------------------------------------------------------------------
    if (sc.SetDefaults)
    {
        sc.GraphName = "Market Schedule";
        sc.StudyDescription =
            "Displays trading sessions and market schedule information in a dedicated chart region. "
            "Shows Sydney, Tokyo, London, and New York trading sessions as colored horizontal bands, "
            "plus CME end-of-day windows (Day Close, Post-Close, Maintenance). "
            "All times default to US Eastern Time (ET). "
            "Set them to match the time zone of your chart. "
            "Sessions that cross midnight (Sydney, Tokyo) are handled automatically. "
            "Enable/disable individual sessions and CME schedule display via inputs.";

        sc.GraphRegion = 1;  // Separate region from main price chart
        sc.AutoLoop = 1;     // Automatic bar-by-bar processing
        sc.DrawZeros = false;
        sc.UpdateAlways = 1; // Update continuously for real-time clock and timers

        // Fixed scale for the session bands
        sc.ScaleRangeType = SCALE_USERDEFINED;
        sc.ScaleRangeTop = 10.0f;
        sc.ScaleRangeBottom = 0.0f;

        //----------------------------------------------------------------------
        // Subgraph Configuration - Sydney Session
        //----------------------------------------------------------------------
        Subgraph_SydneyTop.Name = "Sydney Top";
        Subgraph_SydneyTop.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_TOP;
        Subgraph_SydneyTop.PrimaryColor = RGB(255, 140, 90);  // Warm Coral/Sunset
        Subgraph_SydneyTop.DrawZeros = false;

        Subgraph_SydneyBottom.Name = "Sydney Bottom";
        Subgraph_SydneyBottom.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_BOTTOM;
        Subgraph_SydneyBottom.PrimaryColor = RGB(255, 140, 90);
        Subgraph_SydneyBottom.DrawZeros = false;

        //----------------------------------------------------------------------
        // Subgraph Configuration - Tokyo Session
        //----------------------------------------------------------------------
        Subgraph_TokyoTop.Name = "Tokyo Top";
        Subgraph_TokyoTop.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_TOP;
        Subgraph_TokyoTop.PrimaryColor = RGB(220, 80, 120);  // Cherry Blossom Pink
        Subgraph_TokyoTop.DrawZeros = false;

        Subgraph_TokyoBottom.Name = "Tokyo Bottom";
        Subgraph_TokyoBottom.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_BOTTOM;
        Subgraph_TokyoBottom.PrimaryColor = RGB(220, 80, 120);
        Subgraph_TokyoBottom.DrawZeros = false;

        //----------------------------------------------------------------------
        // Subgraph Configuration - London Session
        //----------------------------------------------------------------------
        Subgraph_LondonTop.Name = "London Top";
        Subgraph_LondonTop.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_TOP;
        Subgraph_LondonTop.PrimaryColor = RGB(70, 130, 180);  // Steel Blue
        Subgraph_LondonTop.DrawZeros = false;

        Subgraph_LondonBottom.Name = "London Bottom";
        Subgraph_LondonBottom.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_BOTTOM;
        Subgraph_LondonBottom.PrimaryColor = RGB(70, 130, 180);
        Subgraph_LondonBottom.DrawZeros = false;

        //----------------------------------------------------------------------
        // Subgraph Configuration - New York Session
        //----------------------------------------------------------------------
        Subgraph_NewYorkTop.Name = "New York Top";
        Subgraph_NewYorkTop.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_TOP;
        Subgraph_NewYorkTop.PrimaryColor = RGB(60, 140, 60);  // Wall Street Green
        Subgraph_NewYorkTop.DrawZeros = false;

        Subgraph_NewYorkBottom.Name = "New York Bottom";
        Subgraph_NewYorkBottom.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_BOTTOM;
        Subgraph_NewYorkBottom.PrimaryColor = RGB(60, 140, 60);
        Subgraph_NewYorkBottom.DrawZeros = false;

        //----------------------------------------------------------------------
        // Subgraph Configuration - Day Close
        //----------------------------------------------------------------------
        Subgraph_DayCloseTop.Name = "Day Close Top";
        Subgraph_DayCloseTop.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_TOP;
        Subgraph_DayCloseTop.PrimaryColor = RGB(255, 180, 0);  // Warning Amber
        Subgraph_DayCloseTop.DrawZeros = false;

        Subgraph_DayCloseBottom.Name = "Day Close Bottom";
        Subgraph_DayCloseBottom.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_BOTTOM;
        Subgraph_DayCloseBottom.PrimaryColor = RGB(255, 180, 0);
        Subgraph_DayCloseBottom.DrawZeros = false;

        //----------------------------------------------------------------------
        // Subgraph Configuration - Post-Close
        //----------------------------------------------------------------------
        Subgraph_PostCloseTop.Name = "Post-Close Top";
        Subgraph_PostCloseTop.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_TOP;
        Subgraph_PostCloseTop.PrimaryColor = RGB(200, 120, 50);  // Bronze
        Subgraph_PostCloseTop.DrawZeros = false;

        Subgraph_PostCloseBottom.Name = "Post-Close Bottom";
        Subgraph_PostCloseBottom.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_BOTTOM;
        Subgraph_PostCloseBottom.PrimaryColor = RGB(200, 120, 50);
        Subgraph_PostCloseBottom.DrawZeros = false;

        //----------------------------------------------------------------------
        // Subgraph Configuration - Maintenance
        //----------------------------------------------------------------------
        Subgraph_MaintenanceTop.Name = "Maintenance Top";
        Subgraph_MaintenanceTop.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_TOP;
        Subgraph_MaintenanceTop.PrimaryColor = RGB(60, 60, 80);  // Dark Slate Blue
        Subgraph_MaintenanceTop.DrawZeros = false;

        Subgraph_MaintenanceBottom.Name = "Maintenance Bottom";
        Subgraph_MaintenanceBottom.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_BOTTOM;
        Subgraph_MaintenanceBottom.PrimaryColor = RGB(60, 60, 80);
        Subgraph_MaintenanceBottom.DrawZeros = false;

        //----------------------------------------------------------------------
        // Display Settings
        //----------------------------------------------------------------------
        Input_ShowLabels.Name = "Show Session Labels";
        Input_ShowLabels.SetYesNo(true);
        Input_ShowLabels.SetDescription("Display a label with a countdown at the left edge of each band.");

        Input_EnableClock.Name = "Enable Clock Display";
        Input_EnableClock.SetYesNo(true);
        Input_EnableClock.SetDescription("Show a real-time clock in the header.");

        Input_ClockTimezoneLabel.Name = "  Clock Timezone Label";
        Input_ClockTimezoneLabel.SetString("ET");
        Input_ClockTimezoneLabel.SetDescription("Timezone abbreviation to display (e.g., ET, CT, MT, PT, UTC).");

        Input_EnableBarCountdown.Name = "Enable Bar Countdown";
        Input_EnableBarCountdown.SetYesNo(true);
        Input_EnableBarCountdown.SetDescription("Show countdown to bar close at the end of the header.");

        //----------------------------------------------------------------------
        // New York Session
        //----------------------------------------------------------------------
        Input_EnableNewYorkSession.Name = "== New York Session ==";
        Input_EnableNewYorkSession.SetYesNo(true);
        Input_EnableNewYorkSession.SetDescription("Show New York (North American) session band.");

        Input_NewYorkStart.Name = "  New York Start";
        Input_NewYorkStart.SetTime(HMS_TIME(8, 0, 0));  // 8:00 AM ET
        Input_NewYorkStart.SetDescription("New York session start. Default: 8:00 AM ET.");

        Input_NewYorkEnd.Name = "  New York End";
        Input_NewYorkEnd.SetTime(HMS_TIME(17, 0, 0));  // 5:00 PM ET
        Input_NewYorkEnd.SetDescription("New York session end. Default: 5:00 PM ET.");

        Input_NewYorkColor.Name = "  New York Color";
        Input_NewYorkColor.SetColor(RGB(60, 140, 60));  // Wall Street Green
        Input_NewYorkColor.SetDescription("Color for New York session band. Default: Wall Street green.");

        //----------------------------------------------------------------------
        // London Session
        //----------------------------------------------------------------------
        Input_EnableLondonSession.Name = "== London Session ==";
        Input_EnableLondonSession.SetYesNo(true);
        Input_EnableLondonSession.SetDescription("Show London (European) session band.");

        Input_LondonStart.Name = "  London Start";
        Input_LondonStart.SetTime(HMS_TIME(3, 0, 0));  // 3:00 AM ET
        Input_LondonStart.SetDescription("London session start. Default: 3:00 AM ET.");

        Input_LondonEnd.Name = "  London End";
        Input_LondonEnd.SetTime(HMS_TIME(12, 0, 0));  // 12:00 PM ET
        Input_LondonEnd.SetDescription("London session end. Default: 12:00 PM ET.");

        Input_LondonColor.Name = "  London Color";
        Input_LondonColor.SetColor(RGB(70, 130, 180));  // Steel Blue
        Input_LondonColor.SetDescription("Color for London session band. Default: Steel blue.");

        //----------------------------------------------------------------------
        // Tokyo Session
        //----------------------------------------------------------------------
        Input_EnableTokyoSession.Name = "== Tokyo Session ==";
        Input_EnableTokyoSession.SetYesNo(true);
        Input_EnableTokyoSession.SetDescription("Show Tokyo (Asian) session band.");

        Input_TokyoStart.Name = "  Tokyo Start";
        Input_TokyoStart.SetTime(HMS_TIME(19, 0, 0));  // 7:00 PM ET
        Input_TokyoStart.SetDescription("Tokyo session start. Default: 7:00 PM ET. Crosses midnight.");

        Input_TokyoEnd.Name = "  Tokyo End";
        Input_TokyoEnd.SetTime(HMS_TIME(4, 0, 0));  // 4:00 AM ET
        Input_TokyoEnd.SetDescription("Tokyo session end. Default: 4:00 AM ET.");

        Input_TokyoColor.Name = "  Tokyo Color";
        Input_TokyoColor.SetColor(RGB(220, 80, 120));  // Cherry Blossom Pink
        Input_TokyoColor.SetDescription("Color for Tokyo session band. Default: Cherry blossom pink.");

        //----------------------------------------------------------------------
        // Sydney Session
        //----------------------------------------------------------------------
        Input_EnableSydneySession.Name = "== Sydney Session ==";
        Input_EnableSydneySession.SetYesNo(true);
        Input_EnableSydneySession.SetDescription("Show Sydney session band.");

        Input_SydneyStart.Name = "  Sydney Start";
        Input_SydneyStart.SetTime(HMS_TIME(17, 0, 0));  // 5:00 PM ET
        Input_SydneyStart.SetDescription("Sydney session start. Default: 5:00 PM ET. Crosses midnight to end time.");

        Input_SydneyEnd.Name = "  Sydney End";
        Input_SydneyEnd.SetTime(HMS_TIME(2, 0, 0));  // 2:00 AM ET
        Input_SydneyEnd.SetDescription("Sydney session end. Default: 2:00 AM ET.");

        Input_SydneyColor.Name = "  Sydney Color";
        Input_SydneyColor.SetColor(RGB(255, 140, 90));  // Warm Coral/Sunset
        Input_SydneyColor.SetDescription("Color for Sydney session band. Default: Warm coral.");

        //----------------------------------------------------------------------
        // CME Schedule
        //----------------------------------------------------------------------
        Input_EnableCMESchedule.Name = "== CME Schedule ==";
        Input_EnableCMESchedule.SetYesNo(true);
        Input_EnableCMESchedule.SetDescription("Show CME end-of-day windows: Day Close, Post-Close, and Maintenance.");

        Input_DayCloseStart.Name = "  Day Close Start";
        Input_DayCloseStart.SetTime(HMS_TIME(16, 15, 0));  // 4:15 PM ET
        Input_DayCloseStart.SetDescription("Day Close start, at the end of the conventional equity index day session. Default: 4:15 PM ET (CME: 3:15 PM CT).");

        Input_DayCloseEnd.Name = "  Day Close End / Post-Close Start";
        Input_DayCloseEnd.SetTime(HMS_TIME(16, 30, 0));  // 4:30 PM ET
        Input_DayCloseEnd.SetDescription("Day Close end, Post-Close start. Default: 4:30 PM ET (CME: 3:30 PM CT).");

        Input_PostCloseEnd.Name = "  Post-Close End / Maintenance Start";
        Input_PostCloseEnd.SetTime(HMS_TIME(17, 0, 0));  // 5:00 PM ET
        Input_PostCloseEnd.SetDescription("Post-Close end, daily maintenance start. Default: 5:00 PM ET (CME: 4:00 PM CT).");

        Input_MaintenanceEnd.Name = "  Maintenance End";
        Input_MaintenanceEnd.SetTime(HMS_TIME(18, 0, 0));  // 6:00 PM ET
        Input_MaintenanceEnd.SetDescription("Maintenance end, market reopens. Default: 6:00 PM ET (CME: 5:00 PM CT).");

        Input_DayCloseColor.Name = "  Day Close Color";
        Input_DayCloseColor.SetColor(RGB(255, 180, 0));  // Amber/Warning Yellow
        Input_DayCloseColor.SetDescription("Color for Day Close band. Default: Amber.");

        Input_PostCloseColor.Name = "  Post-Close Color";
        Input_PostCloseColor.SetColor(RGB(200, 120, 50));  // Muted Orange/Bronze
        Input_PostCloseColor.SetDescription("Color for Post-Close band. Default: Bronze.");

        Input_MaintenanceColor.Name = "  Maintenance Color";
        Input_MaintenanceColor.SetColor(RGB(60, 60, 80));  // Dark Slate Blue
        Input_MaintenanceColor.SetDescription("Color for Maintenance band. Default: Dark slate.");

        return;
    }

    //--------------------------------------------------------------------------
    // Early Exit if No Data
    //--------------------------------------------------------------------------
    if (sc.ArraySize == 0)
        return;

    //--------------------------------------------------------------------------
    // Update Subgraph Colors from Inputs (allows runtime color changes)
    //--------------------------------------------------------------------------
    Subgraph_SydneyTop.PrimaryColor = Input_SydneyColor.GetColor();
    Subgraph_SydneyBottom.PrimaryColor = Input_SydneyColor.GetColor();
    Subgraph_TokyoTop.PrimaryColor = Input_TokyoColor.GetColor();
    Subgraph_TokyoBottom.PrimaryColor = Input_TokyoColor.GetColor();
    Subgraph_LondonTop.PrimaryColor = Input_LondonColor.GetColor();
    Subgraph_LondonBottom.PrimaryColor = Input_LondonColor.GetColor();
    Subgraph_NewYorkTop.PrimaryColor = Input_NewYorkColor.GetColor();
    Subgraph_NewYorkBottom.PrimaryColor = Input_NewYorkColor.GetColor();
    Subgraph_DayCloseTop.PrimaryColor = Input_DayCloseColor.GetColor();
    Subgraph_DayCloseBottom.PrimaryColor = Input_DayCloseColor.GetColor();
    Subgraph_PostCloseTop.PrimaryColor = Input_PostCloseColor.GetColor();
    Subgraph_PostCloseBottom.PrimaryColor = Input_PostCloseColor.GetColor();
    Subgraph_MaintenanceTop.PrimaryColor = Input_MaintenanceColor.GetColor();
    Subgraph_MaintenanceBottom.PrimaryColor = Input_MaintenanceColor.GetColor();

    //--------------------------------------------------------------------------
    // Read Session Times from Inputs
    //--------------------------------------------------------------------------
    int SydneyStart = Input_SydneyStart.GetTime();
    int SydneyEnd = Input_SydneyEnd.GetTime();
    int TokyoStart = Input_TokyoStart.GetTime();
    int TokyoEnd = Input_TokyoEnd.GetTime();
    int LondonStart = Input_LondonStart.GetTime();
    int LondonEnd = Input_LondonEnd.GetTime();
    int NewYorkStart = Input_NewYorkStart.GetTime();
    int NewYorkEnd = Input_NewYorkEnd.GetTime();

    // CME Schedule times
    int DayCloseStart = Input_DayCloseStart.GetTime();
    int DayCloseEnd = Input_DayCloseEnd.GetTime();
    int PostCloseEnd = Input_PostCloseEnd.GetTime();
    int MaintenanceEnd = Input_MaintenanceEnd.GetTime();

    //--------------------------------------------------------------------------
    // Helper Lambda: Check if time is within a session (handles midnight crossing)
    //--------------------------------------------------------------------------
    auto IsWithinSession = [](int BarTime, int SessionStart, int SessionEnd) -> bool
    {
        if (SessionStart > SessionEnd)
        {
            // Session crosses midnight (e.g., 5PM to 2AM)
            return (BarTime >= SessionStart || BarTime < SessionEnd);
        }
        else
        {
            // Normal session (e.g., 6AM to 3PM)
            return (BarTime >= SessionStart && BarTime < SessionEnd);
        }
    };

    //--------------------------------------------------------------------------
    // Helper Lambda: Format time in seconds to "HH:MM" military time format
    //--------------------------------------------------------------------------
    auto FormatTimeOfDay = [](int TimeInSeconds) -> SCString
    {
        int Hours = TimeInSeconds / 3600;
        int Minutes = (TimeInSeconds % 3600) / 60;

        SCString Result;
        Result.Format("%02d:%02d", Hours, Minutes);
        return Result;
    };

    //--------------------------------------------------------------------------
    // Helper Lambdas: Countdowns in seconds, wrapping past midnight
    //--------------------------------------------------------------------------
    auto GetSecondsUntilEnd = [](int Now, int SessionEnd) -> int
    {
        return (SessionEnd > Now) ? SessionEnd - Now : (86400 - Now) + SessionEnd;
    };

    auto GetSecondsUntilStart = [](int Now, int SessionStart) -> int
    {
        return (SessionStart > Now) ? SessionStart - Now : (86400 - Now) + SessionStart;
    };

    //--------------------------------------------------------------------------
    // Helper Lambda: Format a duration as H:MM:SS or M:SS
    //--------------------------------------------------------------------------
    auto FormatDuration = [](int Seconds) -> SCString
    {
        int Hours = Seconds / 3600;
        int Minutes = (Seconds % 3600) / 60;
        int Secs = Seconds % 60;

        SCString Result;
        if (Hours > 0)
            Result.Format("%d:%02d:%02d", Hours, Minutes, Secs);
        else
            Result.Format("%d:%02d", Minutes, Secs);
        return Result;
    };

    //--------------------------------------------------------------------------
    // Helper Lambda: Current date-time in the chart's time zone
    // Bar times are in the chart's time zone, but sc.CurrentSystemDateTime uses the
    // Global Settings time zone, so build "now" from UTC instead. Replay time is
    // already in the chart's time zone.
    //--------------------------------------------------------------------------
    auto GetNowInChartTimeZone = [&sc]() -> SCDateTime
    {
        if (sc.IsReplayRunning())
            return sc.CurrentDateTimeForReplay;

        SCDateTime NowUTC;
        NowUTC.SetFromUNIXTimeInSeconds(time(nullptr));
        return sc.ConvertDateTimeUTCToChartTimeZone(NowUTC);
    };

    //--------------------------------------------------------------------------
    // Helper Lambda: Bar length in seconds for time-based bars, 0 for tick,
    // volume, range and daily bars
    //--------------------------------------------------------------------------
    auto GetSecondsPerBar = [&sc]() -> int
    {
        n_ACSIL::s_BarPeriod BarPeriod;
        sc.GetBarPeriodParameters(BarPeriod);

        if (BarPeriod.ChartDataType == INTRADAY_DATA &&
            BarPeriod.IntradayChartBarPeriodType == IBPT_DAYS_MINS_SECS)
            return BarPeriod.IntradayChartBarPeriodParameter1;

        return 0;
    };

    //--------------------------------------------------------------------------
    // Current Time (on last bar only), read once so the header and labels agree
    // Replay time in bar replay, otherwise the system clock in the chart's time zone
    //--------------------------------------------------------------------------
    SCDateTime CurrentDateTime;
    int CurrentTime = 0;
    if (sc.Index == sc.ArraySize - 1)
    {
        CurrentDateTime = GetNowInChartTimeZone();
        CurrentTime = CurrentDateTime.GetTimeInSeconds();
    }

    //--------------------------------------------------------------------------
    // Build Dynamic Header (sc.GraphName) with Session Info (on last bar only)
    //--------------------------------------------------------------------------
    if (sc.Index == sc.ArraySize - 1)
    {
        // Start building the header string with study name
        SCString HeaderText = "Market Schedule";

        // Add replay indicator if in replay mode
        if (sc.IsReplayRunning())
        {
            HeaderText += " [REPLAY]";
        }

        //----------------------------------------------------------------------
        // Clock Section - Military time first, 12-hour with AM/PM in parens
        //----------------------------------------------------------------------
        if (Input_EnableClock.GetYesNo())
        {
            int TimeInSeconds = CurrentTime;
            int Hours = TimeInSeconds / 3600;
            int Minutes = (TimeInSeconds % 3600) / 60;
            int Seconds = TimeInSeconds % 60;

            const char* AmPm = (Hours >= 12) ? "PM" : "AM";
            int DisplayHours = Hours % 12;
            if (DisplayHours == 0)
                DisplayHours = 12;

            const char* TzLabel = Input_ClockTimezoneLabel.GetString();
            if (TzLabel == nullptr || TzLabel[0] == '\0')
                TzLabel = "TZ";

            SCString ClockText;
            ClockText.Format(" | %02d:%02d:%02d %s (%d:%02d:%02d %s)",
                Hours, Minutes, Seconds,
                TzLabel,
                DisplayHours, Minutes, Seconds, AmPm);

            HeaderText += ClockText;
        }

        //----------------------------------------------------------------------
        // Active Sessions Section
        //----------------------------------------------------------------------
        bool SydneyActive = Input_EnableSydneySession.GetYesNo() &&
                           IsWithinSession(CurrentTime, SydneyStart, SydneyEnd);
        bool TokyoActive = Input_EnableTokyoSession.GetYesNo() &&
                          IsWithinSession(CurrentTime, TokyoStart, TokyoEnd);
        bool LondonActive = Input_EnableLondonSession.GetYesNo() &&
                           IsWithinSession(CurrentTime, LondonStart, LondonEnd);
        bool NewYorkActive = Input_EnableNewYorkSession.GetYesNo() &&
                            IsWithinSession(CurrentTime, NewYorkStart, NewYorkEnd);

        // CME events
        bool DayCloseActive = Input_EnableCMESchedule.GetYesNo() &&
                               IsWithinSession(CurrentTime, DayCloseStart, DayCloseEnd);
        bool PostCloseActive = Input_EnableCMESchedule.GetYesNo() &&
                              IsWithinSession(CurrentTime, DayCloseEnd, PostCloseEnd);
        bool MaintenanceActive = Input_EnableCMESchedule.GetYesNo() &&
                              IsWithinSession(CurrentTime, PostCloseEnd, MaintenanceEnd);

        bool AnySessionActive = SydneyActive || TokyoActive || LondonActive || NewYorkActive ||
                               DayCloseActive || PostCloseActive || MaintenanceActive;

        HeaderText += " | Active: ";

        if (!AnySessionActive)
        {
            HeaderText += "None";
        }
        else
        {
            bool FirstActive = true;

            if (SydneyActive)
            {
                if (!FirstActive) HeaderText += ", ";
                SCString SessionText;
                SessionText.Format("Sydney %s - %s (%s left)",
                    FormatTimeOfDay(SydneyStart).GetChars(),
                    FormatTimeOfDay(SydneyEnd).GetChars(),
                    FormatDuration(GetSecondsUntilEnd(CurrentTime, SydneyEnd)).GetChars());
                HeaderText += SessionText;
                FirstActive = false;
            }

            if (TokyoActive)
            {
                if (!FirstActive) HeaderText += ", ";
                SCString SessionText;
                SessionText.Format("Tokyo %s - %s (%s left)",
                    FormatTimeOfDay(TokyoStart).GetChars(),
                    FormatTimeOfDay(TokyoEnd).GetChars(),
                    FormatDuration(GetSecondsUntilEnd(CurrentTime, TokyoEnd)).GetChars());
                HeaderText += SessionText;
                FirstActive = false;
            }

            if (LondonActive)
            {
                if (!FirstActive) HeaderText += ", ";
                SCString SessionText;
                SessionText.Format("London %s - %s (%s left)",
                    FormatTimeOfDay(LondonStart).GetChars(),
                    FormatTimeOfDay(LondonEnd).GetChars(),
                    FormatDuration(GetSecondsUntilEnd(CurrentTime, LondonEnd)).GetChars());
                HeaderText += SessionText;
                FirstActive = false;
            }

            if (NewYorkActive)
            {
                if (!FirstActive) HeaderText += ", ";
                SCString SessionText;
                SessionText.Format("New York %s - %s (%s left)",
                    FormatTimeOfDay(NewYorkStart).GetChars(),
                    FormatTimeOfDay(NewYorkEnd).GetChars(),
                    FormatDuration(GetSecondsUntilEnd(CurrentTime, NewYorkEnd)).GetChars());
                HeaderText += SessionText;
                FirstActive = false;
            }

            if (DayCloseActive)
            {
                if (!FirstActive) HeaderText += ", ";
                int SecsRemaining = GetSecondsUntilEnd(CurrentTime, DayCloseEnd);
                SCString EventText;
                EventText.Format("Day Close %s - %s (%s left)",
                    FormatTimeOfDay(DayCloseStart).GetChars(),
                    FormatTimeOfDay(DayCloseEnd).GetChars(),
                    FormatDuration(SecsRemaining).GetChars());
                HeaderText += EventText;
                FirstActive = false;
            }

            if (PostCloseActive)
            {
                if (!FirstActive) HeaderText += ", ";
                int SecsRemaining = GetSecondsUntilEnd(CurrentTime, PostCloseEnd);
                SCString EventText;
                EventText.Format("Post-Close %s - %s (%s left)",
                    FormatTimeOfDay(DayCloseEnd).GetChars(),
                    FormatTimeOfDay(PostCloseEnd).GetChars(),
                    FormatDuration(SecsRemaining).GetChars());
                HeaderText += EventText;
                FirstActive = false;
            }

            if (MaintenanceActive)
            {
                if (!FirstActive) HeaderText += ", ";
                int SecsRemaining = GetSecondsUntilEnd(CurrentTime, MaintenanceEnd);
                SCString EventText;
                EventText.Format("Maintenance %s - %s (%s left)",
                    FormatTimeOfDay(PostCloseEnd).GetChars(),
                    FormatTimeOfDay(MaintenanceEnd).GetChars(),
                    FormatDuration(SecsRemaining).GetChars());
                HeaderText += EventText;
                FirstActive = false;
            }
        }

        //----------------------------------------------------------------------
        // Next Session Section
        //----------------------------------------------------------------------
        {
            // Structure to hold next session info
            struct NextSessionInfo {
                const char* Name;
                int SecondsUntil;
                int Start;
                int End;
            };

            // Array to hold all potential next sessions
            NextSessionInfo NextSessions[12];
            int NextSessionCount = 0;
            int MinSecondsUntil = 999999;

            // Forex sessions
            if (Input_EnableSydneySession.GetYesNo() && !SydneyActive)
            {
                int SecsUntil = GetSecondsUntilStart(CurrentTime, SydneyStart);
                if (SecsUntil < MinSecondsUntil) MinSecondsUntil = SecsUntil;
                NextSessions[NextSessionCount++] = {"Sydney", SecsUntil, SydneyStart, SydneyEnd};
            }

            if (Input_EnableTokyoSession.GetYesNo() && !TokyoActive)
            {
                int SecsUntil = GetSecondsUntilStart(CurrentTime, TokyoStart);
                if (SecsUntil < MinSecondsUntil) MinSecondsUntil = SecsUntil;
                NextSessions[NextSessionCount++] = {"Tokyo", SecsUntil, TokyoStart, TokyoEnd};
            }

            if (Input_EnableLondonSession.GetYesNo() && !LondonActive)
            {
                int SecsUntil = GetSecondsUntilStart(CurrentTime, LondonStart);
                if (SecsUntil < MinSecondsUntil) MinSecondsUntil = SecsUntil;
                NextSessions[NextSessionCount++] = {"London", SecsUntil, LondonStart, LondonEnd};
            }

            if (Input_EnableNewYorkSession.GetYesNo() && !NewYorkActive)
            {
                int SecsUntil = GetSecondsUntilStart(CurrentTime, NewYorkStart);
                if (SecsUntil < MinSecondsUntil) MinSecondsUntil = SecsUntil;
                NextSessions[NextSessionCount++] = {"New York", SecsUntil, NewYorkStart, NewYorkEnd};
            }

            // CME events
            if (Input_EnableCMESchedule.GetYesNo() && !DayCloseActive)
            {
                int SecsUntil = GetSecondsUntilStart(CurrentTime, DayCloseStart);
                if (SecsUntil < MinSecondsUntil) MinSecondsUntil = SecsUntil;
                NextSessions[NextSessionCount++] = {"Day Close", SecsUntil, DayCloseStart, DayCloseEnd};
            }

            if (Input_EnableCMESchedule.GetYesNo() && !PostCloseActive)
            {
                int SecsUntil = GetSecondsUntilStart(CurrentTime, DayCloseEnd);
                if (SecsUntil < MinSecondsUntil) MinSecondsUntil = SecsUntil;
                NextSessions[NextSessionCount++] = {"Post-Close", SecsUntil, DayCloseEnd, PostCloseEnd};
            }

            if (Input_EnableCMESchedule.GetYesNo() && !MaintenanceActive)
            {
                int SecsUntil = GetSecondsUntilStart(CurrentTime, PostCloseEnd);
                if (SecsUntil < MinSecondsUntil) MinSecondsUntil = SecsUntil;
                NextSessions[NextSessionCount++] = {"Maintenance", SecsUntil, PostCloseEnd, MaintenanceEnd};
            }

            // Display all sessions that share the minimum time
            if (MinSecondsUntil < 999999)
            {
                HeaderText += " | Next: ";
                bool FirstNext = true;

                for (int i = 0; i < NextSessionCount; i++)
                {
                    if (NextSessions[i].SecondsUntil == MinSecondsUntil)
                    {
                        if (!FirstNext) HeaderText += ", ";
                        SCString NextText;
                        NextText.Format("%s %s - %s (in %s)",
                            NextSessions[i].Name,
                            FormatTimeOfDay(NextSessions[i].Start).GetChars(),
                            FormatTimeOfDay(NextSessions[i].End).GetChars(),
                            FormatDuration(NextSessions[i].SecondsUntil).GetChars());
                        HeaderText += NextText;
                        FirstNext = false;
                    }
                }
            }
        }

        //----------------------------------------------------------------------
        // Bar Countdown - Appended to Header
        //----------------------------------------------------------------------
        if (Input_EnableBarCountdown.GetYesNo())
        {
            const int SecondsPerBar = GetSecondsPerBar();

            // Only show countdown for time-based charts
            if (SecondsPerBar > 0)
            {
                SCDateTime BarStartTime = sc.BaseDateTimeIn[sc.ArraySize - 1];

                // The small offset keeps floating-point error from dropping a whole second
                double ElapsedDays = CurrentDateTime.GetAsDouble() - BarStartTime.GetAsDouble();
                int ElapsedSeconds = static_cast<int>(ElapsedDays * 86400.0 + 0.001);

                int RemainingSeconds = SecondsPerBar - ElapsedSeconds;
                if (RemainingSeconds < 0)
                    RemainingSeconds = 0;
                if (RemainingSeconds > SecondsPerBar)
                    RemainingSeconds = SecondsPerBar;

                int CountdownHours = RemainingSeconds / 3600;
                int CountdownMinutes = (RemainingSeconds % 3600) / 60;
                int CountdownSecs = RemainingSeconds % 60;

                SCString CountdownText;
                if (CountdownHours > 0)
                {
                    CountdownText.Format(" | Bar: %d:%02d:%02d", CountdownHours, CountdownMinutes, CountdownSecs);
                }
                else if (CountdownMinutes > 0)
                {
                    CountdownText.Format(" | Bar: %d:%02d", CountdownMinutes, CountdownSecs);
                }
                else
                {
                    CountdownText.Format(" | Bar: %ds", CountdownSecs);
                }

                HeaderText += CountdownText;
            }
        }

        // Set the dynamic header
        sc.GraphName = HeaderText;
    }

    //--------------------------------------------------------------------------
    // Y-Level Constants for Session Bands
    //--------------------------------------------------------------------------
    // Sessions (bottom to top)
    const float SYDNEY_BOTTOM = 1.0f;
    const float SYDNEY_TOP = 2.0f;
    const float TOKYO_BOTTOM = 2.0f;
    const float TOKYO_TOP = 3.0f;
    const float LONDON_BOTTOM = 3.0f;
    const float LONDON_TOP = 4.0f;
    const float NEWYORK_BOTTOM = 4.0f;
    const float NEWYORK_TOP = 5.0f;

    // Gap at level 5-6 separates trading sessions from CME schedule

    // CME Schedule (upper section, top to bottom: Day Close, Post-Close, Maintenance)
    const float MAINTENANCE_BOTTOM = 6.0f;
    const float MAINTENANCE_TOP = 7.0f;
    const float POSTCLOSE_BOTTOM = 7.0f;
    const float POSTCLOSE_TOP = 8.0f;
    const float DAYCLOSE_BOTTOM = 8.0f;
    const float DAYCLOSE_TOP = 9.0f;

    //--------------------------------------------------------------------------
    // Get Current Bar Time
    //--------------------------------------------------------------------------
    int BarTime = sc.BaseDateTimeIn[sc.Index].GetTimeInSeconds();

    //--------------------------------------------------------------------------
    // Render Sydney Session Band
    //--------------------------------------------------------------------------
    if (Input_EnableSydneySession.GetYesNo() && IsWithinSession(BarTime, SydneyStart, SydneyEnd))
    {
        Subgraph_SydneyTop[sc.Index] = SYDNEY_TOP;
        Subgraph_SydneyBottom[sc.Index] = SYDNEY_BOTTOM;
    }
    else
    {
        // Hide the band by setting TOP = BOTTOM (zero-height rectangle)
        Subgraph_SydneyTop[sc.Index] = SYDNEY_BOTTOM;
        Subgraph_SydneyBottom[sc.Index] = SYDNEY_BOTTOM;
    }

    //--------------------------------------------------------------------------
    // Render Tokyo Session Band
    //--------------------------------------------------------------------------
    if (Input_EnableTokyoSession.GetYesNo() && IsWithinSession(BarTime, TokyoStart, TokyoEnd))
    {
        Subgraph_TokyoTop[sc.Index] = TOKYO_TOP;
        Subgraph_TokyoBottom[sc.Index] = TOKYO_BOTTOM;
    }
    else
    {
        Subgraph_TokyoTop[sc.Index] = TOKYO_BOTTOM;
        Subgraph_TokyoBottom[sc.Index] = TOKYO_BOTTOM;
    }

    //--------------------------------------------------------------------------
    // Render London Session Band
    //--------------------------------------------------------------------------
    if (Input_EnableLondonSession.GetYesNo() && IsWithinSession(BarTime, LondonStart, LondonEnd))
    {
        Subgraph_LondonTop[sc.Index] = LONDON_TOP;
        Subgraph_LondonBottom[sc.Index] = LONDON_BOTTOM;
    }
    else
    {
        Subgraph_LondonTop[sc.Index] = LONDON_BOTTOM;
        Subgraph_LondonBottom[sc.Index] = LONDON_BOTTOM;
    }

    //--------------------------------------------------------------------------
    // Render New York Session Band
    //--------------------------------------------------------------------------
    if (Input_EnableNewYorkSession.GetYesNo() && IsWithinSession(BarTime, NewYorkStart, NewYorkEnd))
    {
        Subgraph_NewYorkTop[sc.Index] = NEWYORK_TOP;
        Subgraph_NewYorkBottom[sc.Index] = NEWYORK_BOTTOM;
    }
    else
    {
        Subgraph_NewYorkTop[sc.Index] = NEWYORK_BOTTOM;
        Subgraph_NewYorkBottom[sc.Index] = NEWYORK_BOTTOM;
    }

    //--------------------------------------------------------------------------
    // Render CME Schedule Bands
    // Bars print through Day Close and Post-Close, so those bands follow bar time.
    // The market is closed during Maintenance and no bars print, so that band is
    // also drawn on the last bar before it.
    //--------------------------------------------------------------------------
    if (Input_EnableCMESchedule.GetYesNo())
    {
        // True when this bar is the last one before the next Maintenance window starts
        auto IsLastBarBeforeMaintenance = [&]() -> bool
        {
            // A window whose start equals its end never opens
            if (PostCloseEnd == MaintenanceEnd)
                return false;

            SCDateTime BarDateTime = sc.BaseDateTimeIn[sc.Index];

            // Next start of the window at or after this bar, using full dates so a
            // window that starts at or just after midnight is still found
            SCDateTime WindowStart(BarDateTime.GetDate(), PostCloseEnd);
            if (BarTime >= PostCloseEnd)
                WindowStart.AddDays(1);

            if (sc.Index < sc.ArraySize - 1)
            {
                // A later bar at the window start is inside the window itself
                if (!(sc.BaseDateTimeIn[sc.Index + 1] > WindowStart))
                    return false;

                // On time-based bars, allow up to 15 quiet minutes before the break,
                // since bars with no trades are skipped, but not a gap that opens
                // well before it, such as the end of a day-session chart
                const int SecondsPerBar = GetSecondsPerBar();
                if (SecondsPerBar > 0)
                {
                    SCDateTime Cutoff = BarDateTime;
                    Cutoff.AddSeconds(SecondsPerBar);
                    Cutoff.AddMinutes(15);
                    if (Cutoff < WindowStart)
                        return false;
                }
                return true;
            }

            // Live last bar: mark it once it runs up to the window. Tick, volume and
            // range bars have no fixed length, so they wait for the next bar
            const int SecondsPerBar = GetSecondsPerBar();
            if (SecondsPerBar <= 0)
                return false;

            SCDateTime BarEnd = BarDateTime;
            BarEnd.AddSeconds(SecondsPerBar);
            return BarEnd >= WindowStart;
        };

        // Day Close (DayCloseStart to DayCloseEnd)
        if (IsWithinSession(BarTime, DayCloseStart, DayCloseEnd))
        {
            Subgraph_DayCloseTop[sc.Index] = DAYCLOSE_TOP;
            Subgraph_DayCloseBottom[sc.Index] = DAYCLOSE_BOTTOM;
        }
        else
        {
            Subgraph_DayCloseTop[sc.Index] = DAYCLOSE_BOTTOM;
            Subgraph_DayCloseBottom[sc.Index] = DAYCLOSE_BOTTOM;
        }

        // Post-Close (DayCloseEnd to PostCloseEnd)
        if (IsWithinSession(BarTime, DayCloseEnd, PostCloseEnd))
        {
            Subgraph_PostCloseTop[sc.Index] = POSTCLOSE_TOP;
            Subgraph_PostCloseBottom[sc.Index] = POSTCLOSE_BOTTOM;
        }
        else
        {
            Subgraph_PostCloseTop[sc.Index] = POSTCLOSE_BOTTOM;
            Subgraph_PostCloseBottom[sc.Index] = POSTCLOSE_BOTTOM;
        }

        // Maintenance (PostCloseEnd to MaintenanceEnd), or the last bar before it
        if (IsWithinSession(BarTime, PostCloseEnd, MaintenanceEnd) ||
            IsLastBarBeforeMaintenance())
        {
            Subgraph_MaintenanceTop[sc.Index] = MAINTENANCE_TOP;
            Subgraph_MaintenanceBottom[sc.Index] = MAINTENANCE_BOTTOM;
        }
        else
        {
            Subgraph_MaintenanceTop[sc.Index] = MAINTENANCE_BOTTOM;
            Subgraph_MaintenanceBottom[sc.Index] = MAINTENANCE_BOTTOM;
        }
    }
    else
    {
        // CME Schedule disabled - hide all CME bands
        Subgraph_DayCloseTop[sc.Index] = DAYCLOSE_BOTTOM;
        Subgraph_DayCloseBottom[sc.Index] = DAYCLOSE_BOTTOM;
        Subgraph_PostCloseTop[sc.Index] = POSTCLOSE_BOTTOM;
        Subgraph_PostCloseBottom[sc.Index] = POSTCLOSE_BOTTOM;
        Subgraph_MaintenanceTop[sc.Index] = MAINTENANCE_BOTTOM;
        Subgraph_MaintenanceBottom[sc.Index] = MAINTENANCE_BOTTOM;
    }

    //--------------------------------------------------------------------------
    // Draw Static Session Labels with Dynamic Time Info (Pinned to Left Side)
    // Labels are white for visibility across all ribbon colors
    //--------------------------------------------------------------------------
    if (Input_ShowLabels.GetYesNo() && sc.Index == sc.ArraySize - 1)
    {
        // Get the first visible bar's datetime for label positioning on left edge
        int FirstVisibleBar = sc.IndexOfFirstVisibleBar;
        if (FirstVisibleBar < 0 || FirstVisibleBar >= sc.ArraySize)
            FirstVisibleBar = 0;

        SCDateTime LabelDateTime = sc.BaseDateTimeIn[FirstVisibleBar];

        // Line numbers for the label drawings, unique per study instance on the chart
        const int LabelLineBase = 49000 + sc.StudyGraphInstanceID * 10;

        // Helper lambda to draw a label with dynamic time info
        auto DrawLabelWithTime = [&](const char* SessionName, float YMiddle, int LineOffset,
                                     bool IsEnabled, int SessionStart, int SessionEnd) -> void
        {
            if (!IsEnabled)
                return;

            bool InSession = IsWithinSession(CurrentTime, SessionStart, SessionEnd);
            SCString LabelText;

            if (InSession)
            {
                int SecondsRemaining = GetSecondsUntilEnd(CurrentTime, SessionEnd);
                SCString Duration = FormatDuration(SecondsRemaining);
                LabelText.Format("%s (%s left)", SessionName, Duration.GetChars());
            }
            else
            {
                int SecondsUntil = GetSecondsUntilStart(CurrentTime, SessionStart);
                SCString Duration = FormatDuration(SecondsUntil);
                LabelText.Format("%s (in %s)", SessionName, Duration.GetChars());
            }

            s_UseTool Tool;
            Tool.Clear();
            Tool.ChartNumber = sc.ChartNumber;
            Tool.DrawingType = DRAWING_TEXT;
            Tool.BeginDateTime = LabelDateTime;
            Tool.BeginValue = YMiddle;
            Tool.Color = RGB(255, 255, 255);  // White for visibility
            Tool.FontSize = 9;
            Tool.FontBold = true;
            Tool.Text = LabelText;
            Tool.TextAlignment = DT_LEFT | DT_VCENTER;
            Tool.AddMethod = UTAM_ADD_OR_ADJUST;
            Tool.LineNumber = LabelLineBase + LineOffset;
            Tool.Region = sc.GraphRegion;

            sc.UseTool(Tool);
        };

        // Draw session labels with dynamic time info
        DrawLabelWithTime("Sydney", (SYDNEY_TOP + SYDNEY_BOTTOM) / 2.0f, 0,
                          Input_EnableSydneySession.GetYesNo(), SydneyStart, SydneyEnd);
        DrawLabelWithTime("Tokyo", (TOKYO_TOP + TOKYO_BOTTOM) / 2.0f, 1,
                          Input_EnableTokyoSession.GetYesNo(), TokyoStart, TokyoEnd);
        DrawLabelWithTime("London", (LONDON_TOP + LONDON_BOTTOM) / 2.0f, 2,
                          Input_EnableLondonSession.GetYesNo(), LondonStart, LondonEnd);
        DrawLabelWithTime("New York", (NEWYORK_TOP + NEWYORK_BOTTOM) / 2.0f, 3,
                          Input_EnableNewYorkSession.GetYesNo(), NewYorkStart, NewYorkEnd);

        // Draw CME schedule labels with dynamic time info
        if (Input_EnableCMESchedule.GetYesNo())
        {
            DrawLabelWithTime("Day Close", (DAYCLOSE_TOP + DAYCLOSE_BOTTOM) / 2.0f, 4,
                              true, DayCloseStart, DayCloseEnd);
            DrawLabelWithTime("Post-Close", (POSTCLOSE_TOP + POSTCLOSE_BOTTOM) / 2.0f, 5,
                              true, DayCloseEnd, PostCloseEnd);
            DrawLabelWithTime("Maintenance", (MAINTENANCE_TOP + MAINTENANCE_BOTTOM) / 2.0f, 6,
                              true, PostCloseEnd, MaintenanceEnd);
        }
    }
}
