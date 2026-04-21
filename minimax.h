#pragma once
#include <limits>
struct Move {
	int row, col;
};

int minimax(char board[6][7], int depth, bool isMax, char Maxplayer, int maxDepth, int alpha, int beta);
bool isMoveLeft(char board[6][7]);
Move findBestMoveMinimax(char board[6][7], char Maxplayer, int maxDepth = 6);