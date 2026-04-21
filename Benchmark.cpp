#include <iostream>
#include <fstream>
#include <vector>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <string>
#include <iomanip>
#include <sstream>
#include "Benchmark.h"
#include "Game.h"
#include "minimax.h"
#include "MCTS.h"

using namespace std;

// --- Helpers -----------------------------------------------------------------

static string playerTypeToString(PlayerType t) {
    switch (t) {
    case PlayerType::MINIMAX: return "Minimax";
    case PlayerType::MCTS:    return "MCTS";
    case PlayerType::RANDOM:  return "Random";
    case PlayerType::HUMAN:   return "Human";
    }
    return "Unknown";
}

static PlayerConfig randomAIConfig() {
    PlayerConfig cfg;
    if (rand() % 2 == 0) {
        cfg.type = PlayerType::MINIMAX;
        cfg.param = 3 + rand() % 7;  // depth 3 to 10
    }
    else {
        cfg.type = PlayerType::MCTS;
        int options[] = { 500, 1000, 2000, 5000, 10000,20000 };
        cfg.param = options[rand() % 5];
    }
    return cfg;
}

// Make one move, return elapsed time in ms
static double makeMove(char board[6][7], char color, const PlayerConfig& cfg) {
    auto start = chrono::high_resolution_clock::now();

    if (cfg.type == PlayerType::MINIMAX) {
        Move mv = findBestMoveMinimax(board, color, cfg.param);
        board[mv.row][mv.col] = color;

    }
    else if (cfg.type == PlayerType::MCTS) {
        int col = findBestMoveMCTS(board, color, cfg.param);
        int row = getNextOpenRow(board, col);
        board[row][col] = color;

    }
    else if (cfg.type == PlayerType::RANDOM) {
        vector<int> valid;
        for (int c = 0; c < 7; ++c)
            if (isValidLocation(board, c))
                valid.push_back(c);
        int col = valid[rand() % valid.size()];
        int row = getNextOpenRow(board, col);
        board[row][col] = color;

    }
    else if (cfg.type == PlayerType::HUMAN) {
        Move mv = playermove(board);
        board[mv.row][mv.col] = color;
    }

    auto end = chrono::high_resolution_clock::now();
    return chrono::duration<double, milli>(end - start).count();
}

// --- Core game loop ----------------------------------------------------------

static GameRecord playGame(const string& mode, const string& pseudo,int gameNumber,const PlayerConfig& p1cfg, char p1Color,
    const PlayerConfig& p2cfg, char p2Color,char startingPlayer,bool showBoard) {
    char board[6][7];
    resetBoard(board);

    GameRecord rec;
    rec.gameNumber = gameNumber;
    rec.pseudo = pseudo;
    rec.mode = mode;
    rec.player1Type = playerTypeToString(p1cfg.type);
    rec.player2Type = playerTypeToString(p2cfg.type);
    rec.player1Param = p1cfg.param;
    rec.player2Param = p2cfg.param;
    rec.player1Color = p1Color;
    rec.player2Color = p2Color;
    rec.firstPlayer = startingPlayer;
    rec.winner = 'D';
    rec.player1Won = 0;
    rec.player2Won = 0;
    rec.draw = 0;
    rec.totalMoves = 0;
    rec.avgTimePlayer1Ms = 0.0;
    rec.avgTimePlayer2Ms = 0.0;

    int countP1 = 0, countP2 = 0;
    char current = startingPlayer;

    if (showBoard) show(board);

    while (true) {
        if (current == p1Color) {
            rec.avgTimePlayer1Ms += makeMove(board, p1Color, p1cfg);
            countP1++;
        }
        else {
            rec.avgTimePlayer2Ms += makeMove(board, p2Color, p2cfg);
            countP2++;
        }
        rec.totalMoves++;

        if (showBoard) show(board);

        char winner = checkWinner(board);
        if (winner != ' ') { rec.winner = winner; break; }
        if (!isMoveLeft(board)) { rec.winner = 'D'; break; }

        current = (current == 'X') ? 'O' : 'X';
    }

    // Compute averages
    if (countP1 > 0) rec.avgTimePlayer1Ms /= countP1;
    if (countP2 > 0) rec.avgTimePlayer2Ms /= countP2;

    // Fill win/draw flags — easy to use in Excel
    if (rec.winner == p1Color) rec.player1Won = 1;
    else if (rec.winner == p2Color) rec.player2Won = 1;
    else                            rec.draw = 1;

    return rec;
}

// --- CSV ---------------------------------------------------------------------

static void saveCSV(const vector<GameRecord>& records, const string& filename) {
    ofstream file(filename);
    if (!file.is_open()) {
        cerr << "Error: could not open file: " << filename << "\n";
        return;
    }

    // sep= tells Excel which separator to use automatically
    file << "sep=;\n";
    file << "game_id;pseudo;mode;"
        << "player1_type;player1_param;player1_color;"
        << "player2_type;player2_param;player2_color;"
        << "first_player;winner;"
        << "player1_won;player2_won;draw;"
        << "total_moves;"
        << "avg_time_p1_ms;avg_time_p2_ms\n";

    file << fixed << setprecision(3);

    for (const auto& r : records) {
        file << r.gameNumber << ";"
            << r.pseudo << ";"
            << r.mode << ";"
            << r.player1Type << ";"
            << r.player1Param << ";"
            << r.player1Color << ";"
            << r.player2Type << ";"
            << r.player2Param << ";"
            << r.player2Color << ";"
            << r.firstPlayer << ";"
            << r.winner << ";"
            << r.player1Won << ";"
            << r.player2Won << ";"
            << r.draw << ";"
            << r.totalMoves << ";"
            << r.avgTimePlayer1Ms << ";"
            << r.avgTimePlayer2Ms << "\n";
    }
    file.close();
    cout << "Results saved to: " << filename << "\n";
}

// --- AI vs AI ----------------------------------------------------------------

void runBenchmarkAIvsAI(const string& outputFile) {
    cout << "\n--- Benchmark: AI vs AI ---\n";

    int numGames, minimaxDepth, mctsIterations;
    cout << "Number of games [100]: ";   cin >> numGames;
    cout << "Minimax depth [6]: ";       cin >> minimaxDepth;
    cout << "MCTS iterations [10000]: "; cin >> mctsIterations;

    PlayerConfig minimaxCfg = { PlayerType::MINIMAX, minimaxDepth };
    PlayerConfig mctsCfg = { PlayerType::MCTS,    mctsIterations };

    vector<GameRecord> records;
    records.reserve(numGames);

    int minimaxWins = 0, mctsWins = 0, draws = 0;

    for (int i = 1; i <= numGames; ++i) {
        // Alternate colors each game
        // Odd games  : Minimax=X, MCTS=O
        // Even games : MCTS=X,    Minimax=O
        PlayerConfig p1cfg, p2cfg;
        if (i % 2 == 1) {
            p1cfg = minimaxCfg;
            p2cfg = mctsCfg;
        }
        else {
            p1cfg = mctsCfg;
            p2cfg = minimaxCfg;
        }

        GameRecord rec = playGame("AIvsAI", "", i,
            p1cfg, 'X',
            p2cfg, 'O',
            'X', false);
        records.push_back(rec);

        // Identify who won for the summary
        bool minimaxIsP1 = (i % 2 == 1);
        if (rec.draw == 1)                               draws++;
        else if (minimaxIsP1 && rec.player1Won == 1)          minimaxWins++;
        else if (!minimaxIsP1 && rec.player2Won == 1)         minimaxWins++;
        else                                                   mctsWins++;

        cout << "Game " << i << "/" << numGames
            << " | Winner: " << rec.winner
            << " | Moves: " << rec.totalMoves
            << " | P1 (" << rec.player1Type << ") avg: "
            << fixed << setprecision(2) << rec.avgTimePlayer1Ms << "ms"
            << " | P2 (" << rec.player2Type << ") avg: "
            << rec.avgTimePlayer2Ms << "ms\n";
    }

    cout << "\n--- Summary ---\n";
    cout << "Minimax wins : " << minimaxWins << "\n";
    cout << "MCTS wins    : " << mctsWins << "\n";
    cout << "Draws        : " << draws << "\n";

    saveCSV(records, outputFile);
}

// --- AI vs Random ------------------------------------------------------------

void runBenchmarkAIvsRandom(const string& outputFile) {
    cout << "\n--- Benchmark: AI vs Random ---\n";

    int aiChoice, numGames, param;
    cout << "AI type (1=Minimax, 2=MCTS): "; cin >> aiChoice;
    cout << "Number of games [100]: ";        cin >> numGames;
    if (aiChoice == 1) {
        cout << "Minimax depth [6]: ";        cin >> param;
    }
    else {
        cout << "MCTS iterations [10000]: ";  cin >> param;
    }

    PlayerConfig aiCfg = { aiChoice == 1 ? PlayerType::MINIMAX
                                           : PlayerType::MCTS, param };
    PlayerConfig rndCfg = { PlayerType::RANDOM, 0 };

    vector<GameRecord> records;
    records.reserve(numGames);

    int aiWins = 0, rndWins = 0, draws = 0;

    for (int i = 1; i <= numGames; ++i) {
        // Alternate colors
        PlayerConfig p1cfg = (i % 2 == 1) ? aiCfg : rndCfg;
        PlayerConfig p2cfg = (i % 2 == 1) ? rndCfg : aiCfg;

        GameRecord rec = playGame("AIvsRandom", "", i,
            p1cfg, 'X',
            p2cfg, 'O',
            'X', false);
        records.push_back(rec);

        bool aiIsP1 = (i % 2 == 1);
        if (rec.draw == 1)                        draws++;
        else if (aiIsP1 && rec.player1Won == 1)       aiWins++;
        else if (!aiIsP1 && rec.player2Won == 1)       aiWins++;
        else                                            rndWins++;

        cout << "Game " << i << "/" << numGames
            << " | Winner: " << rec.winner
            << " | Moves: " << rec.totalMoves << "\n";
    }

    cout << "\n--- Summary ---\n";
    cout << "AI wins     : " << aiWins << "\n";
    cout << "Random wins : " << rndWins << "\n";
    cout << "Draws       : " << draws << "\n";

    saveCSV(records, outputFile);
}

// --- AI vs Human -------------------------------------------------------------

void runBenchmarkAIvsHuman(const string& outputFile) {
    cout << "\n--- Benchmark: AI vs Human ---\n";

    int numGames;
    string pseudo;
    cout << "Number of games [10]: "; 
    cin >> numGames;
    cout << "Enter your pseudo: ";    
    cin >> pseudo;
    cout << "\nYou will play " << numGames << " games.\n";
    cout << "The opponent and parameters are randomized - good luck!\n\n";

    vector<GameRecord> records;
    records.reserve(numGames);

    int humanWins = 0, aiWins = 0, draws = 0;

    for (int i = 1; i <= numGames; ++i) {
        PlayerConfig aiCfg = randomAIConfig();
        PlayerConfig humanCfg = { PlayerType::HUMAN, 0 };

        // Alternate who plays X
        PlayerConfig p1cfg = (i % 2 == 1) ? humanCfg : aiCfg;
        PlayerConfig p2cfg = (i % 2 == 1) ? aiCfg : humanCfg;
        char humanColor = (i % 2 == 1) ? 'X' : 'O';

        cout << "--- Game " << i << "/" << numGames << " ---\n";
        cout << "You play as: " << humanColor << "\n";

        GameRecord rec = playGame("AIvsHuman", pseudo, i,
            p1cfg, 'X',
            p2cfg, 'O',
            'X', true);
        records.push_back(rec);

        // Show result without revealing AI identity
        if (rec.winner == humanColor) { cout << "You win!\n\n";  humanWins++; }
        else if (rec.winner == 'D') { cout << "Draw!\n\n";     draws++; }
        else { cout << "You lose!\n\n"; aiWins++; }
    }

    cout << "--- Your results ---\n";
    cout << "Wins   : " << humanWins << "\n";
    cout << "Losses : " << aiWins << "\n";
    cout << "Draws  : " << draws << "\n";

    saveCSV(records, outputFile);
}
// --- Auto random games -------------------------------------------------------
void runBenchmarkAuto(const std::string& outputFile) {
    // All combinations to test
    int mctsOptions[] = { 350, 500, 1000, 2000, 5000, 10000, 15000,20000,25000,30000 };
    int minimaxOptions[] = { 2,3, 4, 5, 6, 7, 8, 9,10 };
    int numMCTS = sizeof(mctsOptions) / sizeof(mctsOptions[0]);
	int numMinimax = sizeof(minimaxOptions) / sizeof(minimaxOptions[0]);
    int gamesPerCombo = 50;

    // Total number of games
    int totalGames = numMCTS * numMinimax * gamesPerCombo;
    int gamesDone = 0;

    cout << "\n=== Auto Benchmark: MCTS vs Minimax ===\n";
    cout << "Combinations : " << numMCTS * numMinimax << "\n";
    cout << "Games each   : " << gamesPerCombo << "\n";
    cout << "Total games  : " << totalGames << "\n\n";

    vector<GameRecord> records;
    records.reserve(totalGames);

    for (int mi = 0; mi < numMinimax; ++mi) {
        int depth = minimaxOptions[mi];

        for (int mc = 0; mc < numMCTS; ++mc) {
            int iterations = mctsOptions[mc];

            PlayerConfig minimaxCfg = { PlayerType::MINIMAX, depth };
            PlayerConfig mctsCfg = { PlayerType::MCTS,    iterations };

            int mctsWins = 0;
            int minimaxWins = 0;
            int draws = 0;

            cout << "Testing MCTS(" << iterations << ") vs Minimax(" << depth << ")...\n";

            for (int g = 1; g <= gamesPerCombo; ++g) {
                // Alternate colors each game to neutralize first-player bias
                char mctsColor = (g % 2 == 1) ? 'X' : 'O';
                char minimaxColor = (mctsColor == 'X') ? 'O' : 'X';

                PlayerConfig p1cfg = (mctsColor == 'X') ? mctsCfg : minimaxCfg;
                PlayerConfig p2cfg = (mctsColor == 'X') ? minimaxCfg : mctsCfg;

                GameRecord rec = playGame(
                    "Auto_MCTSvsMinimax", "",
                    ++gamesDone,
                    p1cfg, 'X',
                    p2cfg, 'O',
                    'X', false
                );

                // Track who won in this combo
                if (rec.winner == 'D')           draws++;
                else if (rec.winner == mctsColor)     mctsWins++;
                else                                  minimaxWins++;

                records.push_back(rec);
            }

            // Progress summary for this combination
            cout << "  MCTS wins    : " << mctsWins << "/" << gamesPerCombo << "\n";
            cout << "  Minimax wins : " << minimaxWins << "/" << gamesPerCombo << "\n";
            cout << "  Draws        : " << draws << "/" << gamesPerCombo << "\n";
            cout << "  Progress     : " << gamesDone << "/" << totalGames << " games done\n\n";
        }
    }

    cout << "=== All combinations done ! Saving CSV... ===\n";
    saveCSV(records, outputFile);
}