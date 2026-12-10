#include "Styles.h"

namespace bw
{
// Sound preset indices (see BassSynth.h)
enum { kSub = 0, k808 = 1, kReese = 2, kAcid = 3, kPluck = 4, kRubber = 5 };

const std::vector<Style>& getStyles()
{
    // Degrees: 0 R, 1 2nd, 2 3rd, 3 4th, 4 5th, 5 6th, 6 7th, 7 octave, -1 7th below, -3 5th below
    static const std::vector<Style> styles {
        // ------------------------------------------------------------------ TECH HOUSE
        { "Tech House - Offbeat Pump", Genre::TechHouse, 124, 128,
          {
              { "..x...x...x...x.", "..R...R...R...O.", "" },
              { "..x...x...x..xx.", "..R...R...R..O7.", "" },
              { "..x...xo..x...xo", "..R...RO..R...R5", "" },
              { "..x..ox...x..xx.", "..R..OR...R..7O.", "" },
          },
          { { 0, 6.f }, { 7, 2.f }, { 6, 1.f }, { 4, 1.f }, { 2, 0.5f }, { 3, 0.4f } },
          "Minor (Aeolian)", 0.56f, true, false, 1.6f, 0.05f, 0.25f, 0.15f, 0.0f, 0.15f, kRubber },

        { "Tech House - Rolling 3-Note", Genre::TechHouse, 124, 128,
          {
              { ".xxx.xxx.xxx.xxx", ".ROR.RO5.ROR.7OR", "" },
              { ".xxx.xxx.xxx.xox", ".ROR.RO5.ROR.7O5", "" },
              { ".xox.xxx.xox.xxx", ".ROR.RO7.ROR.5OR", "" },
          },
          { { 0, 5.f }, { 7, 3.f }, { 4, 1.2f }, { 6, 1.f }, { 2, 0.4f } },
          "Minor (Aeolian)", 0.55f, true, false, 0.7f, 0.0f, 0.2f, 0.2f, 0.0f, 0.0f, kRubber },

        { "Tech House - Groovy Syncopated", Genre::TechHouse, 124, 128,
          {
              { "..x..x.x..x..xx.", "..R..R.O..7..R?.", "" },
              { "..x..xox..x.oxx.", "..R..R?O..7.?RO.", "" },
              { ".ox..x.x.ox..x.x", ".?R..O.R.?7..R.5", "" },
              { "..x.ox.x..x.ox.o", "..R.?R.O..R.?7.O", "" },
          },
          { { 0, 5.f }, { 7, 2.f }, { 6, 1.5f }, { 4, 1.2f }, { 2, 0.8f }, { 3, 0.6f }, { -1, 0.4f } },
          "Minor (Aeolian)", 0.57f, true, false, 0.9f, 0.08f, 0.35f, 0.2f, 0.0f, 0.25f, kRubber },

        { "Tech House - Minimal One-Note", Genre::TechHouse, 124, 127,
          {
              { "..x....x..x...x.", "..R....R..R...R.", "" },
              { "..x..o.x..x..ox.", "..R..R.R..R..RR.", "" },
              { "..x...x..ox...x.", "..R...R..RR...R.", "" },
          },
          { { 0, 10.f }, { 7, 1.5f }, { 4, 0.5f } },
          "Minor (Aeolian)", 0.56f, true, false, 1.2f, 0.0f, 0.12f, 0.25f, 0.0f, 0.1f, kSub },

        { "Tech House - Bouncy (Fisher/Lake)", Genre::TechHouse, 124, 128,
          {
              { "..x.X.x...x.X.x.", "..R.O.R...R.O.R.", "" },
              { "..x.X.x...x.X.xo", "..R.O.R...R.O.75", "" },
              { "..xoX.x...x.Xox.", "..RRO.R...R.O7R.", "" },
          },
          { { 0, 5.f }, { 7, 3.f }, { 6, 1.f }, { 4, 0.8f } },
          "Minor (Aeolian)", 0.55f, false, false, 0.6f, 0.0f, 0.4f, 0.35f, 0.0f, 0.1f, kRubber },

        // ------------------------------------------------------------------ HOUSE / GARAGE
        { "Bassline House / Garage", Genre::House, 128, 135,
          {
              { "..x...x...x...x.", "..R...O...R...O.", "" },
              { "x.....x..x....x.", "R.....3..5....R.", "" },
              { "..x.o.x...x.o.xo", "..R.O.O...R.O.O7", "" },
          },
          { { 0, 5.f }, { 7, 3.f }, { 4, 1.5f }, { 2, 1.f }, { 6, 1.f } },
          "Minor (Aeolian)", 0.6f, false, false, 1.8f, 0.1f, 0.5f, 0.2f, 0.0f, 0.15f, kReese },

        // ------------------------------------------------------------------ ACID
        { "Acid 303", Genre::Acid, 120, 135,
          {
              { "xx.Xx.xxX.xx.Xxx", "RR.OR.7RR.O5.R3R", ".~.....~......~." },
              { "xxoXx.xxXo.x.Xxo", "RO?OR.7RR?.5.R3O", "...~.......~...." },
              { "x.xXxx.xX.xxoX.x", "R.RORR.7R.O5?R.3", "..~.....~...~..." },
          },
          { { 0, 5.f }, { 7, 2.5f }, { 2, 1.2f }, { 3, 1.f }, { 4, 1.2f }, { 6, 1.2f }, { 1, 0.3f } },
          "Minor (Aeolian)", 0.53f, false, false, 0.75f, 0.25f, 0.35f, 0.3f, 0.0f, 0.3f, kAcid },

        // ------------------------------------------------------------------ TRAP
        { "Trap 808 - Classic", Genre::Trap, 130, 150,
          {
              { "x.....x...x.....", "R.....R...7.....", "..........~....." },
              { "x..x......x..x..", "R..R......O..5..", "" },
              { "x.........x.x...", "R.........3.R...", "............~..." },
              { "x.....x.x.x.x...", "R.....R.2.R.O...", "" },
          },
          { { 0, 6.f }, { 7, 1.5f }, { 6, 1.f }, { 4, 1.f }, { 2, 0.8f }, { 1, 0.4f }, { -3, 0.5f } },
          "Minor (Aeolian)", 0.5f, false, true, 4.f, 0.3f, 0.25f, 0.15f, 0.12f, 0.0f, k808 },

        { "Trap 808 - Bounce", Genre::Trap, 135, 150,
          {
              { "x..x..x.....x...", "R..R..O.....5...", "......~........." },
              { "x.x...x...x..x..", "R.R...7...R..O..", "" },
              { "x..x..x...x.x.x.", "R..R..R...O.5.R.", "..........~....." },
          },
          { { 0, 6.f }, { 7, 2.f }, { 4, 1.f }, { 6, 1.f }, { 2, 0.7f } },
          "Minor (Aeolian)", 0.5f, false, true, 3.f, 0.25f, 0.35f, 0.15f, 0.18f, 0.0f, k808 },

        // ------------------------------------------------------------------ DRILL
        { "UK / NY Drill", Genre::Drill, 138, 145,
          {
              { "x..x..x...x..x..", "R..3..7...O..5..", "~.....~...~....." },
              { "x.....x..x..x...", "R.....O..5..6...", "~........~......" },
              { "x..x....x.x...x.", "R..2....5.3...R.", "...~......~....." },
          },
          { { 0, 5.f }, { 2, 1.5f }, { 4, 1.5f }, { 7, 1.5f }, { 5, 1.f }, { 6, 0.8f }, { 1, 0.6f } },
          "Harmonic Minor", 0.5f, false, true, 3.f, 0.7f, 0.25f, 0.1f, 0.08f, 0.0f, k808 },

        // ------------------------------------------------------------------ PHONK
        { "Phonk / Memphis", Genre::Phonk, 130, 160,
          {
              { "x..x..x...x..x..", "R..R..2...R..O..", "" },
              { "x.....x.x.......", "R.....R.O.......", "" },
              { "x..x..x...x.x.x.", "R..R..2...R.O.5.", "" },
          },
          { { 0, 6.f }, { 1, 1.5f }, { 7, 1.5f }, { 4, 1.f }, { 2, 0.8f } },
          "Phrygian", 0.5f, false, true, 2.f, 0.15f, 0.3f, 0.2f, 0.1f, 0.0f, k808 },
    };
    return styles;
}

const std::vector<Progression>& getProgressions()
{
    static const std::vector<Progression> progs {
        { "One Chord (i)",   { 0 } },
        { "i - VI - VII - i", { 0, -2, -1, 0 } },
        { "i - iv - i - v",   { 0, 3, 0, 4 } },
        { "i - VII - VI - VII", { 0, -1, -2, -1 } },
        { "i - VI - III - VII", { 0, -2, 2, -1 } },
        { "i - i - iv - iv",  { 0, 0, 3, 3 } },
        { "i - ii - i - VII", { 0, 1, 0, -1 } },
    };
    return progs;
}

bool hintToDegree (char c, int& d)
{
    switch (c)
    {
        case 'R': d = 0; return true;
        case '2': d = 1; return true;
        case '3': d = 2; return true;
        case '4': d = 3; return true;
        case '5': d = 4; return true;
        case '6': d = 5; return true;
        case '7': d = 6; return true;
        case 'O': d = 7; return true;
        case 'L': d = -3; return true;
        case 'l': d = -1; return true;
        default: return false;
    }
}

} // namespace bw
