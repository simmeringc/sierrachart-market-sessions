// Renders the study's tray and session boxes over 5-minute bars as SVG.
// Every band, label and countdown comes from the session core in
// CS-Market-Sessions.cpp. Only the drawing is done here instead of by Sierra Chart.
//
//   render <bars.csv> <out.svg> [--tray|--replay-tray]
//
// The CSV comes from fetch_bars.py. Chart time is New York time.

#include "zones.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace MarketSessions;

namespace
{
    struct Bar
    {
        Instant Start;
        double Open, High, Low, Close;
    };

    const int BAR_SECONDS = 300;

    // How far into the newest bar "now" is, as if the chart were live
    const int SECONDS_INTO_LAST_BAR = 173;

    std::vector<Bar> ReadBars(const char* Path)
    {
        std::vector<Bar> Bars;
        std::ifstream File(Path);
        std::string Line;
        std::getline(File, Line);
        while (std::getline(File, Line))
        {
            long long Utc = 0;
            Bar Item {};
            double Volume = 0;
            if (std::sscanf(Line.c_str(), "%lld,%lf,%lf,%lf,%lf,%lf", &Utc, &Item.Open, &Item.High, &Item.Low,
                    &Item.Close, &Volume) >= 5)
            {
                Item.Start = Zones::ChartFromUtc(Utc);
                Bars.push_back(Item);
            }
        }
        return Bars;
    }

    std::string Hex(unsigned Color)
    {
        char Buffer[8];
        std::snprintf(Buffer, sizeof(Buffer), "#%06X", Color & 0xFFFFFF);
        return Buffer;
    }

    std::string Escape(const std::string& Text)
    {
        std::string Result;
        for (char Character : Text)
        {
            if (Character == '&')
                Result += "&amp;";
            else if (Character == '<')
                Result += "&lt;";
            else if (Character == '>')
                Result += "&gt;";
            else
                Result += Character;
        }
        return Result;
    }

    // The band colors the study gives its subgraphs
    unsigned LaneBandColor(int LaneIndex, Band Value)
    {
        static const unsigned OPEN[LANE_COUNT] =
        {
            Colors::SYDNEY, Colors::TOKYO, Colors::HONG_KONG, Colors::INDIA, Colors::LONDON, Colors::NEW_YORK,
            Colors::SYDNEY, Colors::TOKYO, Colors::LONDON, Colors::NEW_YORK, Colors::CME
        };

        switch (Value)
        {
        case BAND_OPEN: return OPEN[LaneIndex];
        case BAND_PRE_MARKET:
        case BAND_POST_MARKET: return Colors::EXTENDED;
        case BAND_LUNCH:
        case BAND_BREAK: return Colors::PAUSE;
        case BAND_HOLIDAY: return Colors::HOLIDAY;
        case BAND_WEEKEND: return Colors::WEEKEND;
        default: return 0;
        }
    }

    class Svg
    {
    public:
        Svg(int Width, int Height) : m_Width(Width), m_Height(Height) {}

        void Rect(double X, double Y, double W, double H, unsigned Fill, double Opacity = 1.0,
            unsigned Stroke = 0, double StrokeOpacity = 0.0)
        {
            m_Body << "<rect x=\"" << X << "\" y=\"" << Y << "\" width=\"" << W << "\" height=\"" << H
                   << "\" fill=\"" << Hex(Fill) << "\"";
            if (Opacity < 1.0)
                m_Body << " fill-opacity=\"" << Opacity << "\"";
            if (StrokeOpacity > 0.0)
                m_Body << " stroke=\"" << Hex(Stroke) << "\" stroke-opacity=\"" << StrokeOpacity << "\" stroke-width=\"1\"";
            m_Body << "/>\n";
        }

        void Line(double X1, double Y1, double X2, double Y2, unsigned Color, double Width = 1.0,
            double Opacity = 1.0, const char* Dash = nullptr)
        {
            m_Body << "<line x1=\"" << X1 << "\" y1=\"" << Y1 << "\" x2=\"" << X2 << "\" y2=\"" << Y2
                   << "\" stroke=\"" << Hex(Color) << "\" stroke-width=\"" << Width << "\" stroke-opacity=\"" << Opacity << "\"";
            if (Dash != nullptr)
                m_Body << " stroke-dasharray=\"" << Dash << "\"";
            m_Body << "/>\n";
        }

        void Text(double X, double Y, const std::string& Content, unsigned Color, double Size, bool Bold = false,
            const char* Anchor = "start", double Opacity = 1.0)
        {
            m_Body << "<text x=\"" << X << "\" y=\"" << Y << "\" fill=\"" << Hex(Color) << "\" font-size=\"" << Size
                   << "\" text-anchor=\"" << Anchor << "\" dominant-baseline=\"middle\"";
            if (Bold)
                m_Body << " font-weight=\"600\"";
            if (Opacity < 1.0)
                m_Body << " fill-opacity=\"" << Opacity << "\"";
            m_Body << ">" << Escape(Content) << "</text>\n";
        }

        void Save(const char* Path, int Top) const
        {
            std::ofstream File(Path);
            File << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"" << m_Width << "\" height=\"" << m_Height - Top
                 << "\" viewBox=\"0 " << Top << " " << m_Width << " " << m_Height - Top << "\" font-family=\"Inter, DejaVu Sans, sans-serif\">\n"
                 << m_Body.str() << "</svg>\n";
        }

    private:
        int m_Width;
        int m_Height;
        std::ostringstream m_Body;
    };
}

int main(int ArgumentCount, char** Arguments)
{
    const bool Replay = ArgumentCount == 4 && std::strcmp(Arguments[3], "--replay-tray") == 0;
    const bool Tray = Replay || (ArgumentCount == 4 && std::strcmp(Arguments[3], "--tray") == 0);
    if (ArgumentCount != 3 && !Tray)
    {
        std::fprintf(stderr, "usage: render <bars.csv> <out.svg> [--tray|--replay-tray]\n");
        return 2;
    }

    const std::vector<Bar> Bars = ReadBars(Arguments[1]);
    if (Bars.size() < 2)
    {
        std::fprintf(stderr, "not enough bars in %s\n", Arguments[1]);
        return 1;
    }

    const int Count = static_cast<int>(Bars.size());
    const Settings Config;
    Zones::ChartClocks ClocksAt;

    //--------------------------------------------------------------------------
    // The synthetic close-up exercises compact mode and the optional palette.
    auto DisplayBand = [&](int LaneIndex, Band Value)
    {
        const unsigned Factory = LaneBandColor(LaneIndex, Value);
        return BandColor(Factory, Factory, Tray);
    };

    // Classify every bar the way the study does
    //--------------------------------------------------------------------------
    std::vector<Snapshot> States(Count);
    std::vector<Snapshot> Sessions(Count);
    for (int Index = 0; Index < Count; ++Index)
    {
        States[Index] = ClassifyBar(ClocksAt, Bars[Index].Start, BAR_SECONDS, Config);
        Sessions[Index] = States[Index];
        const Instant End = Bars[Index].Start + BAR_SECONDS;
        if (Index + 1 < Count)
            MarkGapAfterBar(ClocksAt, End, Bars[Index + 1].Start, Config, States[Index]);
        else
            MarkClosureAtLiveBarEnd(ClocksAt, End, Config, States[Index]);
    }

    const Instant Now = Bars.back().Start + SECONDS_INTO_LAST_BAR;
    const Outlook Ahead = LookAhead(ClocksAt, Now, Config);
    const Clocks NowClocks = ClocksAt(Now);

    const bool RowEnabled[ROW_COUNT] = { true, true, true };
    const Layout Lanes = BuildLayout(RowEnabled, Config);

    //--------------------------------------------------------------------------
    // Geometry
    //--------------------------------------------------------------------------
    const int Width = Replay ? 1360 : Tray ? 1080 : 2400;
    const int Height = 1360;
    const double LabelLeft = 14;
    const double Left = Tray ? 248 : LabelLeft;
    const double Right = Width - (Tray ? 14 : 96);
    const double PriceTop = 44;
    const double PriceBottom = 846;
    const double TrayTop = 864;
    const double TrayBottom = 1300;
    const double AxisY = 1318;

    const double Spacing = (Right - Left) / (Count + 4);
    auto BarX = [&](int Index) { return Left + Spacing * (Index + 0.5); };

    double Low = Bars[0].Low, High = Bars[0].High;
    for (const Bar& Item : Bars)
    {
        Low = Item.Low < Low ? Item.Low : Low;
        High = Item.High > High ? Item.High : High;
    }
    const double Pad = (High - Low) * 0.08;
    Low -= Pad;
    High += Pad;
    auto PriceY = [&](double Price) { return PriceBottom - (Price - Low) / (High - Low) * (PriceBottom - PriceTop); };

    const double ScaleTop = Lanes.ScaleTop;
    auto TrayY = [&](double Value) { return TrayBottom - Value / ScaleTop * (TrayBottom - TrayTop - 26); };

    Svg Out(Width, Height);
    const unsigned Background = 0x0A0C10;
    const unsigned AxisText = 0x8A94A6;

    Out.Rect(0, 0, Width, Height, Background);
    Out.Rect(0, TrayTop - 9, Width, 1, 0x232A38);

    //--------------------------------------------------------------------------
    // Price graph: session boxes and candles
    //--------------------------------------------------------------------------
    const double Step = 10.0;
    for (double Price = std::ceil(Low / Step) * Step; !Tray && Price <= High; Price += Step)
    {
        char Label[32];
        std::snprintf(Label, sizeof(Label), "%.2f", Price);
        Out.Text(Right + 10, PriceY(Price), Label, AxisText, 13);
    }

    // Time-axis labels every three hours and at each new day
    for (int Index = 0; Index < Count; ++Index)
    {
        LocalTime Time = ToLocalTime(Bars[Index].Start);
        const bool NewDay = Index > 0 && ToLocalTime(Bars[Index - 1].Start).Day != Time.Day;
        if (NewDay)
            Time.Seconds = 0;
        else if (Time.Seconds % (3 * 3600) != 0)
            continue;

        const double X = BarX(Index) - Spacing / 2;
        if (X < 30 || (Tray && X < Left + 20))
            continue;

        static const char* const WEEKDAYS[7] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
        char Label[32];
        if (Time.Seconds == 0)
            std::snprintf(Label, sizeof(Label), "%s %d", WEEKDAYS[Time.Weekday], Time.Day);
        else
            std::snprintf(Label, sizeof(Label), "%02d:00", Time.Seconds / 3600);
        Out.Text(X, AxisY, Label, Time.Seconds == 0 ? 0xD1D5DB : AxisText, 13, Time.Seconds == 0, "middle");
    }

    // Session boxes, as the study draws them on the price graph: sessions
    // before closure marks, ended by a gap across a closed session
    for (int Hub = LANE_SYDNEY; !Tray && Hub <= LANE_NEW_YORK; ++Hub)
    {
        int Start = -1;
        double BoxHigh = 0, BoxLow = 0;
        auto DrawBox = [&](int End, bool Live)
        {
            const double X1 = BarX(Start), X2 = BarX(End);
            const unsigned Color = DisplayBand(Hub, BAND_OPEN);
            Out.Rect(X1, PriceY(BoxHigh), X2 - X1, PriceY(BoxLow) - PriceY(BoxHigh), Color, 0.12, Color, 0.75);
            Out.Text(X1 + 2, PriceY(BoxHigh) - 9, std::string(LaneShortName(Hub)) + (Live ? " live" : ""),
                LaneTextColor(Hub, Tray), 13, true);
            Start = -1;
        };

        for (int Index = 0; Index < Count; ++Index)
        {
            const bool In = InSessionBox(Sessions[Index].Lanes[Hub]);
            if (Start >= 0 && (!In
                || SessionClosedInGap(ClocksAt, Bars[Index - 1].Start + BAR_SECONDS, Bars[Index].Start, Config, Hub)))
                DrawBox(Index - 1, false);
            if (!In)
                continue;

            if (Start < 0)
            {
                Start = Index;
                BoxHigh = Bars[Index].High;
                BoxLow = Bars[Index].Low;
            }
            BoxHigh = Bars[Index].High > BoxHigh ? Bars[Index].High : BoxHigh;
            BoxLow = Bars[Index].Low < BoxLow ? Bars[Index].Low : BoxLow;
        }
        if (Start >= 0)
            DrawBox(Count - 1, true);
    }

    for (int Index = 0; !Tray && Index < Count; ++Index)
    {
        const Bar& Item = Bars[Index];
        const bool Up = Item.Close >= Item.Open;
        const unsigned Color = Up ? 0x26A69A : 0xEF5350;
        const double X = BarX(Index);
        Out.Line(X, PriceY(Item.High), X, PriceY(Item.Low), Color, 1.0);
        const double Top = PriceY(Up ? Item.Close : Item.Open);
        const double Bottom = PriceY(Up ? Item.Open : Item.Close);
        Out.Rect(X - Spacing * 0.32, Top, Spacing * 0.64, Bottom - Top < 1 ? 1 : Bottom - Top, Color);
    }

    if (!Tray)
        Out.Text(Left + 4, 20, "ES  5 min  CME", 0xD1D5DB, 15, true);

    //--------------------------------------------------------------------------
    // Tray: bands, band labels, lane labels and the status line
    //--------------------------------------------------------------------------
    // Sierra Chart fills each bar's full width, so runs of one band are one shape
    auto FillRuns = [&](auto BandAt, double Top, double Bottom, auto ColorOf)
    {
        int Start = 0;
        while (Start < Count)
        {
            const Band Value = BandAt(Start);
            int End = Start;
            while (End + 1 < Count && BandAt(End + 1) == Value)
                ++End;
            if (Value != BAND_NONE)
                Out.Rect(Left + Spacing * Start, Top, Spacing * (End - Start + 1), Bottom - Top, ColorOf(Value));
            Start = End + 1;
        }
    };

    for (int LaneIndex = 0; LaneIndex < LANE_COUNT; ++LaneIndex)
    {
        if (Lanes.LaneVisible[LaneIndex])
            FillRuns([&](int Index) { return States[Index].Lanes[LaneIndex]; }, TrayY(Lanes.LaneTop[LaneIndex]),
                TrayY(Lanes.LaneBottom[LaneIndex]), [&](Band Value) { return DisplayBand(LaneIndex, Value); });
    }
    for (int RowIndex = 0; RowIndex < ROW_COUNT; ++RowIndex)
    {
        if (Lanes.RowVisible[RowIndex])
            FillRuns([&](int Index) { return States[Index].Rows[RowIndex]; }, TrayY(Lanes.RowTop[RowIndex]),
                TrayY(Lanes.RowBottom[RowIndex]),
                [&](Band Value) { return Value == BAND_HOLIDAY ? Colors::HOLIDAY : Colors::WEEKEND; });
    }

    // Band labels, with the study's room checks
    char Status[LANE_COUNT][128];
    int LabelWidth = 0;
    for (int LaneIndex = 0; LaneIndex < LANE_COUNT; ++LaneIndex)
    {
        LaneStatusText(LaneIndex, Ahead.Lanes[LaneIndex], NowClocks, Status[LaneIndex], sizeof(Status[LaneIndex]));
        const int Pixels = static_cast<int>(std::strlen(Status[LaneIndex])) * 8 + 12;
        if (Pixels > LabelWidth)
            LabelWidth = Pixels;
    }
    const int Reserved = Tray ? 0 : static_cast<int>(LabelWidth / Spacing) + 1;
    for (int LaneIndex = 0; LaneIndex < LANE_COUNT; ++LaneIndex)
    {
        if (!Lanes.LaneVisible[LaneIndex])
            continue;

        int Start = Reserved;
        while (Start < Count)
        {
            const Band Value = States[Start].Lanes[LaneIndex];
            int End = Start;
            while (End + 1 < Count && States[End + 1].Lanes[LaneIndex] == Value)
                ++End;

            std::string Word = BandWord(Value);
            if (Value == BAND_HOLIDAY)
                Word = HolidayName(LaneIndex, ClocksAt(Bars[(Start + End) / 2].Start));

            if (!Word.empty() && (End - Start + 1) * Spacing >= Word.size() * 7 + 10)
                Out.Text(BarX((Start + End) / 2), TrayY((Lanes.LaneTop[LaneIndex] + Lanes.LaneBottom[LaneIndex]) / 2),
                    Word, BandTextColor(Value, Tray), 11, false, "middle");
            Start = End + 1;
        }
    }

    for (int LaneIndex = 0; LaneIndex < LANE_COUNT; ++LaneIndex)
    {
        if (!Lanes.LaneVisible[LaneIndex])
            continue;

        const Band Value = Ahead.Lanes[LaneIndex].Now;
        const unsigned Color = Value == BAND_OPEN ? LaneTextColor(LaneIndex, Tray)
            : Value == BAND_HOLIDAY ? Colors::HOLIDAY_TEXT : Colors::MUTED_TEXT;
        const double Y = TrayY((Lanes.LaneTop[LaneIndex] + Lanes.LaneBottom[LaneIndex]) / 2);
        Out.Rect(LabelLeft, Y - 9, std::strlen(Status[LaneIndex]) * 8.3 + 10, 18, Background);
        Out.Text(LabelLeft + 5, Y, Status[LaneIndex], Color, 13, true);
    }

    // The region name the study writes: clock, markets and the bar countdown
    const LocalTime NowTime = ToLocalTime(Now);
    const int Hour = NowTime.Seconds / 3600, Minute = NowTime.Seconds % 3600 / 60, Second = NowTime.Seconds % 60;
    char Title[96], Clock[64];
    StatusTitle(NowClocks, Config, Replay, Title, sizeof(Title));
    if (Tray)
        std::snprintf(Clock, sizeof(Clock), " | %02d:%02d:%02d ET", Hour, Minute, Second);
    else
        std::snprintf(Clock, sizeof(Clock), " | %02d:%02d:%02d ET (%d:%02d:%02d %s)", Hour, Minute, Second,
            Hour % 12 == 0 ? 12 : Hour % 12, Minute, Second, Hour < 12 ? "AM" : "PM");
    char Markets[512];
    MarketsStatusText(Ahead, Config, Markets, sizeof(Markets), Tray);
    char Countdown[32];
    FormatDuration(static_cast<int>(Bars.back().Start + BAR_SECONDS - Now), Countdown, sizeof(Countdown));
    Out.Text(LabelLeft + 4, TrayTop + 6, std::string(Title) + Clock + Markets + " | Bar: " + Countdown, 0xE5E7EB, Tray ? 13 : 15, true);

    Out.Text(Width - 8, Height - 14, Tray ? "Synthetic 5-minute bars  /  ET"
        : "Rendered from the study's session logic on real ES 5-minute bars", Tray ? AxisText : 0x5B6472, 12, false, "end");

    Out.Save(Arguments[2], Tray ? 854 : 0);
    std::printf("%d bars rendered to %s\n", Count, Arguments[2]);
    return 0;
}
