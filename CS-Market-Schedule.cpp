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
    SCInputRef Input_LabelColor = sc.Input[27];

    //--------------------------------------------------------------------------
    // SetDefaults Block
    //--------------------------------------------------------------------------
    if (sc.SetDefaults)
    {
        sc.GraphName = "Market-Schedule";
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
        Subgraph_SydneyTop.PrimaryColor = RGB(128, 0, 128);  // Purple
        Subgraph_SydneyTop.DrawZeros = false;

        Subgraph_SydneyBottom.Name = "Sydney Bottom";
        Subgraph_SydneyBottom.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_BOTTOM;
        Subgraph_SydneyBottom.PrimaryColor = RGB(128, 0, 128);
        Subgraph_SydneyBottom.DrawZeros = false;

        //----------------------------------------------------------------------
        // Subgraph Configuration - Tokyo Session
        //----------------------------------------------------------------------
        Subgraph_TokyoTop.Name = "Tokyo Top";
        Subgraph_TokyoTop.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_TOP;
        Subgraph_TokyoTop.PrimaryColor = RGB(255, 165, 0);  // Orange
        Subgraph_TokyoTop.DrawZeros = false;

        Subgraph_TokyoBottom.Name = "Tokyo Bottom";
        Subgraph_TokyoBottom.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_BOTTOM;
        Subgraph_TokyoBottom.PrimaryColor = RGB(255, 165, 0);
        Subgraph_TokyoBottom.DrawZeros = false;

        //----------------------------------------------------------------------
        // Subgraph Configuration - London Session
        //----------------------------------------------------------------------
        Subgraph_LondonTop.Name = "London Top";
        Subgraph_LondonTop.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_TOP;
        Subgraph_LondonTop.PrimaryColor = RGB(0, 100, 200);  // Blue
        Subgraph_LondonTop.DrawZeros = false;

        Subgraph_LondonBottom.Name = "London Bottom";
        Subgraph_LondonBottom.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_BOTTOM;
        Subgraph_LondonBottom.PrimaryColor = RGB(0, 100, 200);
        Subgraph_LondonBottom.DrawZeros = false;

        //----------------------------------------------------------------------
        // Subgraph Configuration - New York Session
        //----------------------------------------------------------------------
        Subgraph_NewYorkTop.Name = "New York Top";
        Subgraph_NewYorkTop.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_TOP;
        Subgraph_NewYorkTop.PrimaryColor = RGB(0, 180, 0);  // Green
        Subgraph_NewYorkTop.DrawZeros = false;

        Subgraph_NewYorkBottom.Name = "New York Bottom";
        Subgraph_NewYorkBottom.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_BOTTOM;
        Subgraph_NewYorkBottom.PrimaryColor = RGB(0, 180, 0);
        Subgraph_NewYorkBottom.DrawZeros = false;

        //----------------------------------------------------------------------
        // Subgraph Configuration - Settlement Halt
        //----------------------------------------------------------------------
        Subgraph_SettlementTop.Name = "Settlement Halt Top";
        Subgraph_SettlementTop.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_TOP;
        Subgraph_SettlementTop.PrimaryColor = RGB(255, 0, 0);  // Red
        Subgraph_SettlementTop.DrawZeros = false;

        Subgraph_SettlementBottom.Name = "Settlement Halt Bottom";
        Subgraph_SettlementBottom.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_BOTTOM;
        Subgraph_SettlementBottom.PrimaryColor = RGB(255, 0, 0);
        Subgraph_SettlementBottom.DrawZeros = false;

        //----------------------------------------------------------------------
        // Subgraph Configuration - Post-Close
        //----------------------------------------------------------------------
        Subgraph_PostCloseTop.Name = "Post-Close Top";
        Subgraph_PostCloseTop.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_TOP;
        Subgraph_PostCloseTop.PrimaryColor = RGB(255, 100, 100);  // Light Red
        Subgraph_PostCloseTop.DrawZeros = false;

        Subgraph_PostCloseBottom.Name = "Post-Close Bottom";
        Subgraph_PostCloseBottom.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_BOTTOM;
        Subgraph_PostCloseBottom.PrimaryColor = RGB(255, 100, 100);
        Subgraph_PostCloseBottom.DrawZeros = false;

        //----------------------------------------------------------------------
        // Subgraph Configuration - Overnight Pause
        //----------------------------------------------------------------------
        Subgraph_OvernightTop.Name = "Overnight Pause Top";
        Subgraph_OvernightTop.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_TOP;
        Subgraph_OvernightTop.PrimaryColor = RGB(80, 80, 80);  // Dark Gray
        Subgraph_OvernightTop.DrawZeros = false;

        Subgraph_OvernightBottom.Name = "Overnight Pause Bottom";
        Subgraph_OvernightBottom.DrawStyle = DRAWSTYLE_FILL_RECTANGLE_BOTTOM;
        Subgraph_OvernightBottom.PrimaryColor = RGB(80, 80, 80);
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
        Input_SydneyColor.SetColor(RGB(128, 0, 128));  // Purple
        Input_SydneyColor.SetDescription("Color for Sydney session band.");

        Input_TokyoColor.Name = "Tokyo Session Color";
        Input_TokyoColor.SetColor(RGB(255, 165, 0));  // Orange
        Input_TokyoColor.SetDescription("Color for Tokyo session band.");

        Input_LondonColor.Name = "London Session Color";
        Input_LondonColor.SetColor(RGB(0, 100, 200));  // Blue
        Input_LondonColor.SetDescription("Color for London session band.");

        Input_NewYorkColor.Name = "New York Session Color";
        Input_NewYorkColor.SetColor(RGB(0, 180, 0));  // Green
        Input_NewYorkColor.SetDescription("Color for New York session band.");

        Input_SettlementColor.Name = "Settlement Halt Color";
        Input_SettlementColor.SetColor(RGB(255, 0, 0));  // Red
        Input_SettlementColor.SetDescription("Color for Settlement Halt band.");

        Input_PostCloseColor.Name = "Post-Close Color";
        Input_PostCloseColor.SetColor(RGB(255, 100, 100));  // Light Red
        Input_PostCloseColor.SetDescription("Color for Post-Close band.");

        Input_OvernightColor.Name = "Overnight Pause Color";
        Input_OvernightColor.SetColor(RGB(80, 80, 80));  // Dark Gray
        Input_OvernightColor.SetDescription("Color for Overnight Pause band.");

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

        Input_LabelColor.Name = "Label Text Color";
        Input_LabelColor.SetColor(RGB(255, 255, 255));  // White
        Input_LabelColor.SetDescription("Color for session label text.");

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
    // Draw Session Labels (Drawing Tools) - Only on Last Bar
    //--------------------------------------------------------------------------
    if (Input_ShowLabels.GetYesNo() && sc.Index == sc.ArraySize - 1)
    {
        // Get the first visible bar's datetime for label positioning
        int FirstVisibleBar = sc.IndexOfFirstVisibleBar;
        if (FirstVisibleBar < 0)
            FirstVisibleBar = 0;

        SCDateTime LabelDateTime = sc.BaseDateTimeIn[FirstVisibleBar];

        // Unique line numbers for label drawing tools
        const int LABEL_BASE = 49000;

        COLORREF LabelColor = Input_LabelColor.GetColor();

        // Helper lambda to draw a session label
        auto DrawLabel = [&](const char* LabelText, float YMiddle, int LineOffset, bool IsEnabled) -> void
        {
            if (!IsEnabled)
                return;

            s_UseTool Tool;
            Tool.Clear();
            Tool.ChartNumber = sc.ChartNumber;
            Tool.DrawingType = DRAWING_TEXT;
            Tool.BeginDateTime = LabelDateTime;
            Tool.BeginValue = YMiddle;
            Tool.Color = LabelColor;
            Tool.FontSize = 10;
            Tool.FontBold = true;
            Tool.Text = LabelText;
            Tool.TextAlignment = DT_LEFT | DT_VCENTER;
            Tool.AddMethod = UTAM_ADD_OR_ADJUST;
            Tool.LineNumber = LABEL_BASE + LineOffset;
            Tool.Region = sc.GraphRegion;

            sc.UseTool(Tool);
        };

        // Draw session labels at the middle Y-value of each band
        DrawLabel("Sydney", (SYDNEY_TOP + SYDNEY_BOTTOM) / 2.0f, 0, Input_EnableSydneySession.GetYesNo());
        DrawLabel("Tokyo", (TOKYO_TOP + TOKYO_BOTTOM) / 2.0f, 1, Input_EnableTokyoSession.GetYesNo());
        DrawLabel("London", (LONDON_TOP + LONDON_BOTTOM) / 2.0f, 2, Input_EnableLondonSession.GetYesNo());
        DrawLabel("New York", (NEWYORK_TOP + NEWYORK_BOTTOM) / 2.0f, 3, Input_EnableNewYorkSession.GetYesNo());

        // Draw CME schedule labels
        if (Input_EnableCMESchedule.GetYesNo())
        {
            DrawLabel("Settlement", (SETTLEMENT_TOP + SETTLEMENT_BOTTOM) / 2.0f, 4, true);
            DrawLabel("Post-Close", (POSTCLOSE_TOP + POSTCLOSE_BOTTOM) / 2.0f, 5, true);
            DrawLabel("Overnight", (OVERNIGHT_TOP + OVERNIGHT_BOTTOM) / 2.0f, 6, true);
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
