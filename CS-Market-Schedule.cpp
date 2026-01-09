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

    //--------------------------------------------------------------------------
    // Input References - Session Enable/Disable
    //--------------------------------------------------------------------------
    SCInputRef Input_EnableSydneySession = sc.Input[0];
    SCInputRef Input_EnableTokyoSession = sc.Input[1];
    SCInputRef Input_EnableLondonSession = sc.Input[2];
    SCInputRef Input_EnableNewYorkSession = sc.Input[3];
    SCInputRef Input_EnableCMESchedule = sc.Input[4];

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
    // Input References - Colors
    //--------------------------------------------------------------------------
    SCInputRef Input_SydneyColor = sc.Input[17];
    SCInputRef Input_TokyoColor = sc.Input[18];
    SCInputRef Input_LondonColor = sc.Input[19];
    SCInputRef Input_NewYorkColor = sc.Input[20];
    SCInputRef Input_SettlementColor = sc.Input[21];
    SCInputRef Input_PostCloseColor = sc.Input[22];
    SCInputRef Input_OvernightColor = sc.Input[23];

    //--------------------------------------------------------------------------
    // Input References - Display Options
    //--------------------------------------------------------------------------
    SCInputRef Input_EnableProjection = sc.Input[24];
    SCInputRef Input_ProjectionHours = sc.Input[25];
    SCInputRef Input_ShowLabels = sc.Input[26];
    // Note: Labels now use each session's configured color automatically

    //--------------------------------------------------------------------------
    // Input References - Clock Settings
    //--------------------------------------------------------------------------
    SCInputRef Input_EnableClock = sc.Input[27];
    SCInputRef Input_ClockTimezoneOffset = sc.Input[28];
    SCInputRef Input_ClockTextColor = sc.Input[29];
    SCInputRef Input_ClockBackgroundColor = sc.Input[30];
    SCInputRef Input_ClockTimezoneLabel = sc.Input[31];

    //--------------------------------------------------------------------------
    // Input References - Bar Countdown Settings
    //--------------------------------------------------------------------------
    SCInputRef Input_EnableBarCountdown = sc.Input[32];
    SCInputRef Input_BarCountdownTextColor = sc.Input[33];
    SCInputRef Input_BarCountdownBackgroundColor = sc.Input[34];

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

        // Note: Labels automatically use each session's configured color

        //----------------------------------------------------------------------
        // Input Configuration - Clock Settings
        //----------------------------------------------------------------------
        Input_EnableClock.Name = "Enable Clock Display";
        Input_EnableClock.SetYesNo(true);
        Input_EnableClock.SetDescription("Show a real-time clock in the header using Sierra Chart's timezone setting.");

        Input_ClockTimezoneOffset.Name = "(Unused) Legacy Timezone Offset";
        Input_ClockTimezoneOffset.SetInt(0);
        Input_ClockTimezoneOffset.SetIntLimits(-12, 14);
        Input_ClockTimezoneOffset.SetDescription("No longer used. Clock now uses Sierra Chart's timezone from Chart Settings > Session Times.");

        Input_ClockTimezoneLabel.Name = "Clock Timezone Label";
        Input_ClockTimezoneLabel.SetString("Chart TZ");
        Input_ClockTimezoneLabel.SetDescription("Label to display after the time. Set to match your Sierra Chart timezone (e.g., MST, EST, UTC).");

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
        Input_EnableBarCountdown.SetDescription("Show countdown to bar close on the right side of the header.");

        Input_BarCountdownTextColor.Name = "Bar Countdown Text Color";
        Input_BarCountdownTextColor.SetColor(RGB(0, 0, 0));  // Black
        Input_BarCountdownTextColor.SetDescription("Color for bar countdown text.");

        Input_BarCountdownBackgroundColor.Name = "Bar Countdown Background Color";
        Input_BarCountdownBackgroundColor.SetColor(RGB(255, 255, 255));  // White
        Input_BarCountdownBackgroundColor.SetDescription("Background color for bar countdown display.");

        return;
    }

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
    // Draw Colored Header with Active Session Info (on last bar only)
    //--------------------------------------------------------------------------
    if (sc.Index == sc.ArraySize - 1)
    {
        int CurrentTime = sc.BaseDateTimeIn[sc.Index].GetTimeInSeconds();

        // Get the first visible bar for X positioning
        int FirstVisibleBar = sc.IndexOfFirstVisibleBar;
        if (FirstVisibleBar < 0)
            FirstVisibleBar = 0;
        SCDateTime HeaderDateTime = sc.BaseDateTimeIn[FirstVisibleBar];

        // Header Y position (top of region)
        const float HEADER_Y = 9.7f;
        const int HEADER_BASE = 48000;

        // Track horizontal position offset for each label
        int LabelIndex = 0;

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

        // Helper to format remaining time
        auto FormatRemaining = [](int Seconds) -> SCString
        {
            int Hours = Seconds / 3600;
            int Minutes = (Seconds % 3600) / 60;

            SCString Result;
            if (Hours > 0)
            {
                Result.Format("%dh %dm left", Hours, Minutes);
            }
            else
            {
                Result.Format("%dm left", Minutes);
            }
            return Result;
        };

        // Helper to draw a colored header label with time remaining
        auto DrawHeaderLabel = [&](const char* SessionName, int SessionStart, int SessionEnd,
                                   COLORREF Color, bool IsActive, int LineOffset) -> void
        {
            SCString LabelText;
            if (IsActive)
            {
                int SecondsRemaining = GetSecondsUntilEnd(CurrentTime, SessionEnd);
                LabelText.Format("%s %s - %s (%s)",
                    SessionName,
                    FormatTimeOfDay(SessionStart).GetChars(),
                    FormatTimeOfDay(SessionEnd).GetChars(),
                    FormatRemaining(SecondsRemaining).GetChars());
            }

            s_UseTool Tool;
            Tool.Clear();
            Tool.ChartNumber = sc.ChartNumber;
            Tool.DrawingType = DRAWING_TEXT;
            Tool.BeginDateTime = HeaderDateTime;
            // Offset each label slightly to the right using bar offset
            Tool.BeginDateTime += (LabelIndex * 3600 * 2);  // Offset by 2 hours per label
            Tool.BeginValue = HEADER_Y;
            Tool.Color = Color;
            Tool.FontSize = 10;
            Tool.FontBold = true;
            Tool.Text = IsActive ? LabelText : "";
            Tool.TextAlignment = DT_LEFT | DT_VCENTER;
            Tool.AddMethod = UTAM_ADD_OR_ADJUST;
            Tool.LineNumber = HEADER_BASE + LineOffset;
            Tool.Region = sc.GraphRegion;

            sc.UseTool(Tool);

            if (IsActive)
                LabelIndex++;
        };

        // Helper for CME events with time remaining
        auto DrawCMEHeaderLabel = [&](const char* EventName, COLORREF Color,
                                      bool IsActive, int EventEnd, int LineOffset) -> void
        {
            SCString LabelText;
            if (IsActive)
            {
                int SecondsRemaining = EventEnd - CurrentTime;
                if (SecondsRemaining < 0)
                    SecondsRemaining = 0;
                LabelText.Format("%s (%s)", EventName, FormatRemaining(SecondsRemaining).GetChars());
            }

            s_UseTool Tool;
            Tool.Clear();
            Tool.ChartNumber = sc.ChartNumber;
            Tool.DrawingType = DRAWING_TEXT;
            Tool.BeginDateTime = HeaderDateTime;
            Tool.BeginDateTime += (LabelIndex * 3600 * 2);
            Tool.BeginValue = HEADER_Y;
            Tool.Color = Color;
            Tool.FontSize = 10;
            Tool.FontBold = true;
            Tool.Text = IsActive ? LabelText : "";
            Tool.TextAlignment = DT_LEFT | DT_VCENTER;
            Tool.AddMethod = UTAM_ADD_OR_ADJUST;
            Tool.LineNumber = HEADER_BASE + LineOffset;
            Tool.Region = sc.GraphRegion;

            sc.UseTool(Tool);

            if (IsActive)
                LabelIndex++;
        };

        // Draw real-time clock (first element in header)
        if (Input_EnableClock.GetYesNo())
        {
            // Get current system time and convert to chart's timezone
            SCDateTime CurrentSystemTime = sc.CurrentSystemDateTime;
            SCDateTime ChartTime = sc.ConvertDateTimeToChartTimeZone(CurrentSystemTime);

            // Extract hours, minutes, seconds from chart timezone time
            int TimeInSeconds = ChartTime.GetTimeInSeconds();
            int Hours = TimeInSeconds / 3600;
            int Minutes = (TimeInSeconds % 3600) / 60;
            int Seconds = TimeInSeconds % 60;

            // Convert to 12-hour format with AM/PM
            const char* AmPm = (Hours >= 12) ? "PM" : "AM";
            int DisplayHours = Hours % 12;
            if (DisplayHours == 0)
                DisplayHours = 12;

            // Format clock string with timezone label and military time
            SCString ClockText;
            ClockText.Format("%d:%02d:%02d %s %s (%02d:%02d:%02d)",
                DisplayHours, Minutes, Seconds, AmPm,
                Input_ClockTimezoneLabel.GetString(),
                Hours, Minutes, Seconds);  // Military time in parentheses

            // Draw clock background rectangle
            {
                s_UseTool BgTool;
                BgTool.Clear();
                BgTool.ChartNumber = sc.ChartNumber;
                BgTool.DrawingType = DRAWING_RECTANGLEHIGHLIGHT;
                BgTool.BeginDateTime = HeaderDateTime;
                BgTool.EndDateTime = HeaderDateTime;
                BgTool.EndDateTime += 3600 * 5;  // Width of background (wider for military time)
                BgTool.BeginValue = HEADER_Y - 0.4f;
                BgTool.EndValue = HEADER_Y + 0.4f;
                BgTool.Color = Input_ClockBackgroundColor.GetColor();
                BgTool.SecondaryColor = Input_ClockBackgroundColor.GetColor();
                BgTool.TransparencyLevel = 0;  // Fully opaque
                BgTool.AddMethod = UTAM_ADD_OR_ADJUST;
                BgTool.LineNumber = HEADER_BASE + 50;
                BgTool.Region = sc.GraphRegion;

                sc.UseTool(BgTool);
            }

            // Draw clock text
            {
                s_UseTool ClockTool;
                ClockTool.Clear();
                ClockTool.ChartNumber = sc.ChartNumber;
                ClockTool.DrawingType = DRAWING_TEXT;
                ClockTool.BeginDateTime = HeaderDateTime;
                ClockTool.BeginValue = HEADER_Y;
                ClockTool.Color = Input_ClockTextColor.GetColor();
                ClockTool.FontSize = 10;
                ClockTool.FontBold = true;
                ClockTool.Text = ClockText;
                ClockTool.TextAlignment = DT_LEFT | DT_VCENTER;
                ClockTool.AddMethod = UTAM_ADD_OR_ADJUST;
                ClockTool.LineNumber = HEADER_BASE + 51;
                ClockTool.Region = sc.GraphRegion;

                sc.UseTool(ClockTool);
            }

            LabelIndex++;  // Account for clock taking up space
        }

        // Draw "Active:" prefix in white
        {
            s_UseTool Tool;
            Tool.Clear();
            Tool.ChartNumber = sc.ChartNumber;
            Tool.DrawingType = DRAWING_TEXT;
            Tool.BeginDateTime = HeaderDateTime;
            Tool.BeginDateTime += (LabelIndex * 3600 * 2);  // Position after clock
            Tool.BeginValue = HEADER_Y;
            Tool.Color = RGB(255, 255, 255);
            Tool.FontSize = 10;
            Tool.FontBold = true;
            Tool.Text = "Active:";
            Tool.TextAlignment = DT_LEFT | DT_VCENTER;
            Tool.AddMethod = UTAM_ADD_OR_ADJUST;
            Tool.LineNumber = HEADER_BASE;
            Tool.Region = sc.GraphRegion;

            sc.UseTool(Tool);
            LabelIndex++;
        }

        // Check and draw each session with its configured color
        bool SydneyActive = Input_EnableSydneySession.GetYesNo() &&
                           IsWithinSession(CurrentTime, SydneyStart, SydneyEnd);
        DrawHeaderLabel("Sydney", SydneyStart, SydneyEnd,
                       Input_SydneyColor.GetColor(), SydneyActive, 1);

        bool TokyoActive = Input_EnableTokyoSession.GetYesNo() &&
                          IsWithinSession(CurrentTime, TokyoStart, TokyoEnd);
        DrawHeaderLabel("Tokyo", TokyoStart, TokyoEnd,
                       Input_TokyoColor.GetColor(), TokyoActive, 2);

        bool LondonActive = Input_EnableLondonSession.GetYesNo() &&
                           IsWithinSession(CurrentTime, LondonStart, LondonEnd);
        DrawHeaderLabel("London", LondonStart, LondonEnd,
                       Input_LondonColor.GetColor(), LondonActive, 3);

        bool NewYorkActive = Input_EnableNewYorkSession.GetYesNo() &&
                            IsWithinSession(CurrentTime, NewYorkStart, NewYorkEnd);
        DrawHeaderLabel("New York", NewYorkStart, NewYorkEnd,
                       Input_NewYorkColor.GetColor(), NewYorkActive, 4);

        // CME Schedule events
        if (Input_EnableCMESchedule.GetYesNo())
        {
            bool SettlementActive = (CurrentTime >= SettlementHaltStart && CurrentTime < SettlementHaltEnd);
            DrawCMEHeaderLabel("SETTLEMENT HALT", Input_SettlementColor.GetColor(),
                              SettlementActive, SettlementHaltEnd, 5);

            bool PostCloseActive = (CurrentTime >= SettlementHaltEnd && CurrentTime < PostCloseEnd);
            DrawCMEHeaderLabel("POST-CLOSE", Input_PostCloseColor.GetColor(),
                              PostCloseActive, PostCloseEnd, 6);

            bool OvernightActive = (CurrentTime >= PostCloseEnd && CurrentTime < OvernightPauseEnd);
            DrawCMEHeaderLabel("OVERNIGHT PAUSE", Input_OvernightColor.GetColor(),
                              OvernightActive, OvernightPauseEnd, 7);
        }

        // If no sessions active, show "None" in gray
        if (LabelIndex == 1)  // Only the "Active:" prefix was drawn
        {
            s_UseTool Tool;
            Tool.Clear();
            Tool.ChartNumber = sc.ChartNumber;
            Tool.DrawingType = DRAWING_TEXT;
            Tool.BeginDateTime = HeaderDateTime;
            Tool.BeginDateTime += (LabelIndex * 3600 * 2);
            Tool.BeginValue = HEADER_Y;
            Tool.Color = RGB(128, 128, 128);
            Tool.FontSize = 10;
            Tool.FontBold = true;
            Tool.Text = "None";
            Tool.TextAlignment = DT_LEFT | DT_VCENTER;
            Tool.AddMethod = UTAM_ADD_OR_ADJUST;
            Tool.LineNumber = HEADER_BASE + 8;
            Tool.Region = sc.GraphRegion;

            sc.UseTool(Tool);
        }
        else
        {
            // Clear the "None" label if sessions are active
            s_UseTool Tool;
            Tool.Clear();
            Tool.ChartNumber = sc.ChartNumber;
            Tool.DrawingType = DRAWING_TEXT;
            Tool.BeginDateTime = HeaderDateTime;
            Tool.BeginValue = HEADER_Y;
            Tool.Text = "";
            Tool.AddMethod = UTAM_ADD_OR_ADJUST;
            Tool.LineNumber = HEADER_BASE + 8;
            Tool.Region = sc.GraphRegion;

            sc.UseTool(Tool);
        }

        //----------------------------------------------------------------------
        // Draw "Next Session" indicator in header
        //----------------------------------------------------------------------
        {
            // Helper to calculate seconds until a session starts
            auto GetSecondsUntilSessionStart = [&](int SessionStart) -> int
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

            // Helper to format duration
            auto FormatCountdown = [](int Seconds) -> SCString
            {
                int Hours = Seconds / 3600;
                int Minutes = (Seconds % 3600) / 60;

                SCString Result;
                if (Hours > 0)
                {
                    Result.Format("%dh %dm", Hours, Minutes);
                }
                else
                {
                    Result.Format("%dm", Minutes);
                }
                return Result;
            };

            // Find the next session to start (the one with shortest time until start)
            struct NextSessionInfo
            {
                const char* Name;
                int SecondsUntil;
                COLORREF Color;
                int StartTime;
                int EndTime;
            };

            NextSessionInfo NextSession = {"", 999999, RGB(128, 128, 128), 0, 0};

            // Check each enabled session that is NOT currently active
            if (Input_EnableSydneySession.GetYesNo() && !SydneyActive)
            {
                int SecsUntil = GetSecondsUntilSessionStart(SydneyStart);
                if (SecsUntil < NextSession.SecondsUntil)
                {
                    NextSession = {"Sydney", SecsUntil, Input_SydneyColor.GetColor(), SydneyStart, SydneyEnd};
                }
            }

            if (Input_EnableTokyoSession.GetYesNo() && !TokyoActive)
            {
                int SecsUntil = GetSecondsUntilSessionStart(TokyoStart);
                if (SecsUntil < NextSession.SecondsUntil)
                {
                    NextSession = {"Tokyo", SecsUntil, Input_TokyoColor.GetColor(), TokyoStart, TokyoEnd};
                }
            }

            if (Input_EnableLondonSession.GetYesNo() && !LondonActive)
            {
                int SecsUntil = GetSecondsUntilSessionStart(LondonStart);
                if (SecsUntil < NextSession.SecondsUntil)
                {
                    NextSession = {"London", SecsUntil, Input_LondonColor.GetColor(), LondonStart, LondonEnd};
                }
            }

            if (Input_EnableNewYorkSession.GetYesNo() && !NewYorkActive)
            {
                int SecsUntil = GetSecondsUntilSessionStart(NewYorkStart);
                if (SecsUntil < NextSession.SecondsUntil)
                {
                    NextSession = {"New York", SecsUntil, Input_NewYorkColor.GetColor(), NewYorkStart, NewYorkEnd};
                }
            }

            // Draw "Next:" label and next session info
            if (NextSession.SecondsUntil < 999999)
            {
                // Draw "Next:" prefix
                {
                    s_UseTool Tool;
                    Tool.Clear();
                    Tool.ChartNumber = sc.ChartNumber;
                    Tool.DrawingType = DRAWING_TEXT;
                    Tool.BeginDateTime = HeaderDateTime;
                    Tool.BeginDateTime += (LabelIndex * 3600 * 2);
                    Tool.BeginValue = HEADER_Y;
                    Tool.Color = RGB(200, 200, 200);  // Light gray
                    Tool.FontSize = 10;
                    Tool.FontBold = true;
                    Tool.Text = "| Next:";
                    Tool.TextAlignment = DT_LEFT | DT_VCENTER;
                    Tool.AddMethod = UTAM_ADD_OR_ADJUST;
                    Tool.LineNumber = HEADER_BASE + 20;
                    Tool.Region = sc.GraphRegion;

                    sc.UseTool(Tool);
                    LabelIndex++;
                }

                // Draw next session name and countdown in session's color
                {
                    SCString NextText;
                    NextText.Format("%s %s - %s (in %s)",
                        NextSession.Name,
                        FormatTimeOfDay(NextSession.StartTime).GetChars(),
                        FormatTimeOfDay(NextSession.EndTime).GetChars(),
                        FormatCountdown(NextSession.SecondsUntil).GetChars());

                    s_UseTool Tool;
                    Tool.Clear();
                    Tool.ChartNumber = sc.ChartNumber;
                    Tool.DrawingType = DRAWING_TEXT;
                    Tool.BeginDateTime = HeaderDateTime;
                    Tool.BeginDateTime += (LabelIndex * 3600 * 2);
                    Tool.BeginValue = HEADER_Y;
                    Tool.Color = NextSession.Color;
                    Tool.FontSize = 10;
                    Tool.FontBold = true;
                    Tool.Text = NextText;
                    Tool.TextAlignment = DT_LEFT | DT_VCENTER;
                    Tool.AddMethod = UTAM_ADD_OR_ADJUST;
                    Tool.LineNumber = HEADER_BASE + 21;
                    Tool.Region = sc.GraphRegion;

                    sc.UseTool(Tool);
                    LabelIndex++;
                }
            }
            else
            {
                // Clear the next session labels if not needed
                s_UseTool Tool;
                Tool.Clear();
                Tool.ChartNumber = sc.ChartNumber;
                Tool.DrawingType = DRAWING_TEXT;
                Tool.Text = "";
                Tool.AddMethod = UTAM_ADD_OR_ADJUST;
                Tool.LineNumber = HEADER_BASE + 20;
                Tool.Region = sc.GraphRegion;
                sc.UseTool(Tool);

                Tool.LineNumber = HEADER_BASE + 21;
                sc.UseTool(Tool);
            }
        }

        //----------------------------------------------------------------------
        // Draw Bar Countdown (pinned to far right of header)
        //----------------------------------------------------------------------
        if (Input_EnableBarCountdown.GetYesNo())
        {
            // Get last visible bar for right-side positioning
            int LastVisibleBar = sc.IndexOfLastVisibleBar;
            if (LastVisibleBar < 0)
                LastVisibleBar = sc.ArraySize - 1;
            SCDateTime RightDateTime = sc.BaseDateTimeIn[LastVisibleBar];

            // Calculate time remaining until bar close
            // Use sc.SecondsPerBar for the bar duration
            int SecondsPerBar = sc.SecondsPerBar;

            // Get current time and bar start time
            SCDateTime CurrentSystemTime = sc.CurrentSystemDateTime;
            SCDateTime ChartCurrentTime = sc.ConvertDateTimeToChartTimeZone(CurrentSystemTime);
            SCDateTime BarStartTime = sc.BaseDateTimeIn[sc.ArraySize - 1];

            // Calculate elapsed time since bar started
            int ElapsedSeconds = static_cast<int>(ChartCurrentTime - BarStartTime);

            // Calculate remaining time
            int RemainingSeconds = SecondsPerBar - ElapsedSeconds;
            if (RemainingSeconds < 0)
                RemainingSeconds = 0;

            // Format countdown string
            int CountdownHours = RemainingSeconds / 3600;
            int CountdownMinutes = (RemainingSeconds % 3600) / 60;
            int CountdownSecs = RemainingSeconds % 60;

            SCString CountdownText;
            if (CountdownHours > 0)
            {
                CountdownText.Format("Bar Close: %d:%02d:%02d", CountdownHours, CountdownMinutes, CountdownSecs);
            }
            else if (CountdownMinutes > 0)
            {
                CountdownText.Format("Bar Close: %d:%02d", CountdownMinutes, CountdownSecs);
            }
            else
            {
                CountdownText.Format("Bar Close: %d sec", CountdownSecs);
            }

            // Draw countdown background rectangle (positioned from right edge)
            {
                s_UseTool BgTool;
                BgTool.Clear();
                BgTool.ChartNumber = sc.ChartNumber;
                BgTool.DrawingType = DRAWING_RECTANGLEHIGHLIGHT;
                BgTool.BeginDateTime = RightDateTime;
                BgTool.BeginDateTime -= 3600 * 4;  // Offset left from right edge
                BgTool.EndDateTime = RightDateTime;
                BgTool.BeginValue = HEADER_Y - 0.4f;
                BgTool.EndValue = HEADER_Y + 0.4f;
                BgTool.Color = Input_BarCountdownBackgroundColor.GetColor();
                BgTool.SecondaryColor = Input_BarCountdownBackgroundColor.GetColor();
                BgTool.TransparencyLevel = 0;
                BgTool.AddMethod = UTAM_ADD_OR_ADJUST;
                BgTool.LineNumber = HEADER_BASE + 60;
                BgTool.Region = sc.GraphRegion;

                sc.UseTool(BgTool);
            }

            // Draw countdown text
            {
                s_UseTool CountdownTool;
                CountdownTool.Clear();
                CountdownTool.ChartNumber = sc.ChartNumber;
                CountdownTool.DrawingType = DRAWING_TEXT;
                CountdownTool.BeginDateTime = RightDateTime;
                CountdownTool.BeginDateTime -= 3600 * 4;  // Offset left from right edge
                CountdownTool.BeginValue = HEADER_Y;
                CountdownTool.Color = Input_BarCountdownTextColor.GetColor();
                CountdownTool.FontSize = 10;
                CountdownTool.FontBold = true;
                CountdownTool.Text = CountdownText;
                CountdownTool.TextAlignment = DT_LEFT | DT_VCENTER;
                CountdownTool.AddMethod = UTAM_ADD_OR_ADJUST;
                CountdownTool.LineNumber = HEADER_BASE + 61;
                CountdownTool.Region = sc.GraphRegion;

                sc.UseTool(CountdownTool);
            }
        }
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

    // CME Schedule (upper section)
    const float SETTLEMENT_BOTTOM = 6.0f;
    const float SETTLEMENT_TOP = 7.0f;
    const float POSTCLOSE_BOTTOM = 7.0f;
    const float POSTCLOSE_TOP = 8.0f;
    const float OVERNIGHT_BOTTOM = 8.0f;
    const float OVERNIGHT_TOP = 9.0f;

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
    // Draw Static Session Labels with Dynamic Time Info (Pinned to Left Side)
    // Labels use each session's configured color for visual consistency
    //--------------------------------------------------------------------------
    if (Input_ShowLabels.GetYesNo() && sc.Index == sc.ArraySize - 1)
    {
        // Get the first visible bar's datetime for label positioning on left edge
        int FirstVisibleBar = sc.IndexOfFirstVisibleBar;
        if (FirstVisibleBar < 0)
            FirstVisibleBar = 0;

        SCDateTime LabelDateTime = sc.BaseDateTimeIn[FirstVisibleBar];

        // Get current time for calculating remaining/until times
        int CurrentTime = sc.BaseDateTimeIn[sc.Index].GetTimeInSeconds();

        // Unique line numbers for label drawing tools
        const int LABEL_BASE = 49000;

        // Helper lambda to format time duration as "Xh Ym" or "Ym" if less than 1 hour
        auto FormatDuration = [](int Seconds) -> SCString
        {
            int Hours = Seconds / 3600;
            int Minutes = (Seconds % 3600) / 60;

            SCString Result;
            if (Hours > 0)
            {
                Result.Format("%dh %dm", Hours, Minutes);
            }
            else
            {
                Result.Format("%dm", Minutes);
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

        // Helper lambda to draw a label with dynamic time info and session color
        auto DrawLabelWithTime = [&](const char* SessionName, float YMiddle, int LineOffset,
                                     bool IsEnabled, int SessionStart, int SessionEnd,
                                     COLORREF SessionColor) -> void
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
            Tool.Color = SessionColor;  // Use session's configured color
            Tool.FontSize = 9;
            Tool.FontBold = true;
            Tool.Text = LabelText;
            Tool.TextAlignment = DT_LEFT | DT_VCENTER;
            Tool.AddMethod = UTAM_ADD_OR_ADJUST;
            Tool.LineNumber = LABEL_BASE + LineOffset;
            Tool.Region = sc.GraphRegion;

            sc.UseTool(Tool);
        };

        // Helper for CME schedule events (simpler, non-crossing midnight) with color
        auto DrawCMELabelWithTime = [&](const char* SessionName, float YMiddle, int LineOffset,
                                        int EventStart, int EventEnd, COLORREF EventColor) -> void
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
            Tool.Color = EventColor;  // Use event's configured color
            Tool.FontSize = 9;
            Tool.FontBold = true;
            Tool.Text = LabelText;
            Tool.TextAlignment = DT_LEFT | DT_VCENTER;
            Tool.AddMethod = UTAM_ADD_OR_ADJUST;
            Tool.LineNumber = LABEL_BASE + LineOffset;
            Tool.Region = sc.GraphRegion;

            sc.UseTool(Tool);
        };

        // Draw session labels with dynamic time info - each uses its configured color
        DrawLabelWithTime("Sydney", (SYDNEY_TOP + SYDNEY_BOTTOM) / 2.0f, 0,
                          Input_EnableSydneySession.GetYesNo(), SydneyStart, SydneyEnd,
                          Input_SydneyColor.GetColor());
        DrawLabelWithTime("Tokyo", (TOKYO_TOP + TOKYO_BOTTOM) / 2.0f, 1,
                          Input_EnableTokyoSession.GetYesNo(), TokyoStart, TokyoEnd,
                          Input_TokyoColor.GetColor());
        DrawLabelWithTime("London", (LONDON_TOP + LONDON_BOTTOM) / 2.0f, 2,
                          Input_EnableLondonSession.GetYesNo(), LondonStart, LondonEnd,
                          Input_LondonColor.GetColor());
        DrawLabelWithTime("New York", (NEWYORK_TOP + NEWYORK_BOTTOM) / 2.0f, 3,
                          Input_EnableNewYorkSession.GetYesNo(), NewYorkStart, NewYorkEnd,
                          Input_NewYorkColor.GetColor());

        // Draw CME schedule labels with dynamic time info - each uses its configured color
        if (Input_EnableCMESchedule.GetYesNo())
        {
            DrawCMELabelWithTime("Settlement", (SETTLEMENT_TOP + SETTLEMENT_BOTTOM) / 2.0f, 4,
                                 SettlementHaltStart, SettlementHaltEnd,
                                 Input_SettlementColor.GetColor());
            DrawCMELabelWithTime("Post-Close", (POSTCLOSE_TOP + POSTCLOSE_BOTTOM) / 2.0f, 5,
                                 SettlementHaltEnd, PostCloseEnd,
                                 Input_PostCloseColor.GetColor());
            DrawCMELabelWithTime("Overnight", (OVERNIGHT_TOP + OVERNIGHT_BOTTOM) / 2.0f, 6,
                                 PostCloseEnd, OvernightPauseEnd,
                                 Input_OvernightColor.GetColor());
        }
    }

    //--------------------------------------------------------------------------
    // Future Session Projection (Drawing Tools) - Only on Last Bar
    //--------------------------------------------------------------------------
    if (Input_EnableProjection.GetYesNo() && sc.Index == sc.ArraySize - 1)
    {
        // Get the current chart time
        SCDateTime CurrentDateTime = sc.BaseDateTimeIn[sc.Index];
        int CurrentTime = CurrentDateTime.GetTimeInSeconds();
        int CurrentDate = CurrentDateTime.GetDate();

        // Calculate projection end time (24 hours ahead by default)
        int ProjectionHours = Input_ProjectionHours.GetInt();
        SCDateTime ProjectionEndDateTime = CurrentDateTime;
        ProjectionEndDateTime += (ProjectionHours * 3600);  // Add hours in seconds

        // Unique line numbers for drawing tools (base number for this study)
        const int LINE_BASE = 50000;

        // Helper lambda to draw a projected session rectangle
        auto DrawProjectedSession = [&](int SessionStart, int SessionEnd, float YBottom, float YTop,
                                        COLORREF Color, int LineOffset, const char* TextLabel) -> void
        {
            // We need to find when this session starts/ends within the projection window
            // For simplicity, we'll draw rectangles for each occurrence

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

            // Calculate when session ends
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

            // Check if we're currently in the session
            bool CurrentlyInSession = false;
            if (SessionStart > SessionEnd)
            {
                CurrentlyInSession = (CurrentTime >= SessionStart || CurrentTime <= SessionEnd);
            }
            else
            {
                CurrentlyInSession = (CurrentTime >= SessionStart && CurrentTime <= SessionEnd);
            }

            // Draw current session continuation if we're in it
            if (CurrentlyInSession)
            {
                int SecondsToSessionEnd;
                if (SessionEnd > CurrentTime)
                {
                    SecondsToSessionEnd = SessionEnd - CurrentTime;
                }
                else
                {
                    SecondsToSessionEnd = (86400 - CurrentTime) + SessionEnd;
                }

                SCDateTime SessionEndDT = CurrentDateTime;
                SessionEndDT += SecondsToSessionEnd;

                s_UseTool Tool;
                Tool.Clear();
                Tool.ChartNumber = sc.ChartNumber;
                Tool.DrawingType = DRAWING_RECTANGLEHIGHLIGHT;
                Tool.BeginDateTime = CurrentDateTime;
                Tool.EndDateTime = SessionEndDT;
                Tool.BeginValue = YBottom;
                Tool.EndValue = YTop;
                Tool.Color = Color;
                Tool.SecondaryColor = Color;
                Tool.TransparencyLevel = 50;
                Tool.AddMethod = UTAM_ADD_OR_ADJUST;
                Tool.LineNumber = LINE_BASE + LineOffset;
                Tool.Region = sc.GraphRegion;

                sc.UseTool(Tool);
            }

            // Draw next occurrence(s) of the session
            for (int occurrence = 0; occurrence < 2; occurrence++)  // Draw up to 2 future occurrences
            {
                int OffsetToStart = SecondsToSessionStart + (occurrence * 86400);

                // Check if this occurrence falls within our projection window
                if (OffsetToStart > ProjectionHours * 3600)
                    break;

                SCDateTime SessionStartDT = CurrentDateTime;
                SessionStartDT += OffsetToStart;

                SCDateTime SessionEndDT = SessionStartDT;
                SessionEndDT += SessionDuration;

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
                Tool.LineNumber = LINE_BASE + LineOffset + 10 + occurrence;
                Tool.Region = sc.GraphRegion;

                sc.UseTool(Tool);
            }
        };

        // Draw projected sessions if enabled
        if (Input_EnableSydneySession.GetYesNo())
        {
            DrawProjectedSession(SydneyStart, SydneyEnd, SYDNEY_BOTTOM, SYDNEY_TOP,
                                 Input_SydneyColor.GetColor(), 0, "Sydney");
        }

        if (Input_EnableTokyoSession.GetYesNo())
        {
            DrawProjectedSession(TokyoStart, TokyoEnd, TOKYO_BOTTOM, TOKYO_TOP,
                                 Input_TokyoColor.GetColor(), 100, "Tokyo");
        }

        if (Input_EnableLondonSession.GetYesNo())
        {
            DrawProjectedSession(LondonStart, LondonEnd, LONDON_BOTTOM, LONDON_TOP,
                                 Input_LondonColor.GetColor(), 200, "London");
        }

        if (Input_EnableNewYorkSession.GetYesNo())
        {
            DrawProjectedSession(NewYorkStart, NewYorkEnd, NEWYORK_BOTTOM, NEWYORK_TOP,
                                 Input_NewYorkColor.GetColor(), 300, "New York");
        }

        // Draw projected CME schedule events
        if (Input_EnableCMESchedule.GetYesNo())
        {
            // Settlement Halt
            DrawProjectedSession(SettlementHaltStart, SettlementHaltEnd, SETTLEMENT_BOTTOM, SETTLEMENT_TOP,
                                 Input_SettlementColor.GetColor(), 400, "Settlement");

            // Post-Close
            DrawProjectedSession(SettlementHaltEnd, PostCloseEnd, POSTCLOSE_BOTTOM, POSTCLOSE_TOP,
                                 Input_PostCloseColor.GetColor(), 500, "Post-Close");

            // Overnight Pause
            DrawProjectedSession(PostCloseEnd, OvernightPauseEnd, OVERNIGHT_BOTTOM, OVERNIGHT_TOP,
                                 Input_OvernightColor.GetColor(), 600, "Overnight");
        }
    }
}
