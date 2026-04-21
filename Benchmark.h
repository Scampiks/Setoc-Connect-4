#pragma once
#include <string>
#include <vector>

enum class PlayerType { MINIMAX, MCTS, RANDOM, HUMAN };

struct PlayerConfig {
    PlayerType  type;
    int         param;  // depth for Minimax, iterations for MCTS, 0 otherwise
};

struct GameRecord {
    int         gameNumber;
    std::string pseudo;
    std::string mode;
    std::string player1Type;     // "Minimax", "MCTS", "Random", "Human"
    std::string player2Type;
    int         player1Param;
    int         player2Param;
    char        player1Color;    // 'X' or 'O'
    char        player2Color;
    char        firstPlayer;
    char        winner;          // 'X', 'O', 'D'
    int         player1Won;      // 1 if player1 won, 0 otherwise
    int         player2Won;      // 1 if player2 won, 0 otherwise
    int         draw;            // 1 if draw, 0 otherwise
    int         totalMoves;
    double      avgTimePlayer1Ms;
    double      avgTimePlayer2Ms;
};

void runBenchmarkAIvsAI    (const std::string& outputFile);
void runBenchmarkAIvsRandom(const std::string& outputFile);
void runBenchmarkAIvsHuman (const std::string& outputFile);
void runBenchmarkAuto(const std::string& outputFile);