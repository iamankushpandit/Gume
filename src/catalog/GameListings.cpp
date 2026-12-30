// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: Copyright (C) 2026 iamankushpandit <https://github.com/iamankushpandit>
//
// Part of Braino! -- https://github.com/iamankushpandit/Gume
// Free software under GPL-3.0-or-later. Reusing any part of this file, in
// any work, must keep this notice, credit iamankushpandit as the
// author, and stay under the same licence with corresponding source
// offered. See LICENSE and NOTICE.md.

/* Every game's listing, in launcher order. See GameListings.h. */

#include "GameListings.h"

#include "engine/AppRegistry.h"

namespace {

/* 0: MemoryGame */
constexpr AppScoreInfo MEMORY_SCORE = {
    "memory", "Memory", "memBest", "moves", true
};

constexpr AppMetadata MEMORY_METADATA = {
    "memory",
    "Memory",
    "Memory Match",
    "Match pairs.",
    "Memory",
    "Flip cards to find matching pairs.",
    &MEMORY_SCORE,
    LauncherIcon::Memory,
    0,
    true,
    1,
};

/* 1: MoneyGame */
constexpr AppScoreInfo MONEY_SCORE = {
    "money", "Money", "moneyBest", "pts", false
};

constexpr AppMetadata MONEY_METADATA = {
    "money",
    "Money",
    nullptr,
    "Coins and notes.",
    "Money",
    "Coins, notes and change in six currencies.",
    &MONEY_SCORE,
    LauncherIcon::Money,
    1,
    true,
    1,
};

/* 2: FlagGame */
constexpr AppMetadata FLAG_METADATA = {
    "flags",
    "Flags",
    "Guess the Flag",
    "Guess the flag.",
    "Flags",
    "Name the flag, then its capital.",
    nullptr,
    LauncherIcon::Flag,
    2,
    true,
    1,
};

/* 3: MicrokuGame */
constexpr AppScoreInfo MICROKU_SCORE = {
    "microku", "Microku", "microkuBest", "size", false
};

constexpr AppMetadata MICROKU_METADATA = {
    "microku",
    "Microku",
    nullptr,
    "Mini sudoku.",
    "Microku",
    "Solve tiny Sudoku-style boards.",
    &MICROKU_SCORE,
    LauncherIcon::Microku,
    3,
    true,
    1,
};

/* 4: NumberLineGame */
constexpr AppMetadata NUMBER_LINE_METADATA = {
    "numberline",
    "Number Line",
    nullptr,
    "Jump to number.",
    "Number Line",
    "Hop along a number line.",
    nullptr,
    LauncherIcon::NumberLine,
    4,
    true,
    1,
};

/* 5: GreWordsGame */
constexpr AppScoreInfo GRE_WORDS_SCORE = {
    "grewords", "GRE Words", "greBest", "pts", false
};

constexpr AppMetadata GRE_WORDS_METADATA = {
    "grewords",
    "GRE Words",
    nullptr,
    "Vocabulary.",
    "GRE Words",
    "Learn GRE vocabulary.",
    &GRE_WORDS_SCORE,
    LauncherIcon::GreWords,
    5,
    true,
    1,
};

/* 6: TraceGame */
constexpr AppMetadata TRACE_METADATA = {
    "trace",
    "Trace",
    nullptr,
    "ABC abc 123.",
    "Trace",
    "Trace letters, numbers and words.",
    nullptr,
    LauncherIcon::Trace,
    6,
    true,
    2,
};

/* 7: CountingGame */
constexpr AppScoreInfo COUNTING_SCORE = {
    "counting", "Counting", "countBest", "streak", false
};

constexpr AppMetadata COUNTING_METADATA = {
    "counting",
    "Counting",
    nullptr,
    "Tap number.",
    "Counting",
    "Count objects, tap the number.",
    &COUNTING_SCORE,
    LauncherIcon::Counting,
    7,
    true,
    1,
};

/* 8: TicTacToeGame */
constexpr AppMetadata TIC_TAC_TOE_METADATA = {
    "tictactoe",
    "Tic-Tac-Toe",
    nullptr,
    "Classic grid.",
    "Tic-Tac-Toe",
    "Play Xs and Os on a 3x3 board.",
    nullptr,
    LauncherIcon::TicTacToe,
    8,
    true,
    1,
};

/* 9: MathGame */
constexpr AppScoreInfo MATH_SCORE = {
    "math", "Math", "mathBest", "pts", false
};

constexpr AppMetadata MATH_METADATA = {
    "math",
    "Math",
    nullptr,
    "Sums and word problems.",
    "Math",
    "Sums and word problems, timed.",
    &MATH_SCORE,
    LauncherIcon::Math,
    9,
    true,
    1,
};

/* 10: MultiplicationGame */
constexpr AppScoreInfo MULTIPLICATION_SCORE = {
    "multiply", "Multiply", "multBest", "pts", false
};

constexpr AppMetadata MULTIPLICATION_METADATA = {
    "multiply",
    "Multiply",
    "Multiplication",
    "Times tables.",
    "Multiply",
    "Times tables, then division.",
    &MULTIPLICATION_SCORE,
    LauncherIcon::Multiplication,
    10,
    true,
    1,
};

/* 11: TimeGame */
constexpr AppScoreInfo TIME_GAME_SCORE = {
    "time", "Time", "timeBest", "pts", false
};

constexpr AppMetadata TIME_GAME_METADATA = {
    "time",
    "Time",
    nullptr,
    "Read clocks.",
    "Time",
    "Read the clock and pick the time.",
    &TIME_GAME_SCORE,
    LauncherIcon::Time,
    11,
    true,
    1,
};

/* 12: WhackAMoleGame */
constexpr AppScoreInfo WHACK_A_MOLE_SCORE = {
    "whack", "Whack", "whackBest", "pts", false
};

constexpr AppMetadata WHACK_A_MOLE_METADATA = {
    "whack",
    "Whack",
    "Whack A Mole",
    "Hit targets.",
    "Whack",
    "Tap the mole before it escapes.",
    &WHACK_A_MOLE_SCORE,
    LauncherIcon::WhackAMole,
    12,
    true,
    1,
};

/* 13: CinnamonGame */
constexpr AppScoreInfo CINNAMON_SCORE = {
    "cinnamon", "Cinnamon", "cinnamonBest", "steps", false
};

constexpr AppMetadata CINNAMON_METADATA = {
    "cinnamon",
    "Cinnamon",
    "Cinnamon Says",
    "Repeat pattern.",
    "Cinnamon",
    "Watch the pattern, then repeat it.",
    &CINNAMON_SCORE,
    LauncherIcon::Cinnamon,
    13,
    true,
    1,
};

/* 14: ShapeColorGame */
constexpr AppScoreInfo SHAPE_COLOR_SCORE = {
    "shapecolor", "Shapes", "shapeBest", "taps", true
};

constexpr AppMetadata SHAPE_COLOR_METADATA = {
    "shapecolor",
    "Shapes",
    "Shape & Color",
    "Match outlines.",
    "Shapes",
    "Shapes by outline, sides, name and turn.",
    &SHAPE_COLOR_SCORE,
    LauncherIcon::ShapeColor,
    14,
    true,
    1,
};

/* 15: FractionGame */
constexpr AppScoreInfo FRACTION_SCORE = {
    "fractions", "Fractions", "fracBest", "pts", false
};

constexpr AppMetadata FRACTION_METADATA = {
    "fractions",
    "Fractions",
    nullptr,
    "Pie slices.",
    "Fractions",
    "Match the pie chart.",
    &FRACTION_SCORE,
    LauncherIcon::Fractions,
    15,
    true,
    1,
};

/* 16: MazeGame */
constexpr AppScoreInfo MAZE_SCORE = {
    "maze", "Maze", "mazeLevel", "lvl", false
};

constexpr AppMetadata MAZE_METADATA = {
    "maze",
    "Maze",
    nullptr,
    "Drag dot.",
    "Maze",
    "Drag the dot to the exit.",
    &MAZE_SCORE,
    LauncherIcon::Maze,
    16,
    true,
    1,
};

/* 17: SortGame */
constexpr AppScoreInfo SORT_SCORE = {
    "sort", "Sorting", "sortBest", "pts", false
};

constexpr AppMetadata SORT_METADATA = {
    "sort",
    "Sorting",
    nullptr,
    "Order nums.",
    "Sorting",
    "Order numbers up or down.",
    &SORT_SCORE,
    LauncherIcon::Sort,
    17,
    true,
    1,
};

/* 18: ColorMixGame */
constexpr AppScoreInfo COLOR_MIX_SCORE = {
    "colormix", "Color Mix", "mixBest", "pts", false
};

constexpr AppMetadata COLOR_MIX_METADATA = {
    "colormix",
    "Color Mix",
    nullptr,
    "Mix colors.",
    "Color Mix",
    "Mix two colours.",
    &COLOR_MIX_SCORE,
    LauncherIcon::ColorMix,
    18,
    true,
    1,
};

/* 19: SlidingPuzzleGame */
constexpr AppMetadata SLIDING_PUZZLE_METADATA = {
    "slide",
    "Slide",
    "Slide Puzzle",
    "Number puzzle.",
    "Slide",
    "Slide tiles into order.",
    nullptr,
    LauncherIcon::SlidingPuzzle,
    19,
    true,
    1,
};

/* 20: OddOneOutGame */
constexpr AppScoreInfo ODD_ONE_OUT_SCORE = {
    "oddone", "Odd One", "oddRun", "right", false
};

constexpr AppMetadata ODD_ONE_OUT_METADATA = {
    "oddone",
    "Odd One",
    "Odd One Out",
    "Find different.",
    "Odd One",
    "Timed runs, or Practice with no clock.",
    &ODD_ONE_OUT_SCORE,
    LauncherIcon::OddOneOut,
    20,
    true,
    2,
};

/* 21: ObjectAddGame */
constexpr AppMetadata OBJECT_ADD_METADATA = {
    "shapearith",
    "Shape Arith",
    nullptr,
    "Add & subtract.",
    "Shape Arith",
    "Add and take away shapes.",
    nullptr,
    LauncherIcon::ObjectAdd,
    21,
    true,
    1,
};

/* 22: FingerCountGame */
constexpr AppMetadata FINGER_COUNT_METADATA = {
    "fingers",
    "Fingers",
    "Finger Counting",
    "Count on hands.",
    "Fingers",
    "Count on two hands.",
    nullptr,
    LauncherIcon::FingerCount,
    22,
    true,
    2,
};

/* 23: SequenceGame */
constexpr AppMetadata SEQUENCE_METADATA = {
    "calendar",
    "Calendar",
    nullptr,
    "Days & months.",
    "Calendar",
    "Days and months in order.",
    nullptr,
    LauncherIcon::Sequence,
    23,
    true,
    1,
};

/* 24: StatesGame */
constexpr AppScoreInfo STATES_SCORE = {
    "states", "US States", "stateBest", "pts", false
};

constexpr AppMetadata STATES_METADATA = {
    "states",
    "US States",
    nullptr,
    "States & capitals.",
    "US States",
    "US states and their capitals.",
    &STATES_SCORE,
    LauncherIcon::States,
    24,
    true,
    1,
};

/* 25: StateFlagGame */
constexpr AppScoreInfo STATE_FLAG_SCORE = {
    "stateflags", "State Flags", "sflagBest", "pts", false
};

constexpr AppMetadata STATE_FLAG_METADATA = {
    "stateflags",
    "State Flags",
    nullptr,
    "Name the flag.",
    "State Flags",
    "Name the state flag, then capital.",
    &STATE_FLAG_SCORE,
    LauncherIcon::StateFlag,
    25,
    true,
    1,
};

/* 26: StateMapGame */
constexpr AppScoreInfo STATE_MAP_SCORE = {
    "statemaps", "State Maps", "smapBest", "pts", false
};

constexpr AppMetadata STATE_MAP_METADATA = {
    "statemaps",
    "State Maps",
    nullptr,
    "Name the outline.",
    "State Maps",
    "Name the state outline, then capital.",
    &STATE_MAP_SCORE,
    LauncherIcon::StateMap,
    26,
    true,
    1,
};

/* 27: PercentCircleGame */
constexpr AppScoreInfo PERCENT_SCORE = {
    "percent", "Percent", "pctBest", "pts", false
};

constexpr AppMetadata PERCENT_METADATA = {
    "percent",
    "Percent",
    nullptr,
    "Circle parts.",
    "Percent",
    "Percentages on a circle.",
    &PERCENT_SCORE,
    LauncherIcon::Percent,
    27,
    true,
    1,
};

/* 28: DiceGame */
constexpr AppMetadata DICE_METADATA = {
    "dice",
    "Dice",
    nullptr,
    "Roll the dice.",
    "Dice",
    "Throw one, two or three dice.",
    nullptr,
    LauncherIcon::Dice,
    28,
    true,
    1,
};

/* 29: CoinFlipGame */
constexpr AppMetadata COIN_FLIP_METADATA = {
    "coinflip",
    "Coin Flip",
    nullptr,
    "Heads or tails.",
    "Coin Flip",
    "Spin a coin, best of 1, 3 or 5.",
    nullptr,
    LauncherIcon::CoinFlip,
    29,
    true,
    1,
};

/* 30: ElementsGame */
constexpr AppScoreInfo ELEMENTS_SCORE = {
    "elements", "Elements", "elemBest", "pts", false
};

constexpr AppMetadata ELEMENTS_METADATA = {
    "elements",
    "Elements",
    nullptr,
    "Periodic table.",
    "Elements",
    "Explore the periodic table.",
    &ELEMENTS_SCORE,
    LauncherIcon::Elements,
    30,
    true,
    1,
};

/* 31: PianoGame */
constexpr AppMetadata PIANO_METADATA = {
    "piano",
    "Piano",
    nullptr,
    "Play a tune.",
    "Piano",
    "One octave. Tap a key, hear a note.",
    nullptr,
    LauncherIcon::Piano,
    31,
    true,
    1,
};

/* 32: ChessGame */
constexpr AppMetadata CHESS_METADATA = {
    "chess",
    "Chess",
    nullptr,
    "Friend or computer.",
    "Chess",
    "A friend or the computer. Tap to see moves.",
    nullptr,
    LauncherIcon::Chess,
    32,
    true,
    3,
};

/* 33: SeaBattleGame */
constexpr AppMetadata SEA_BATTLE_METADATA = {
    "seabattle",
    "Sea Battle",
    nullptr,
    "Sink the fleet.",
    "Sea Battle",
    "Two players. Hunt the hidden ships.",
    nullptr,
    LauncherIcon::SeaBattle,
    33,
    true,
    1,
};

/* 34: CursiveGame */
constexpr AppScoreInfo CURSIVE_SCORE = {
    "cursive", "Cursive", "curTrace", "traced", false
};

constexpr AppMetadata CURSIVE_METADATA = {
    "cursive",
    "Cursive",
    nullptr,
    "Joined-up letters.",
    "Cursive",
    "Trace joined-up letters and words.",
    &CURSIVE_SCORE,
    LauncherIcon::Cursive,
    34,
    true,
    1,
};

/* 35: LudoGame */
constexpr AppMetadata LUDO_METADATA = {
    "ludo",
    "Ludo",
    nullptr,
    "Race home.",
    "Ludo",
    "Race four tokens home. Play friends or CPU.",
    nullptr,
    LauncherIcon::Ludo,
    35,
    true,
    1,
};

/* 36: BackgammonGame */
constexpr AppMetadata BACKGAMMON_METADATA = {
    "backgammon",
    "Backgammon",
    nullptr,
    "Vs friend or computer.",
    "Backgammon",
    "Race your 15 checkers home and off.",
    nullptr,
    LauncherIcon::Backgammon,
    36,
    true,
    1,
};

/* 37: GoGame */
constexpr AppScoreInfo GO_SCORE = {
    "go", "Go", "goWins", "wins", false
};

constexpr AppMetadata GO_METADATA = {
    "go",
    "Go",
    nullptr,
    "Vs friend, computer or nearby.",
    "Go",
    "Surround to capture. 9x9, five rule sets.",
    &GO_SCORE,
    LauncherIcon::Go,
    37,
    true,
    1,
};

/* 38: SpaceGame */
constexpr AppScoreInfo SPACE_SCORE = {
    "space", "Space", "spaceBest", "pts", false
};

constexpr AppMetadata SPACE_METADATA = {
    "space",
    "Space",
    "Space Quiz",
    "Planets & the air above.",
    "Space",
    "The solar system, and the air above us.",
    &SPACE_SCORE,
    LauncherIcon::Space,
    38,
    true,
    1,
};

/* 39: RomanGame */
constexpr AppScoreInfo ROMAN_SCORE = {
    "roman", "Roman", "romanBest", "pts", false
};

constexpr AppMetadata ROMAN_METADATA = {
    "roman",
    "Roman",
    "Roman Numerals",
    "Read them and write them.",
    "Roman",
    "Read and write Roman numerals.",
    &ROMAN_SCORE,
    LauncherIcon::Roman,
    39,
    true,
    1,
};

/* 40: PencilMathGame */
constexpr AppScoreInfo PENCIL_MATH_SCORE = {
    "pencilmath", "Pencil Math", "pencilBest", "stars", false
};

constexpr AppMetadata PENCIL_MATH_METADATA = {
    "pencilmath",
    "Pencil Math",
    "Pencil",
    "Every step by hand.",
    "Pencil Math",
    "Add, take away, times, divide, step by step.",
    &PENCIL_MATH_SCORE,
    LauncherIcon::PencilMath,
    40,
    true,
    1,
};

/* 41: SignGame */
constexpr AppScoreInfo SIGN_SCORE = {
    "signs", "Sign ABC", "signBest", "in a row", false
};

constexpr AppMetadata SIGN_METADATA = {
    "signs",
    "Sign ABC",
    nullptr,
    "Hand alphabet A to Z.",
    "Sign ABC",
    "Learn the ASL hand alphabet, A to Z.",
    &SIGN_SCORE,
    LauncherIcon::Signs,
    41,
    true,
    1,
};

/* 42: CircuitsGame */
constexpr AppScoreInfo CIRCUITS_SCORE = {
    "circuits", "Circuits", "circBest", "pts", false
};

constexpr AppMetadata CIRCUITS_METADATA = {
    "circuits",
    "Circuits",
    nullptr,
    "Build & power.",
    "Circuits",
    "Build a circuit, then switch it on.",
    &CIRCUITS_SCORE,
    LauncherIcon::Circuits,
    42,
    true,
    1,
};

/* 43: WordSearchGame */
constexpr AppScoreInfo WORD_SEARCH_SCORE = {
    "wordsearch", "Word Search", "wsBest", "pts", false
};

constexpr AppMetadata WORD_SEARCH_METADATA = {
    "wordsearch",
    "Word Search",
    nullptr,
    "Find hidden words.",
    "Word Search",
    "Find every word hidden in the letters.",
    &WORD_SEARCH_SCORE,
    LauncherIcon::WordSearch,
    43,
    true,
    2,
};

/* 44: MancalaGame */
constexpr AppMetadata MANCALA_METADATA = {
    "mancala",
    "Mancala",
    nullptr,
    "Sow & capture.",
    "Mancala",
    "Sow seeds round the board; fill your store.",
    nullptr,
    LauncherIcon::Mancala,
    44,
    true,
    1,
};

/* 45: MosaicGame */
constexpr AppScoreInfo MOSAIC_SCORE = {
    "mosaic", "Mosaic", "mosaicBest", "pts", false
};

constexpr AppMetadata MOSAIC_METADATA = {
    "mosaic",
    "Mosaic",
    nullptr,
    "Build a tile wall.",
    "Mosaic",
    "Pick tiles, fill rows, build a bright wall.",
    &MOSAIC_SCORE,
    LauncherIcon::Mosaic,
    45,
    true,
    1,
};

/* 46: MirabbleGame */
constexpr AppMetadata MIRABBLE_METADATA = {
    "mirabble",
    "Mirabble",
    nullptr,
    "Word tiles for two.",
    "Mirabble",
    "Build words from letter tiles, near or far.",
    nullptr,
    LauncherIcon::Mirabble,
    46,
    true,
    1,
};

/* 47: MicroPolyGame */
constexpr AppMetadata MICROPOLY_METADATA = {
    "micropoly",
    "Vepoly",
    nullptr,
    "Buy, build, collect.",
    "Vepoly",
    "Buy streets, build houses, collect rent.",
    nullptr,
    LauncherIcon::MicroPoly,
    47,
    true,
    1,
};

/* 48: SpanishGame */
constexpr AppScoreInfo SPANISH_SCORE = {
    "spanish", "Spanish", "spanishBest", "pts", false
};

constexpr AppMetadata SPANISH_METADATA = {
    "spanish",
    "Spanish",
    nullptr,
    "First words.",
    "Spanish",
    "First words in Spanish, both ways round.",
    &SPANISH_SCORE,
    LauncherIcon::Spanish,
    48,
    true,
    1,
};

/* 49: CrosswordGame */
constexpr AppScoreInfo CROSSWORD_SCORE = {
    "crossword", "Crossword", "cwBest", "pts", false
};

constexpr AppMetadata CROSSWORD_METADATA = {
    "crossword",
    "Crossword",
    nullptr,
    "Fill in the words.",
    "Crossword",
    "Read each clue and spell the word.",
    &CROSSWORD_SCORE,
    LauncherIcon::Crossword,
    49,
    true,
    1,
};

/* 50: BotanyGame */
constexpr AppScoreInfo BOTANY_SCORE = {
    "botany", "Botany", "botanyBest", "pts", false
};

constexpr AppMetadata BOTANY_METADATA = {
    "botany",
    "Botany",
    "Botany",
    "How plants live and grow.",
    "Botany",
    "Plants: their parts, needs and seeds.",
    &BOTANY_SCORE,
    LauncherIcon::Botany,
    50,
    true,
    1,
};

/* 51: HumanBodyGame */
constexpr AppScoreInfo HUMANBODY_SCORE = {
    "humanbody", "Human Body", "humanbodyBest", "pts", false
};

constexpr AppMetadata HUMANBODY_METADATA = {
    "humanbody",
    "Human Body",
    nullptr,
    "Organs & bones.",
    "Human Body",
    "Organs, bones, senses and staying well.",
    &HUMANBODY_SCORE,
    LauncherIcon::HumanBody,
    51,
    true,
    1,
};

/* 52: AnimalsGame */
constexpr AppScoreInfo ANIMALS_SCORE = {
    "animals", "Animals", "animalsBest", "pts", false
};

constexpr AppMetadata ANIMALS_METADATA = {
    "animals",
    "Animals",
    nullptr,
    "How they live.",
    "Animals",
    "Groups, babies, food, homes and life cycles.",
    &ANIMALS_SCORE,
    LauncherIcon::Animals,
    52,
    true,
    1,
};

/* 53: MixBagGame */
constexpr AppScoreInfo MIXBAG_SCORE = {
    "mixbag", "Mix Bag", "mixTimeBest", "right", false
};

constexpr AppMetadata MIXBAG_METADATA = {
    "mixbag",
    "Mix Bag",
    nullptr,
    "Every quiz, mixed.",
    "Mix Bag",
    "Questions from every quiz, mixed together.",
    &MIXBAG_SCORE,
    LauncherIcon::MixBag,
    53,
    true,
    1,
};

/* 54: BodySystemsGame */
constexpr AppScoreInfo BODYSYSTEMS_SCORE = {
    "bodysystems", "Body Systems", "bodysysBest", "pts", false
};

constexpr AppMetadata BODYSYSTEMS_METADATA = {
    "bodysystems",
    "Body Systems",
    nullptr,
    "How it works together.",
    "Body Systems",
    "Heart, lungs, nerves and more, as a team.",
    &BODYSYSTEMS_SCORE,
    LauncherIcon::BodySystems,
    54,
    true,
    1,
};

}   // namespace

const AppMetadata& memoryAppMetadata() {
    return MEMORY_METADATA;
}
const AppMetadata& moneyAppMetadata() {
    return MONEY_METADATA;
}
const AppMetadata& flagAppMetadata() {
    return FLAG_METADATA;
}
const AppMetadata& microkuAppMetadata() {
    return MICROKU_METADATA;
}
const AppMetadata& numberLineAppMetadata() {
    return NUMBER_LINE_METADATA;
}
const AppMetadata& greWordsAppMetadata() {
    return GRE_WORDS_METADATA;
}
const AppMetadata& traceAppMetadata() {
    return TRACE_METADATA;
}
const AppMetadata& countingAppMetadata() {
    return COUNTING_METADATA;
}
const AppMetadata& ticTacToeAppMetadata() {
    return TIC_TAC_TOE_METADATA;
}
const AppMetadata& mathAppMetadata() {
    return MATH_METADATA;
}
const AppMetadata& multiplicationAppMetadata() {
    return MULTIPLICATION_METADATA;
}
const AppMetadata& timeGameAppMetadata() {
    return TIME_GAME_METADATA;
}
const AppMetadata& whackAMoleAppMetadata() {
    return WHACK_A_MOLE_METADATA;
}
const AppMetadata& cinnamonAppMetadata() {
    return CINNAMON_METADATA;
}
const AppMetadata& shapeColorAppMetadata() {
    return SHAPE_COLOR_METADATA;
}
const AppMetadata& fractionAppMetadata() {
    return FRACTION_METADATA;
}
const AppMetadata& mazeAppMetadata() {
    return MAZE_METADATA;
}
const AppMetadata& sortAppMetadata() {
    return SORT_METADATA;
}
const AppMetadata& colorMixAppMetadata() {
    return COLOR_MIX_METADATA;
}
const AppMetadata& slidingPuzzleAppMetadata() {
    return SLIDING_PUZZLE_METADATA;
}
const AppMetadata& oddOneOutAppMetadata() {
    return ODD_ONE_OUT_METADATA;
}
const AppMetadata& objectAddAppMetadata() {
    return OBJECT_ADD_METADATA;
}
const AppMetadata& fingerCountAppMetadata() {
    return FINGER_COUNT_METADATA;
}
const AppMetadata& sequenceAppMetadata() {
    return SEQUENCE_METADATA;
}
const AppMetadata& statesAppMetadata() {
    return STATES_METADATA;
}
const AppMetadata& stateFlagAppMetadata() {
    return STATE_FLAG_METADATA;
}
const AppMetadata& stateMapAppMetadata() {
    return STATE_MAP_METADATA;
}
const AppMetadata& percentCircleAppMetadata() {
    return PERCENT_METADATA;
}
const AppMetadata& diceAppMetadata() {
    return DICE_METADATA;
}
const AppMetadata& coinFlipAppMetadata() {
    return COIN_FLIP_METADATA;
}
const AppMetadata& elementsAppMetadata() {
    return ELEMENTS_METADATA;
}
const AppMetadata& pianoAppMetadata() {
    return PIANO_METADATA;
}
const AppMetadata& chessAppMetadata() {
    return CHESS_METADATA;
}
const AppMetadata& seaBattleAppMetadata() {
    return SEA_BATTLE_METADATA;
}
const AppMetadata& cursiveAppMetadata() {
    return CURSIVE_METADATA;
}
const AppMetadata& ludoAppMetadata() {
    return LUDO_METADATA;
}
const AppMetadata& backgammonAppMetadata() {
    return BACKGAMMON_METADATA;
}
const AppMetadata& goAppMetadata() {
    return GO_METADATA;
}
const AppMetadata& spaceAppMetadata() {
    return SPACE_METADATA;
}
const AppMetadata& romanAppMetadata() {
    return ROMAN_METADATA;
}
const AppMetadata& pencilMathAppMetadata() {
    return PENCIL_MATH_METADATA;
}
const AppMetadata& signAppMetadata() {
    return SIGN_METADATA;
}
const AppMetadata& circuitsAppMetadata() {
    return CIRCUITS_METADATA;
}
const AppMetadata& wordSearchAppMetadata() {
    return WORD_SEARCH_METADATA;
}
const AppMetadata& mancalaAppMetadata() {
    return MANCALA_METADATA;
}
const AppMetadata& mosaicAppMetadata() {
    return MOSAIC_METADATA;
}
const AppMetadata& mirabbleAppMetadata() {
    return MIRABBLE_METADATA;
}
const AppMetadata& microPolyAppMetadata() {
    return MICROPOLY_METADATA;
}
const AppMetadata& spanishAppMetadata() {
    return SPANISH_METADATA;
}
const AppMetadata& crosswordAppMetadata() {
    return CROSSWORD_METADATA;
}
const AppMetadata& botanyAppMetadata() {
    return BOTANY_METADATA;
}
const AppMetadata& humanBodyAppMetadata() {
    return HUMANBODY_METADATA;
}
const AppMetadata& animalsAppMetadata() {
    return ANIMALS_METADATA;
}
const AppMetadata& mixBagAppMetadata() {
    return MIXBAG_METADATA;
}
const AppMetadata& bodySystemsAppMetadata() {
    return BODYSYSTEMS_METADATA;
}
