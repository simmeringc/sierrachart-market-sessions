// CS-Market-Schedule.cpp
// Market Schedule Indicator
//
// Version: 1.0.0
//
// This indicator displays trading sessions and market schedule information in its own
// dedicated chart region. It visualizes the current trading session (Sydney, Tokyo,
// London, New York), historical sessions extending back through all available chart
// bars, and projects sessions 24 hours into the future.
//
// Trading Sessions (defaults in Mountain Time):
// - Sydney Session: 3:00 PM - 12:00 AM MT (crosses midnight)
// - Tokyo Session: 5:00 PM - 2:00 AM MT (crosses midnight)
// - London Session: 1:00 AM - 10:00 AM MT
// - New York Session: 6:00 AM - 3:00 PM MT
//
// CME Schedule Events:
// - Settlement Halt: 2:15 PM - 2:30 PM MT (CME: 3:15-3:30 PM CT)
// - Post-Close: 2:30 PM - 3:00 PM MT (CME: 3:30-4:00 PM CT)
// - Overnight Pause: 3:00 PM - 4:00 PM MT (CME: 4:00-5:00 PM CT)
//
// The indicator presents this information as colored horizontal bands, with each
// session type having a distinct color for easy visual identification.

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

    // Settlement Halt (Y-level 6-7)
    SCSubgraphRef Subgraph_SettlementTop = sc.Subgraph[8];
    SCSubgraphRef Subgraph_SettlementBottom = sc.Subgraph[9];

    // Post-Close (Y-level 7-8)
    SCSubgraphRef Subgraph_PostCloseTop = sc.Subgraph[10];
    SCSubgraphRef Subgraph_PostCloseBottom = sc.Subgraph[11];

    // Overnight Pause (Y-level 8-9)
    SCSubgraphRef Subgraph_OvernightTop = sc.Subgraph[12];
    SCSubgraphRef Subgraph_OvernightBottom = sc.Subgraph[13];

    // Weekend Close (Y-level 5-6) - Red ribbon on Friday after market close
    SCSubgraphRef Subgraph_WeekendCloseTop = sc.Subgraph[14];
    SCSubgraphRef Subgraph_WeekendCloseBottom = sc.Subgraph[15];

    // Weekend Open (Y-level 0-1) - Green ribbon on Sunday when market opens
    SCSubgraphRef Subgraph_WeekendOpenTop = sc.Subgraph[16];
    SCSubgraphRef Subgraph_WeekendOpenBottom = sc.Subgraph[17];

    //--------------------------------------------------------------------------
    // Input References - Session Enable/Disable
    //--------------------------------------------------------------------------
    SCInputRef Input_EnableSydneySession = sc.Input[0];
    SCInputRef Input_EnableTokyoSession = sc.Input[1];
    SCInputRef Input_EnableLondonSession = sc.Input[2];
    SCInputRef Input_EnableNewYorkSession = sc.Input[3];
    SCInputRef Input_EnableCMESchedule = sc.Input[4];
    SCInputRef Input_EnableWeekendMarkers = sc.Input[34];

    //--------------------------------------------------------------------------
    // Input References - Session Times
    //--------------------------------------------------------------------------
    SCInputRef Input_SydneyStart = sc.Input[5];
    SCInputRef Input_SydneyEnd = sc.Input[6];
    SCInputRef Input_TokyoStart = sc.Input[7];
    SCInputRef Input_TokyoEnd = sc.Input[8];
    SCInputRef Input_LondonStart = sc.Input[9];
    SCInputRef Input_LondonEnd = sc.Input[10];
    SCInputRef Input_NewYorkStart = sc.Input[11];
    SCInputRef Input_NewYorkEnd = sc.Input[12];

    //--------------------------------------------------------------------------
    // Input References - CME Schedule Times
    //--------------------------------------------------------------------------
    SCInputRef Input_SettlementHaltStart = sc.Input[13];
    SCInputRef Input_SettlementHaltEnd = sc.Input[14];
    SCInputRef Input_PostCloseEnd = sc.Input[15];
    SCInputRef Input_OvernightPauseEnd = sc.Input[16];

    //--------------------------------------------------------------------------
    // Input References - Weekend Times
    //--------------------------------------------------------------------------
    SCInputRef Input_WeekendStartTime = sc.Input[37];
    SCInputRef Input_WeekendEndTime = sc.Input[38];

    //--------------------------------------------------------------------------
    // Input References - Colors
    //--------------------------------------------------------------------------
    SCInputRef Input_SydneyColor = sc.Input[17];
    SCInputRef Input_TokyoColor = sc.Input[18];
    SCInputRef Input_LondonColor = sc.Input[19];
    SCInputRef Input_NewYorkColor = sc.Input[20];
    SCInputRef Input_SettlementColor = sc.Input[21];
    SCInputRef Input_PostCloseColor = sc.Input[22];
    SCInputRef Input_OvernightColor = sc.Input[23];
    SCInputRef Input_WeekendCloseColor = sc.Input[35];
    SCInputRef Input_WeekendOpenColor = sc.Input[36];

    //--------------------------------------------------------------------------
    // Input References - Display Options
    //--------------------------------------------------------------------------
    SCInputRef Input_EnableProjection = sc.Input[24];
    SCInputRef Input_ProjectionHours = sc.Input[25];
    SCInputRef Input_ShowLabels = sc.Input[26];
    // Note: Labels are displayed in white for visibility across all ribbon colors

    //--------------------------------------------------------------------------
    // Input References - Clock Settings
    //--------------------------------------------------------------------------
    SCInputRef Input_EnableClock = sc.Input[27];
    SCInputRef Input_ClockTimezoneLabel = sc.Input[28];
    SCInputRef Input_ClockTextColor = sc.Input[29];
    SCInputRef Input_ClockBackgroundColor = sc.Input[30];

    //--------------------------------------------------------------------------
    // Input References - Bar Countdown Settings
    //--------------------------------------------------------------------------
    SCInputRef Input_EnableBarCountdown = sc.Input[31];

    //--------------------------------------------------------------------------
    // SetDefaults Block
    //--------------------------------------------------------------------------
    if (sc.SetDefaults)
    {
        sc.GraphName = "Market Schedule";
        sc.StudyDescription =
            "Displays trading sessions and market schedule information in a dedicated chart region. "
            "Shows Sydney, Tokyo, London, and New York trading sessions as colored horizontal bands, "
            "plus CME schedule events (Settlement Halt, Post-Close, Overnight Pause). "
            "All times default to Mountain Time (MT) to match CME futures trading. "
            "Adjust times as needed for your local timezone or chart settings. "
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
        // Subgraph Configuration - Settlement Halt
        //----------------------------------------------------------------------
        Subgraph_SettlementTop.Name = "Settlement Halt Top";
        Subgraph_SettlementTop.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_TOP;
        Subgraph_SettlementTop.PrimaryColor = RGB(255, 180, 0);  // Warning Amber
        Subgraph_SettlementTop.DrawZeros = false;

        Subgraph_SettlementBottom.Name = "Settlement Halt Bottom";
        Subgraph_SettlementBottom.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_BOTTOM;
        Subgraph_SettlementBottom.PrimaryColor = RGB(255, 180, 0);
        Subgraph_SettlementBottom.DrawZeros = false;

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
        // Subgraph Configuration - Overnight Pause
        //----------------------------------------------------------------------
        Subgraph_OvernightTop.Name = "Overnight Pause Top";
        Subgraph_OvernightTop.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_TOP;
        Subgraph_OvernightTop.PrimaryColor = RGB(60, 60, 80);  // Dark Slate Blue
        Subgraph_OvernightTop.DrawZeros = false;

        Subgraph_OvernightBottom.Name = "Overnight Pause Bottom";
        Subgraph_OvernightBottom.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_BOTTOM;
        Subgraph_OvernightBottom.PrimaryColor = RGB(60, 60, 80);
        Subgraph_OvernightBottom.DrawZeros = false;

        //----------------------------------------------------------------------
        // Subgraph Configuration - Weekend Close
        //----------------------------------------------------------------------
        Subgraph_WeekendCloseTop.Name = "Weekend Close Top";
        Subgraph_WeekendCloseTop.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_TOP;
        Subgraph_WeekendCloseTop.PrimaryColor = RGB(180, 40, 40);  // Red
        Subgraph_WeekendCloseTop.DrawZeros = false;

        Subgraph_WeekendCloseBottom.Name = "Weekend Close Bottom";
        Subgraph_WeekendCloseBottom.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_BOTTOM;
        Subgraph_WeekendCloseBottom.PrimaryColor = RGB(180, 40, 40);
        Subgraph_WeekendCloseBottom.DrawZeros = false;

        //----------------------------------------------------------------------
        // Subgraph Configuration - Weekend Open
        //----------------------------------------------------------------------
        Subgraph_WeekendOpenTop.Name = "Weekend Open Top";
        Subgraph_WeekendOpenTop.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_TOP;
        Subgraph_WeekendOpenTop.PrimaryColor = RGB(40, 180, 40);  // Green
        Subgraph_WeekendOpenTop.DrawZeros = false;

        Subgraph_WeekendOpenBottom.Name = "Weekend Open Bottom";
        Subgraph_WeekendOpenBottom.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_BOTTOM;
        Subgraph_WeekendOpenBottom.PrimaryColor = RGB(40, 180, 40);
        Subgraph_WeekendOpenBottom.DrawZeros = false;

        //----------------------------------------------------------------------
        // Input Configuration - Session Enable/Disable
        //----------------------------------------------------------------------
        Input_EnableSydneySession.Name = "Enable Sydney Session";
        Input_EnableSydneySession.SetYesNo(true);
        Input_EnableSydneySession.SetDescription("Show Sydney session band. Quiet session, often start of week (Sunday afternoon MT).");

        Input_EnableTokyoSession.Name = "Enable Tokyo Session";
        Input_EnableTokyoSession.SetYesNo(true);
        Input_EnableTokyoSession.SetDescription("Show Tokyo (Asian) session band. Consolidation session, overnight highs/lows often set here.");

        Input_EnableLondonSession.Name = "Enable London Session";
        Input_EnableLondonSession.SetYesNo(true);
        Input_EnableLondonSession.SetDescription("Show London (European) session band. Breakout session, early morning trend often begins here.");

        Input_EnableNewYorkSession.Name = "Enable New York Session";
        Input_EnableNewYorkSession.SetYesNo(true);
        Input_EnableNewYorkSession.SetDescription("Show New York (North American) session band. Primary US trading session.");

        Input_EnableCMESchedule.Name = "Enable CME Schedule Display";
        Input_EnableCMESchedule.SetYesNo(true);
        Input_EnableCMESchedule.SetDescription("Show CME halt periods: Settlement Halt, Post-Close, and Overnight Pause.");

        Input_EnableWeekendMarkers.Name = "Enable Weekend Markers";
        Input_EnableWeekendMarkers.SetYesNo(true);
        Input_EnableWeekendMarkers.SetDescription("Show Weekend Close (Friday) and Weekend Open (Sunday) markers.");

        //----------------------------------------------------------------------
        // Input Configuration - Session Times (defaults in Mountain Time)
        //----------------------------------------------------------------------
        Input_SydneyStart.Name = "Sydney Start Time";
        Input_SydneyStart.SetTime(HMS_TIME(15, 0, 0));  // 3:00 PM MT
        Input_SydneyStart.SetDescription("Sydney session start. Default: 3:00 PM MT. Crosses midnight to end time.");

        Input_SydneyEnd.Name = "Sydney End Time";
        Input_SydneyEnd.SetTime(HMS_TIME(0, 0, 0));  // 12:00 AM MT (midnight)
        Input_SydneyEnd.SetDescription("Sydney session end. Default: 12:00 AM MT (midnight).");

        Input_TokyoStart.Name = "Tokyo Start Time";
        Input_TokyoStart.SetTime(HMS_TIME(17, 0, 0));  // 5:00 PM MT
        Input_TokyoStart.SetDescription("Tokyo session start. Default: 5:00 PM MT. Crosses midnight.");

        Input_TokyoEnd.Name = "Tokyo End Time";
        Input_TokyoEnd.SetTime(HMS_TIME(2, 0, 0));  // 2:00 AM MT
        Input_TokyoEnd.SetDescription("Tokyo session end. Default: 2:00 AM MT.");

        Input_LondonStart.Name = "London Start Time";
        Input_LondonStart.SetTime(HMS_TIME(1, 0, 0));  // 1:00 AM MT
        Input_LondonStart.SetDescription("London session start. Default: 1:00 AM MT.");

        Input_LondonEnd.Name = "London End Time";
        Input_LondonEnd.SetTime(HMS_TIME(10, 0, 0));  // 10:00 AM MT
        Input_LondonEnd.SetDescription("London session end. Default: 10:00 AM MT.");

        Input_NewYorkStart.Name = "New York Start Time";
        Input_NewYorkStart.SetTime(HMS_TIME(6, 0, 0));  // 6:00 AM MT
        Input_NewYorkStart.SetDescription("New York session start. Default: 6:00 AM MT.");

        Input_NewYorkEnd.Name = "New York End Time";
        Input_NewYorkEnd.SetTime(HMS_TIME(15, 0, 0));  // 3:00 PM MT
        Input_NewYorkEnd.SetDescription("New York session end. Default: 3:00 PM MT.");

        //----------------------------------------------------------------------
        // Input Configuration - CME Schedule Times
        //----------------------------------------------------------------------
        Input_SettlementHaltStart.Name = "Settlement Halt Start";
        Input_SettlementHaltStart.SetTime(HMS_TIME(14, 15, 0));  // 2:15 PM MT
        Input_SettlementHaltStart.SetDescription("CME Settlement halt start. Default: 2:15 PM MT (CME: 3:15 PM CT).");

        Input_SettlementHaltEnd.Name = "Settlement Halt End / Post-Close Start";
        Input_SettlementHaltEnd.SetTime(HMS_TIME(14, 30, 0));  // 2:30 PM MT
        Input_SettlementHaltEnd.SetDescription("Settlement halt end, Post-Close start. Default: 2:30 PM MT (CME: 3:30 PM CT).");

        Input_PostCloseEnd.Name = "Post-Close End / Overnight Start";
        Input_PostCloseEnd.SetTime(HMS_TIME(15, 0, 0));  // 3:00 PM MT
        Input_PostCloseEnd.SetDescription("Post-Close end, Overnight pause start. Default: 3:00 PM MT (CME: 4:00 PM CT).");

        Input_OvernightPauseEnd.Name = "Overnight Pause End";
        Input_OvernightPauseEnd.SetTime(HMS_TIME(16, 0, 0));  // 4:00 PM MT
        Input_OvernightPauseEnd.SetDescription("Overnight pause end, market reopens. Default: 4:00 PM MT (CME: 5:00 PM CT).");

        //----------------------------------------------------------------------
        // Input Configuration - Weekend Times
        //----------------------------------------------------------------------
        Input_WeekendStartTime.Name = "Weekend Start Time (Friday Close)";
        Input_WeekendStartTime.SetTime(HMS_TIME(15, 0, 0));  // 3:00 PM MT (4:00 PM CT)
        Input_WeekendStartTime.SetDescription("Time when weekend begins (Friday market close). Default: 3:00 PM MT (CME: 4:00 PM CT).");

        Input_WeekendEndTime.Name = "Weekend End Time (Sunday Open)";
        Input_WeekendEndTime.SetTime(HMS_TIME(16, 0, 0));  // 4:00 PM MT (5:00 PM CT)
        Input_WeekendEndTime.SetDescription("Time when weekend ends (Sunday market open). Default: 4:00 PM MT (CME: 5:00 PM CT).");

        //----------------------------------------------------------------------
        // Input Configuration - Colors
        //----------------------------------------------------------------------
        Input_SydneyColor.Name = "Sydney Session Color";
        Input_SydneyColor.SetColor(RGB(255, 140, 90));  // Warm Coral/Sunset - represents Australian sunrise
        Input_SydneyColor.SetDescription("Color for Sydney session band. Default: Warm coral (sunrise/outback).");

        Input_TokyoColor.Name = "Tokyo Session Color";
        Input_TokyoColor.SetColor(RGB(220, 80, 120));  // Cherry Blossom Pink - represents Japan
        Input_TokyoColor.SetDescription("Color for Tokyo session band. Default: Cherry blossom pink.");

        Input_LondonColor.Name = "London Session Color";
        Input_LondonColor.SetColor(RGB(70, 130, 180));  // Steel Blue - represents British finance
        Input_LondonColor.SetDescription("Color for London session band. Default: Steel blue (British finance).");

        Input_NewYorkColor.Name = "New York Session Color";
        Input_NewYorkColor.SetColor(RGB(60, 140, 60));  // Wall Street Green - represents US markets
        Input_NewYorkColor.SetDescription("Color for New York session band. Default: Wall Street green.");

        Input_SettlementColor.Name = "Settlement Halt Color";
        Input_SettlementColor.SetColor(RGB(255, 180, 0));  // Amber/Warning Yellow - caution
        Input_SettlementColor.SetDescription("Color for Settlement Halt band. Default: Warning amber.");

        Input_PostCloseColor.Name = "Post-Close Color";
        Input_PostCloseColor.SetColor(RGB(200, 120, 50));  // Muted Orange/Bronze - winding down
        Input_PostCloseColor.SetDescription("Color for Post-Close band. Default: Bronze (winding down).");

        Input_OvernightColor.Name = "Overnight Pause Color";
        Input_OvernightColor.SetColor(RGB(60, 60, 80));  // Dark Slate Blue - night/closed
        Input_OvernightColor.SetDescription("Color for Overnight Pause band. Default: Dark slate (night).");

        Input_WeekendCloseColor.Name = "Weekend Close Color";
        Input_WeekendCloseColor.SetColor(RGB(180, 40, 40));  // Red - market closed
        Input_WeekendCloseColor.SetDescription("Color for Weekend Close band (Friday). Default: Red.");

        Input_WeekendOpenColor.Name = "Weekend Open Color";
        Input_WeekendOpenColor.SetColor(RGB(40, 180, 40));  // Green - market opening
        Input_WeekendOpenColor.SetDescription("Color for Weekend Open band (Sunday). Default: Green.");

        //----------------------------------------------------------------------
        // Input Configuration - Display Options
        //----------------------------------------------------------------------
        Input_EnableProjection.Name = "Enable Future Projection";
        Input_EnableProjection.SetYesNo(true);
        Input_EnableProjection.SetDescription("Project future sessions using drawing tools.");

        Input_ProjectionHours.Name = "Projection Hours Ahead";
        Input_ProjectionHours.SetInt(24);
        Input_ProjectionHours.SetIntLimits(1, 72);
        Input_ProjectionHours.SetDescription("Number of hours to project sessions into the future.");

        Input_ShowLabels.Name = "Show Session Labels";
        Input_ShowLabels.SetYesNo(true);
        Input_ShowLabels.SetDescription("Display text labels on the left side of each session band for easy identification.");

        // Note: Labels are white for visibility across all ribbon colors

        //----------------------------------------------------------------------
        // Input Configuration - Clock Settings
        //----------------------------------------------------------------------
        Input_EnableClock.Name = "Enable Clock Display";
        Input_EnableClock.SetYesNo(true);
        Input_EnableClock.SetDescription("Show a real-time clock in the header.");

        Input_ClockTimezoneLabel.Name = "Clock Timezone Label";
        Input_ClockTimezoneLabel.SetString("MST");
        Input_ClockTimezoneLabel.SetDescription("Timezone abbreviation to display (e.g., MST, EST, CST, PST, UTC).");

        Input_ClockTextColor.Name = "Clock Text Color";
        Input_ClockTextColor.SetColor(RGB(0, 0, 0));  // Black
        Input_ClockTextColor.SetDescription("Color for clock text.");

        Input_ClockBackgroundColor.Name = "Clock Background Color";
        Input_ClockBackgroundColor.SetColor(RGB(255, 255, 255));  // White
        Input_ClockBackgroundColor.SetDescription("Background color for clock display.");

        //----------------------------------------------------------------------
        // Input Configuration - Bar Countdown Settings
        //----------------------------------------------------------------------
        Input_EnableBarCountdown.Name = "Enable Bar Countdown";
        Input_EnableBarCountdown.SetYesNo(true);
        Input_EnableBarCountdown.SetDescription("Show countdown to bar close at the end of the header.");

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
    Subgraph_SettlementTop.PrimaryColor = Input_SettlementColor.GetColor();
    Subgraph_SettlementBottom.PrimaryColor = Input_SettlementColor.GetColor();
    Subgraph_PostCloseTop.PrimaryColor = Input_PostCloseColor.GetColor();
    Subgraph_PostCloseBottom.PrimaryColor = Input_PostCloseColor.GetColor();
    Subgraph_OvernightTop.PrimaryColor = Input_OvernightColor.GetColor();
    Subgraph_OvernightBottom.PrimaryColor = Input_OvernightColor.GetColor();
    Subgraph_WeekendCloseTop.PrimaryColor = Input_WeekendCloseColor.GetColor();
    Subgraph_WeekendCloseBottom.PrimaryColor = Input_WeekendCloseColor.GetColor();
    Subgraph_WeekendOpenTop.PrimaryColor = Input_WeekendOpenColor.GetColor();
    Subgraph_WeekendOpenBottom.PrimaryColor = Input_WeekendOpenColor.GetColor();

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
    int SettlementHaltStart = Input_SettlementHaltStart.GetTime();
    int SettlementHaltEnd = Input_SettlementHaltEnd.GetTime();
    int PostCloseEnd = Input_PostCloseEnd.GetTime();
    int OvernightPauseEnd = Input_OvernightPauseEnd.GetTime();

    // Weekend times
    int WeekendStartTime = Input_WeekendStartTime.GetTime();
    int WeekendEndTime = Input_WeekendEndTime.GetTime();

    //--------------------------------------------------------------------------
    // Helper Lambda: Check if time is within a session (handles midnight crossing)
    //--------------------------------------------------------------------------
    auto IsWithinSession = [](int BarTime, int SessionStart, int SessionEnd) -> bool
    {
        if (SessionStart > SessionEnd)
        {
            // Session crosses midnight (e.g., 5PM to 2AM)
            return (BarTime >= SessionStart || BarTime <= SessionEnd);
        }
        else
        {
            // Normal session (e.g., 6AM to 3PM)
            return (BarTime >= SessionStart && BarTime <= SessionEnd);
        }
    };

    //--------------------------------------------------------------------------
    // Helper Lambda: Format time in seconds to "H:MM AM/PM" format
    //--------------------------------------------------------------------------
    auto FormatTimeOfDay = [](int TimeInSeconds) -> SCString
    {
        int Hours = TimeInSeconds / 3600;
        int Minutes = (TimeInSeconds % 3600) / 60;

        const char* AmPm = (Hours >= 12) ? "PM" : "AM";
        int DisplayHours = Hours % 12;
        if (DisplayHours == 0)
            DisplayHours = 12;

        SCString Result;
        Result.Format("%d:%02d %s", DisplayHours, Minutes, AmPm);
        return Result;
    };

    //--------------------------------------------------------------------------
    // Build Dynamic Header (sc.GraphName) with Session Info (on last bar only)
    //--------------------------------------------------------------------------
    if (sc.Index == sc.ArraySize - 1)
    {
        int CurrentTime = sc.BaseDateTimeIn[sc.Index].GetTimeInSeconds();

        // Helper to calculate time remaining until session end
        auto GetSecondsUntilEnd = [](int CurrentTime, int SessionEnd) -> int
        {
            if (SessionEnd > CurrentTime)
            {
                return SessionEnd - CurrentTime;
            }
            else
            {
                // Session end is tomorrow (crosses midnight)
                return (86400 - CurrentTime) + SessionEnd;
            }
        };

        // Helper to format remaining time as H:MM:SS or M:SS
        auto FormatRemaining = [](int Seconds) -> SCString
        {
            int Hours = Seconds / 3600;
            int Minutes = (Seconds % 3600) / 60;
            int Secs = Seconds % 60;

            SCString Result;
            if (Hours > 0)
            {
                Result.Format("%d:%02d:%02d", Hours, Minutes, Secs);
            }
            else
            {
                Result.Format("%d:%02d", Minutes, Secs);
            }
            return Result;
        };

        // Helper to calculate seconds until a session starts
        auto GetSecondsUntilStart = [](int CurrentTime, int SessionStart) -> int
        {
            if (SessionStart > CurrentTime)
            {
                return SessionStart - CurrentTime;
            }
            else
            {
                // Session start is tomorrow
                return (86400 - CurrentTime) + SessionStart;
            }
        };

        // Start building the header string with study name
        SCString HeaderText = "Market Schedule";

        //----------------------------------------------------------------------
        // Clock Section
        //----------------------------------------------------------------------
        if (Input_EnableClock.GetYesNo())
        {
            SCDateTime CurrentSystemTime = sc.CurrentSystemDateTime;
            int TimeInSeconds = CurrentSystemTime.GetTimeInSeconds();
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
            ClockText.Format(" | %d:%02d:%02d %s %s (%02d:%02d:%02d)",
                DisplayHours, Minutes, Seconds, AmPm,
                TzLabel,
                Hours, Minutes, Seconds);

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
        bool SettlementActive = Input_EnableCMESchedule.GetYesNo() &&
                               (CurrentTime >= SettlementHaltStart && CurrentTime < SettlementHaltEnd);
        bool PostCloseActive = Input_EnableCMESchedule.GetYesNo() &&
                              (CurrentTime >= SettlementHaltEnd && CurrentTime < PostCloseEnd);
        bool OvernightActive = Input_EnableCMESchedule.GetYesNo() &&
                              (CurrentTime >= PostCloseEnd && CurrentTime < OvernightPauseEnd);

        // Weekend markers - need day of week from current bar
        int CurrentDayOfWeek = sc.BaseDateTimeIn[sc.Index].GetDayOfWeek();
        int WeekendCloseEnd = WeekendStartTime + 3600;  // 1 hour after weekend close begins
        int WeekendOpenEnd = WeekendEndTime + 3600;  // 1 hour after weekend open begins
        bool WeekendCloseActive = Input_EnableWeekendMarkers.GetYesNo() &&
                                  (CurrentDayOfWeek == 5) && (CurrentTime >= WeekendStartTime) && (CurrentTime < WeekendCloseEnd);
        bool WeekendOpenActive = Input_EnableWeekendMarkers.GetYesNo() &&
                                 (CurrentDayOfWeek == 0) && (CurrentTime >= WeekendEndTime) && (CurrentTime < WeekendOpenEnd);

        bool AnySessionActive = SydneyActive || TokyoActive || LondonActive || NewYorkActive ||
                               SettlementActive || PostCloseActive || OvernightActive ||
                               WeekendCloseActive || WeekendOpenActive;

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
                    FormatRemaining(GetSecondsUntilEnd(CurrentTime, SydneyEnd)).GetChars());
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
                    FormatRemaining(GetSecondsUntilEnd(CurrentTime, TokyoEnd)).GetChars());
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
                    FormatRemaining(GetSecondsUntilEnd(CurrentTime, LondonEnd)).GetChars());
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
                    FormatRemaining(GetSecondsUntilEnd(CurrentTime, NewYorkEnd)).GetChars());
                HeaderText += SessionText;
                FirstActive = false;
            }

            if (SettlementActive)
            {
                if (!FirstActive) HeaderText += ", ";
                int SecsRemaining = SettlementHaltEnd - CurrentTime;
                if (SecsRemaining < 0) SecsRemaining = 0;
                SCString EventText;
                EventText.Format("Settlement %s - %s (%s left)",
                    FormatTimeOfDay(SettlementHaltStart).GetChars(),
                    FormatTimeOfDay(SettlementHaltEnd).GetChars(),
                    FormatRemaining(SecsRemaining).GetChars());
                HeaderText += EventText;
                FirstActive = false;
            }

            if (PostCloseActive)
            {
                if (!FirstActive) HeaderText += ", ";
                int SecsRemaining = PostCloseEnd - CurrentTime;
                if (SecsRemaining < 0) SecsRemaining = 0;
                SCString EventText;
                EventText.Format("Post-Close %s - %s (%s left)",
                    FormatTimeOfDay(SettlementHaltEnd).GetChars(),
                    FormatTimeOfDay(PostCloseEnd).GetChars(),
                    FormatRemaining(SecsRemaining).GetChars());
                HeaderText += EventText;
                FirstActive = false;
            }

            if (OvernightActive)
            {
                if (!FirstActive) HeaderText += ", ";
                int SecsRemaining = OvernightPauseEnd - CurrentTime;
                if (SecsRemaining < 0) SecsRemaining = 0;
                SCString EventText;
                EventText.Format("Overnight %s - %s (%s left)",
                    FormatTimeOfDay(PostCloseEnd).GetChars(),
                    FormatTimeOfDay(OvernightPauseEnd).GetChars(),
                    FormatRemaining(SecsRemaining).GetChars());
                HeaderText += EventText;
                FirstActive = false;
            }

            if (WeekendCloseActive)
            {
                if (!FirstActive) HeaderText += ", ";
                int SecsRemaining = WeekendCloseEnd - CurrentTime;
                if (SecsRemaining < 0) SecsRemaining = 0;
                SCString EventText;
                EventText.Format("Weekend Close %s - %s (%s left)",
                    FormatTimeOfDay(WeekendStartTime).GetChars(),
                    FormatTimeOfDay(WeekendCloseEnd).GetChars(),
                    FormatRemaining(SecsRemaining).GetChars());
                HeaderText += EventText;
                FirstActive = false;
            }

            if (WeekendOpenActive)
            {
                if (!FirstActive) HeaderText += ", ";
                int SecsRemaining = WeekendOpenEnd - CurrentTime;
                if (SecsRemaining < 0) SecsRemaining = 0;
                SCString EventText;
                EventText.Format("Weekend Open %s - %s (%s left)",
                    FormatTimeOfDay(WeekendEndTime).GetChars(),
                    FormatTimeOfDay(WeekendOpenEnd).GetChars(),
                    FormatRemaining(SecsRemaining).GetChars());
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
            if (Input_EnableCMESchedule.GetYesNo() && !SettlementActive)
            {
                int SecsUntil = GetSecondsUntilStart(CurrentTime, SettlementHaltStart);
                if (SecsUntil < MinSecondsUntil) MinSecondsUntil = SecsUntil;
                NextSessions[NextSessionCount++] = {"Settlement", SecsUntil, SettlementHaltStart, SettlementHaltEnd};
            }

            if (Input_EnableCMESchedule.GetYesNo() && !PostCloseActive)
            {
                int SecsUntil = GetSecondsUntilStart(CurrentTime, SettlementHaltEnd);
                if (SecsUntil < MinSecondsUntil) MinSecondsUntil = SecsUntil;
                NextSessions[NextSessionCount++] = {"Post-Close", SecsUntil, SettlementHaltEnd, PostCloseEnd};
            }

            if (Input_EnableCMESchedule.GetYesNo() && !OvernightActive)
            {
                int SecsUntil = GetSecondsUntilStart(CurrentTime, PostCloseEnd);
                if (SecsUntil < MinSecondsUntil) MinSecondsUntil = SecsUntil;
                NextSessions[NextSessionCount++] = {"Overnight", SecsUntil, PostCloseEnd, OvernightPauseEnd};
            }

            // Weekend markers
            if (Input_EnableWeekendMarkers.GetYesNo() && !WeekendCloseActive && CurrentDayOfWeek == 5)
            {
                int SecsUntil = GetSecondsUntilStart(CurrentTime, WeekendStartTime);
                if (SecsUntil < MinSecondsUntil) MinSecondsUntil = SecsUntil;
                NextSessions[NextSessionCount++] = {"Weekend Close", SecsUntil, WeekendStartTime, WeekendCloseEnd};
            }

            if (Input_EnableWeekendMarkers.GetYesNo() && !WeekendOpenActive && CurrentDayOfWeek == 0)
            {
                int SecsUntil = GetSecondsUntilStart(CurrentTime, WeekendEndTime);
                if (SecsUntil < MinSecondsUntil) MinSecondsUntil = SecsUntil;
                NextSessions[NextSessionCount++] = {"Weekend Open", SecsUntil, WeekendEndTime, WeekendOpenEnd};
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
                            FormatRemaining(NextSessions[i].SecondsUntil).GetChars());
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
            int SecondsPerBar = sc.SecondsPerBar;

            // Only show countdown for time-based charts
            if (SecondsPerBar > 0)
            {
                SCDateTime CurrentSystemTime = sc.CurrentSystemDateTime;
                SCDateTime BarStartTime = sc.BaseDateTimeIn[sc.ArraySize - 1];

                double ElapsedDays = CurrentSystemTime.GetAsDouble() - BarStartTime.GetAsDouble();
                int ElapsedSeconds = static_cast<int>(ElapsedDays * 86400.0);

                int RemainingSeconds = SecondsPerBar - ElapsedSeconds;
                if (RemainingSeconds < 0)
                    RemainingSeconds = 0;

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
    // Weekend Open (bottom, before Sydney)
    const float WEEKENDOPEN_BOTTOM = 0.0f;
    const float WEEKENDOPEN_TOP = 1.0f;

    // Sessions (bottom to top)
    const float SYDNEY_BOTTOM = 1.0f;
    const float SYDNEY_TOP = 2.0f;
    const float TOKYO_BOTTOM = 2.0f;
    const float TOKYO_TOP = 3.0f;
    const float LONDON_BOTTOM = 3.0f;
    const float LONDON_TOP = 4.0f;
    const float NEWYORK_BOTTOM = 4.0f;
    const float NEWYORK_TOP = 5.0f;

    // Weekend Close (after sessions, before CME events)
    const float WEEKENDCLOSE_BOTTOM = 5.0f;
    const float WEEKENDCLOSE_TOP = 6.0f;

    // CME Schedule (upper section, top to bottom: Settlement, Post-Close, Overnight)
    const float OVERNIGHT_BOTTOM = 6.0f;
    const float OVERNIGHT_TOP = 7.0f;
    const float POSTCLOSE_BOTTOM = 7.0f;
    const float POSTCLOSE_TOP = 8.0f;
    const float SETTLEMENT_BOTTOM = 8.0f;
    const float SETTLEMENT_TOP = 9.0f;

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
    //--------------------------------------------------------------------------
    if (Input_EnableCMESchedule.GetYesNo())
    {
        // Settlement Halt (SettlementHaltStart to SettlementHaltEnd)
        if (BarTime >= SettlementHaltStart && BarTime < SettlementHaltEnd)
        {
            Subgraph_SettlementTop[sc.Index] = SETTLEMENT_TOP;
            Subgraph_SettlementBottom[sc.Index] = SETTLEMENT_BOTTOM;
        }
        else
        {
            Subgraph_SettlementTop[sc.Index] = SETTLEMENT_BOTTOM;
            Subgraph_SettlementBottom[sc.Index] = SETTLEMENT_BOTTOM;
        }

        // Post-Close (SettlementHaltEnd to PostCloseEnd)
        if (BarTime >= SettlementHaltEnd && BarTime < PostCloseEnd)
        {
            Subgraph_PostCloseTop[sc.Index] = POSTCLOSE_TOP;
            Subgraph_PostCloseBottom[sc.Index] = POSTCLOSE_BOTTOM;
        }
        else
        {
            Subgraph_PostCloseTop[sc.Index] = POSTCLOSE_BOTTOM;
            Subgraph_PostCloseBottom[sc.Index] = POSTCLOSE_BOTTOM;
        }

        // Overnight Pause (PostCloseEnd to OvernightPauseEnd)
        // This may cross midnight in some timezone configurations
        if (PostCloseEnd < OvernightPauseEnd)
        {
            // Normal case: does not cross midnight
            if (BarTime >= PostCloseEnd && BarTime < OvernightPauseEnd)
            {
                Subgraph_OvernightTop[sc.Index] = OVERNIGHT_TOP;
                Subgraph_OvernightBottom[sc.Index] = OVERNIGHT_BOTTOM;
            }
            else
            {
                Subgraph_OvernightTop[sc.Index] = OVERNIGHT_BOTTOM;
                Subgraph_OvernightBottom[sc.Index] = OVERNIGHT_BOTTOM;
            }
        }
        else
        {
            // Crosses midnight
            if (BarTime >= PostCloseEnd || BarTime < OvernightPauseEnd)
            {
                Subgraph_OvernightTop[sc.Index] = OVERNIGHT_TOP;
                Subgraph_OvernightBottom[sc.Index] = OVERNIGHT_BOTTOM;
            }
            else
            {
                Subgraph_OvernightTop[sc.Index] = OVERNIGHT_BOTTOM;
                Subgraph_OvernightBottom[sc.Index] = OVERNIGHT_BOTTOM;
            }
        }
    }
    else
    {
        // CME Schedule disabled - hide all halt bands
        Subgraph_SettlementTop[sc.Index] = SETTLEMENT_BOTTOM;
        Subgraph_SettlementBottom[sc.Index] = SETTLEMENT_BOTTOM;
        Subgraph_PostCloseTop[sc.Index] = POSTCLOSE_BOTTOM;
        Subgraph_PostCloseBottom[sc.Index] = POSTCLOSE_BOTTOM;
        Subgraph_OvernightTop[sc.Index] = OVERNIGHT_BOTTOM;
        Subgraph_OvernightBottom[sc.Index] = OVERNIGHT_BOTTOM;
    }

    //--------------------------------------------------------------------------
    // Render Weekend Markers
    //--------------------------------------------------------------------------
    if (Input_EnableWeekendMarkers.GetYesNo())
    {
        // Get day of week: 0=Sunday, 1=Monday, ..., 5=Friday, 6=Saturday
        int DayOfWeek = sc.BaseDateTimeIn[sc.Index].GetDayOfWeek();

        // Weekend Close: Friday when market closes (WeekendStartTime for 1 hour)
        int WeekendCloseEnd = WeekendStartTime + 3600;  // 1 hour after weekend close begins
        bool IsWeekendClose = (DayOfWeek == 5) && (BarTime >= WeekendStartTime) && (BarTime < WeekendCloseEnd);

        if (IsWeekendClose)
        {
            Subgraph_WeekendCloseTop[sc.Index] = WEEKENDCLOSE_TOP;
            Subgraph_WeekendCloseBottom[sc.Index] = WEEKENDCLOSE_BOTTOM;
        }
        else
        {
            Subgraph_WeekendCloseTop[sc.Index] = WEEKENDCLOSE_BOTTOM;
            Subgraph_WeekendCloseBottom[sc.Index] = WEEKENDCLOSE_BOTTOM;
        }

        // Weekend Open: Sunday when market reopens (WeekendEndTime for 1 hour)
        int WeekendOpenEnd = WeekendEndTime + 3600;  // 1 hour after weekend open begins
        bool IsWeekendOpen = (DayOfWeek == 0) && (BarTime >= WeekendEndTime) && (BarTime < WeekendOpenEnd);

        if (IsWeekendOpen)
        {
            Subgraph_WeekendOpenTop[sc.Index] = WEEKENDOPEN_TOP;
            Subgraph_WeekendOpenBottom[sc.Index] = WEEKENDOPEN_BOTTOM;
        }
        else
        {
            Subgraph_WeekendOpenTop[sc.Index] = WEEKENDOPEN_BOTTOM;
            Subgraph_WeekendOpenBottom[sc.Index] = WEEKENDOPEN_BOTTOM;
        }
    }
    else
    {
        // Weekend markers disabled
        Subgraph_WeekendCloseTop[sc.Index] = WEEKENDCLOSE_BOTTOM;
        Subgraph_WeekendCloseBottom[sc.Index] = WEEKENDCLOSE_BOTTOM;
        Subgraph_WeekendOpenTop[sc.Index] = WEEKENDOPEN_BOTTOM;
        Subgraph_WeekendOpenBottom[sc.Index] = WEEKENDOPEN_BOTTOM;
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

        // Get current time for calculating remaining/until times
        int CurrentTime = sc.BaseDateTimeIn[sc.Index].GetTimeInSeconds();

        // Unique line numbers for label drawing tools
        const int LABEL_BASE = 49000;

        // Helper lambda to format time duration as H:MM:SS or M:SS
        auto FormatDuration = [](int Seconds) -> SCString
        {
            int Hours = Seconds / 3600;
            int Minutes = (Seconds % 3600) / 60;
            int Secs = Seconds % 60;

            SCString Result;
            if (Hours > 0)
            {
                Result.Format("%d:%02d:%02d", Hours, Minutes, Secs);
            }
            else
            {
                Result.Format("%d:%02d", Minutes, Secs);
            }
            return Result;
        };

        // Helper lambda to calculate seconds until session end (when in session)
        auto GetSecondsUntilEnd = [](int CurrentTime, int SessionEnd) -> int
        {
            if (SessionEnd > CurrentTime)
            {
                return SessionEnd - CurrentTime;
            }
            else
            {
                // Session end is tomorrow (crosses midnight)
                return (86400 - CurrentTime) + SessionEnd;
            }
        };

        // Helper lambda to calculate seconds until session start (when not in session)
        auto GetSecondsUntilStart = [](int CurrentTime, int SessionStart) -> int
        {
            if (SessionStart > CurrentTime)
            {
                return SessionStart - CurrentTime;
            }
            else
            {
                // Session start is tomorrow
                return (86400 - CurrentTime) + SessionStart;
            }
        };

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
            Tool.LineNumber = LABEL_BASE + LineOffset;
            Tool.Region = sc.GraphRegion;

            sc.UseTool(Tool);
        };

        // Helper for CME schedule events (simpler, non-crossing midnight)
        auto DrawCMELabelWithTime = [&](const char* SessionName, float YMiddle, int LineOffset,
                                        int EventStart, int EventEnd) -> void
        {
            bool InEvent = (CurrentTime >= EventStart && CurrentTime < EventEnd);
            SCString LabelText;

            if (InEvent)
            {
                int SecondsRemaining = EventEnd - CurrentTime;
                SCString Duration = FormatDuration(SecondsRemaining);
                LabelText.Format("%s (%s left)", SessionName, Duration.GetChars());
            }
            else
            {
                int SecondsUntil;
                if (EventStart > CurrentTime)
                {
                    SecondsUntil = EventStart - CurrentTime;
                }
                else
                {
                    // Event is tomorrow
                    SecondsUntil = (86400 - CurrentTime) + EventStart;
                }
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
            Tool.LineNumber = LABEL_BASE + LineOffset;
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
            DrawCMELabelWithTime("Settlement", (SETTLEMENT_TOP + SETTLEMENT_BOTTOM) / 2.0f, 4,
                                 SettlementHaltStart, SettlementHaltEnd);
            DrawCMELabelWithTime("Post-Close", (POSTCLOSE_TOP + POSTCLOSE_BOTTOM) / 2.0f, 5,
                                 SettlementHaltEnd, PostCloseEnd);
            DrawCMELabelWithTime("Overnight", (OVERNIGHT_TOP + OVERNIGHT_BOTTOM) / 2.0f, 6,
                                 PostCloseEnd, OvernightPauseEnd);
        }

        // Draw Weekend marker labels with timers
        if (Input_EnableWeekendMarkers.GetYesNo())
        {
            int LabelDayOfWeek = sc.BaseDateTimeIn[sc.Index].GetDayOfWeek();
            int WeekendCloseEndTime = WeekendStartTime + 3600;  // 1 hour after weekend close begins
            int WeekendOpenEndTime = WeekendEndTime + 3600;  // 1 hour after weekend open begins

            // Weekend Close label (Friday)
            {
                bool InWeekendClose = (LabelDayOfWeek == 5) && (CurrentTime >= WeekendStartTime) && (CurrentTime < WeekendCloseEndTime);
                SCString LabelText;

                if (InWeekendClose)
                {
                    int SecsRemaining = WeekendCloseEndTime - CurrentTime;
                    if (SecsRemaining < 0) SecsRemaining = 0;
                    LabelText.Format("Weekend Close (%s left)", FormatDuration(SecsRemaining).GetChars());
                }
                else
                {
                    // Calculate days until Friday (day 5)
                    int DaysUntilFriday;
                    if (LabelDayOfWeek < 5)
                    {
                        DaysUntilFriday = 5 - LabelDayOfWeek;
                    }
                    else if (LabelDayOfWeek == 5 && CurrentTime < WeekendStartTime)
                    {
                        DaysUntilFriday = 0;  // It's Friday but before close time
                    }
                    else
                    {
                        DaysUntilFriday = 7 - LabelDayOfWeek + 5;  // Next Friday
                    }

                    int SecsUntilFriday = DaysUntilFriday * 86400;
                    int SecsUntilEventTime;
                    if (DaysUntilFriday == 0)
                    {
                        SecsUntilEventTime = WeekendStartTime - CurrentTime;
                    }
                    else
                    {
                        SecsUntilEventTime = SecsUntilFriday - CurrentTime + WeekendStartTime;
                    }
                    if (SecsUntilEventTime < 0) SecsUntilEventTime += 7 * 86400;

                    LabelText.Format("Weekend Close (in %s)", FormatDuration(SecsUntilEventTime).GetChars());
                }

                s_UseTool Tool;
                Tool.Clear();
                Tool.ChartNumber = sc.ChartNumber;
                Tool.DrawingType = DRAWING_TEXT;
                Tool.BeginDateTime = LabelDateTime;
                Tool.BeginValue = (WEEKENDCLOSE_TOP + WEEKENDCLOSE_BOTTOM) / 2.0f;
                Tool.Color = RGB(255, 255, 255);  // White for visibility
                Tool.FontSize = 9;
                Tool.FontBold = true;
                Tool.Text = LabelText;
                Tool.TextAlignment = DT_LEFT | DT_VCENTER;
                Tool.AddMethod = UTAM_ADD_OR_ADJUST;
                Tool.LineNumber = LABEL_BASE + 7;
                Tool.Region = sc.GraphRegion;
                sc.UseTool(Tool);
            }

            // Weekend Open label (Sunday)
            {
                bool InWeekendOpen = (LabelDayOfWeek == 0) && (CurrentTime >= WeekendEndTime) && (CurrentTime < WeekendOpenEndTime);
                SCString LabelText;

                if (InWeekendOpen)
                {
                    int SecsRemaining = WeekendOpenEndTime - CurrentTime;
                    if (SecsRemaining < 0) SecsRemaining = 0;
                    LabelText.Format("Weekend Open (%s left)", FormatDuration(SecsRemaining).GetChars());
                }
                else
                {
                    // Calculate days until Sunday (day 0)
                    int DaysUntilSunday;
                    if (LabelDayOfWeek == 0 && CurrentTime < WeekendEndTime)
                    {
                        DaysUntilSunday = 0;  // It's Sunday but before open time
                    }
                    else
                    {
                        DaysUntilSunday = 7 - LabelDayOfWeek;  // Next Sunday
                        if (DaysUntilSunday == 7) DaysUntilSunday = 0;  // Already Sunday, past open
                    }

                    int SecsUntilSunday = DaysUntilSunday * 86400;
                    int SecsUntilEventTime;
                    if (DaysUntilSunday == 0)
                    {
                        SecsUntilEventTime = WeekendEndTime - CurrentTime;
                    }
                    else
                    {
                        SecsUntilEventTime = SecsUntilSunday - CurrentTime + WeekendEndTime;
                    }
                    if (SecsUntilEventTime < 0) SecsUntilEventTime += 7 * 86400;

                    LabelText.Format("Weekend Open (in %s)", FormatDuration(SecsUntilEventTime).GetChars());
                }

                s_UseTool Tool;
                Tool.Clear();
                Tool.ChartNumber = sc.ChartNumber;
                Tool.DrawingType = DRAWING_TEXT;
                Tool.BeginDateTime = LabelDateTime;
                Tool.BeginValue = (WEEKENDOPEN_TOP + WEEKENDOPEN_BOTTOM) / 2.0f;
                Tool.Color = RGB(255, 255, 255);  // White for visibility
                Tool.FontSize = 9;
                Tool.FontBold = true;
                Tool.Text = LabelText;
                Tool.TextAlignment = DT_LEFT | DT_VCENTER;
                Tool.AddMethod = UTAM_ADD_OR_ADJUST;
                Tool.LineNumber = LABEL_BASE + 8;
                Tool.Region = sc.GraphRegion;
                sc.UseTool(Tool);
            }
        }
    }

    //--------------------------------------------------------------------------
    // Future Session Projection (Drawing Tools) - Only on Last Bar
    //--------------------------------------------------------------------------
    if (Input_EnableProjection.GetYesNo() && sc.Index == sc.ArraySize - 1)
    {
        // Use current system time for projection (works even without live data)
        SCDateTime CurrentDateTime = sc.CurrentSystemDateTime;
        int CurrentTime = CurrentDateTime.GetTimeInSeconds();

        // Calculate projection end time (24 hours ahead by default)
        int ProjectionHours = Input_ProjectionHours.GetInt();
        SCDateTime ProjectionEndDateTime = CurrentDateTime;
        ProjectionEndDateTime += (ProjectionHours / 24.0);  // Add hours as fraction of days

        // Unique line numbers for drawing tools (base number for this study)
        const int LINE_BASE = 50000;

        // Helper lambda to draw future session blocks (not extending current sessions)
        auto DrawProjectedSession = [&](int SessionStart, int SessionEnd, float YBottom, float YTop,
                                        COLORREF Color, int LineOffset) -> void
        {
            // Calculate seconds until next session start from current time
            int SecondsToSessionStart;
            if (SessionStart > CurrentTime)
            {
                SecondsToSessionStart = SessionStart - CurrentTime;
            }
            else
            {
                // Session start is tomorrow
                SecondsToSessionStart = (86400 - CurrentTime) + SessionStart;
            }

            // Calculate session duration
            int SessionDuration;
            if (SessionEnd > SessionStart)
            {
                SessionDuration = SessionEnd - SessionStart;
            }
            else
            {
                // Crosses midnight
                SessionDuration = (86400 - SessionStart) + SessionEnd;
            }

            // Draw future session blocks within projection window
            for (int occurrence = 0; occurrence < 2; occurrence++)
            {
                int OffsetToStart = SecondsToSessionStart + (occurrence * 86400);

                // Check if this occurrence falls within our projection window
                if (OffsetToStart > ProjectionHours * 3600)
                    break;

                SCDateTime SessionStartDT = CurrentDateTime;
                SessionStartDT += (OffsetToStart / 86400.0);  // Convert seconds to days

                SCDateTime SessionEndDT = SessionStartDT;
                SessionEndDT += (SessionDuration / 86400.0);  // Convert seconds to days

                // Clamp to projection window
                if (SessionEndDT > ProjectionEndDateTime)
                    SessionEndDT = ProjectionEndDateTime;

                // Don't draw if session starts after projection window
                if (SessionStartDT > ProjectionEndDateTime)
                    break;

                s_UseTool Tool;
                Tool.Clear();
                Tool.ChartNumber = sc.ChartNumber;
                Tool.DrawingType = DRAWING_RECTANGLEHIGHLIGHT;
                Tool.BeginDateTime = SessionStartDT;
                Tool.EndDateTime = SessionEndDT;
                Tool.BeginValue = YBottom;
                Tool.EndValue = YTop;
                Tool.Color = Color;
                Tool.SecondaryColor = Color;
                Tool.TransparencyLevel = 50;
                Tool.AddMethod = UTAM_ADD_OR_ADJUST;
                Tool.LineNumber = LINE_BASE + LineOffset + occurrence;
                Tool.Region = sc.GraphRegion;

                sc.UseTool(Tool);
            }
        };

        // Draw projected sessions if enabled
        if (Input_EnableSydneySession.GetYesNo())
        {
            DrawProjectedSession(SydneyStart, SydneyEnd, SYDNEY_BOTTOM, SYDNEY_TOP,
                                 Input_SydneyColor.GetColor(), 0);
        }

        if (Input_EnableTokyoSession.GetYesNo())
        {
            DrawProjectedSession(TokyoStart, TokyoEnd, TOKYO_BOTTOM, TOKYO_TOP,
                                 Input_TokyoColor.GetColor(), 100);
        }

        if (Input_EnableLondonSession.GetYesNo())
        {
            DrawProjectedSession(LondonStart, LondonEnd, LONDON_BOTTOM, LONDON_TOP,
                                 Input_LondonColor.GetColor(), 200);
        }

        if (Input_EnableNewYorkSession.GetYesNo())
        {
            DrawProjectedSession(NewYorkStart, NewYorkEnd, NEWYORK_BOTTOM, NEWYORK_TOP,
                                 Input_NewYorkColor.GetColor(), 300);
        }

        // Draw projected CME schedule events
        if (Input_EnableCMESchedule.GetYesNo())
        {
            DrawProjectedSession(SettlementHaltStart, SettlementHaltEnd, SETTLEMENT_BOTTOM, SETTLEMENT_TOP,
                                 Input_SettlementColor.GetColor(), 400);

            DrawProjectedSession(SettlementHaltEnd, PostCloseEnd, POSTCLOSE_BOTTOM, POSTCLOSE_TOP,
                                 Input_PostCloseColor.GetColor(), 500);

            DrawProjectedSession(PostCloseEnd, OvernightPauseEnd, OVERNIGHT_BOTTOM, OVERNIGHT_TOP,
                                 Input_OvernightColor.GetColor(), 600);
        }

        // Draw projected weekend markers
        if (Input_EnableWeekendMarkers.GetYesNo())
        {
            int WeekendCloseEnd = WeekendStartTime + 3600;  // 1 hour duration
            int WeekendOpenEnd = WeekendEndTime + 3600;  // 1 hour duration

            DrawProjectedSession(WeekendStartTime, WeekendCloseEnd, WEEKENDCLOSE_BOTTOM, WEEKENDCLOSE_TOP,
                                 Input_WeekendCloseColor.GetColor(), 700);

            DrawProjectedSession(WeekendEndTime, WeekendOpenEnd, WEEKENDOPEN_BOTTOM, WEEKENDOPEN_TOP,
                                 Input_WeekendOpenColor.GetColor(), 800);
        }
    }
}
