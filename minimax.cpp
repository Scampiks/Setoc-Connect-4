#include <algorithm>
#include <climits>
#include "minimax.h"
#include "Game.h"

using namespace std;

Move findBestMoveMinimax(char board[6][7], char Maxplayer, int maxDepth) {
	int bestVal = INT_MIN;
	Move bestMove = { -1, -1 };

	// prefer center columns order for tie-breaking
	int order[7] = { 3, 2, 4, 1, 5, 0, 6 };

	for (int k = 0; k < 7; ++k) {
		int c = order[k];
		if (!isValidLocation(board, c)) continue;
		int r = getNextOpenRow(board, c);
		board[r][c] = Maxplayer;
		int moveVal = minimax(board, 0, false, Maxplayer, maxDepth, INT_MIN, INT_MAX);
		board[r][c] = ' ';

		// small preference for center already encoded by order, but add tie-breaker
		if (moveVal > bestVal) {
			bestVal = moveVal;
			bestMove.row = r;
			bestMove.col = c;
		}
	}

	// If no valid moves found (shouldn't happen if caller checks), return invalid move
	return bestMove;
}

int minimax(char board[6][7], int depth, bool isMax, char Maxplayer, int maxDepth, int alpha, int beta) {
	char Minplayer = (Maxplayer == 'X') ? 'O' : 'X';

	// Terminal checks
	char winner = checkWinner(board);
	if (winner == Maxplayer) return 100000 - depth * 10;
	if (winner == Minplayer) return -100000 + depth * 10;
	if (!isMoveLeft(board) || depth >= maxDepth) {
		return evaluate(board, Maxplayer);
	}

	if (isMax) {
		int value = INT_MIN;
		// iterate columns with center preference
		int order[7] = { 3, 2, 4, 1, 5, 0, 6 };
		for (int k = 0; k < 7; ++k) {
			int c = order[k];
			if (!isValidLocation(board, c)) continue;
			int r = getNextOpenRow(board, c);
			board[r][c] = Maxplayer;
			int newScore = minimax(board, depth + 1, false, Maxplayer, maxDepth, alpha, beta);
			board[r][c] = ' ';
			value = max(value, newScore);
			alpha = max(alpha, value);
			if (alpha >= beta) break; // alpha-beta pruning
		}
		return value;
	}
	else {
		int value = INT_MAX;
		int order[7] = { 3, 2, 4, 1, 5, 0, 6 };
		for (int k = 0; k < 7; ++k) {
			int c = order[k];
			if (!isValidLocation(board, c)) continue;
			int r = getNextOpenRow(board, c);
			board[r][c] = Minplayer;
			int newScore = minimax(board, depth + 1, true, Maxplayer, maxDepth, alpha, beta);
			board[r][c] = ' ';
			value = min(value, newScore);
			beta = min(beta, value);
			if (alpha >= beta) break; // alpha-beta pruning
		}
		return value;
	}
}