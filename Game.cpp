
#include <iostream>
#include <algorithm>
#include "Game.h"

using namespace std;

void resetBoard(char board[6][7]) {
	for (int r = 0; r < 6; ++r)
		for (int c = 0; c < 7; ++c)
			board[r][c] = ' ';
}

void show(char board[6][7]) {
	cout << "\n";
	for (int r = 0; r < 6; ++r) {
		for (int c = 0; c < 7; ++c) {
			cout << "[" << board[r][c] << "]";
		}
		cout << "\n";
	}
	cout << " 1  2  3  4  5  6  7\n";
	cout << "\n";
}

bool isValidLocation(char board[6][7], int col) {
	// valid if top cell in column is empty
	return board[0][col] == ' ';
}

int getNextOpenRow(char board[6][7], int col) {
	// return the lowest empty row in the column; -1 if full
	for (int r = 5; r >= 0; --r) {
		if (board[r][col] == ' ')
			return r;
	}
	return -1;
}

char checkWinner(char board[6][7]) {
	// Check all directions for a 4-in-a-row; return 'X' or 'O' if found, otherwise ' '
	// horizontal
	for (int r = 0; r < 6; ++r) {
		for (int c = 0; c < 4; ++c) {
			char ch = board[r][c];
			if (ch != ' ' && board[r][c + 1] == ch && board[r][c + 2] == ch && board[r][c + 3] == ch)
				return ch;
		}
	}
	// vertical
	for (int c = 0; c < 7; ++c) {
		for (int r = 0; r < 3; ++r) {
			char ch = board[r][c];
			if (ch != ' ' && board[r + 1][c] == ch && board[r + 2][c] == ch && board[r + 3][c] == ch)
				return ch;
		}
	}
	// positively sloped diagonals (/)
	for (int r = 3; r < 6; ++r) {
		for (int c = 0; c < 4; ++c) {
			char ch = board[r][c];
			if (ch != ' ' && board[r - 1][c + 1] == ch && board[r - 2][c + 2] == ch && board[r - 3][c + 3] == ch)
				return ch;
		}
	}
	// negatively sloped diagonals (\)
	for (int r = 0; r < 3; ++r) {
		for (int c = 0; c < 4; ++c) {
			char ch = board[r][c];
			if (ch != ' ' && board[r + 1][c + 1] == ch && board[r + 2][c + 2] == ch && board[r + 3][c + 3] == ch)
				return ch;
		}
	}

	return ' ';
}

Move playermove(char board[6][7]) {
	Move mv = { -1, -1 };
	while (true) {
		int col;
		cout << "Choose column (1-7): ";
		cin >> col;
		col -= 1;
		if (!cin) {
			cin.clear();
			cin.ignore(numeric_limits<streamsize>::max(), '\n');
			cout << "Invalid input. Try again.\n";
			continue;
		}
		if (col < 0 || col > 6) {
			cout << "Column must be between 1 and 7.\n";
			continue;
		}
		if (!isValidLocation(board, col)) {
			cout << "This column is full, choose another.\n";
			continue;
		}
		int row = getNextOpenRow(board, col);
		if (row == -1) {
			cout << "Unexpected error selecting row. Try another column.\n";
			continue;
		}
		mv.row = row;
		mv.col = col;
		break;
	}
	return mv;
}

bool isMoveLeft(char board[6][7]) {
	for (int i = 0; i < 7; ++i)
		if (isValidLocation(board, i))
			return true;
	return false;
}

// Heuristic evaluation helper used by minimax.cpp
int evaluate(char board[6][7], char Maxplayer) {
	char Minplayer = (Maxplayer == 'X') ? 'O' : 'X';

	// Terminal check
	char winner = checkWinner(board);
	if (winner == Maxplayer) return 100000;
	if (winner == Minplayer) return -100000;

	int score = 0;

	// Score center column (prefer center)
	int centerCount = 0;
	for (int r = 0; r < 6; ++r)
		if (board[r][3] == Maxplayer) centerCount++;
	score += centerCount * 6;

	// Evaluate all windows of 4
	auto scoreWindow = [&](char w[4]) {
		int maxCount = 0, minCount = 0, emptyCount = 0;
		for (int i = 0; i < 4; ++i) {
			if (w[i] == Maxplayer) ++maxCount;
			else if (w[i] == Minplayer) ++minCount;
			else ++emptyCount;
		}
		if (maxCount == 4) return 1000;
		if (maxCount == 3 && emptyCount == 1) return 50;
		if (maxCount == 2 && emptyCount == 2) return 10;
		if (minCount == 3 && emptyCount == 1) return -80; // block priority
		if (minCount == 2 && emptyCount == 2) return -5;
		return 0;
		};

	char window[4];
	// Horizontal
	for (int r = 0; r < 6; ++r) {
		for (int c = 0; c < 4; ++c) {
			for (int k = 0; k < 4; ++k) window[k] = board[r][c + k];
			score += scoreWindow(window);
		}
	}
	// Vertical
	for (int c = 0; c < 7; ++c) {
		for (int r = 0; r < 3; ++r) {
			for (int k = 0; k < 4; ++k) window[k] = board[r + k][c];
			score += scoreWindow(window);
		}
	}
	// Positive diagonal (/)
	for (int r = 3; r < 6; ++r) {
		for (int c = 0; c < 4; ++c) {
			for (int k = 0; k < 4; ++k) window[k] = board[r - k][c + k];
			score += scoreWindow(window);
		}
	}
	// Negative diagonal (\)
	for (int r = 0; r < 3; ++r) {
		for (int c = 0; c < 4; ++c) {
			for (int k = 0; k < 4; ++k) window[k] = board[r + k][c + k];
			score += scoreWindow(window);
		}
	}

	return score;
}