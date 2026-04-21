#include <iostream>
#include "Game.h"
#include "minimax.h"
#include "MCTS.h"
#include "Benchmark.h"
using namespace std;

// Connect-4 board: 6 rows x 7 columns
char board[6][7];

int main() {
	resetBoard(board);

	srand((unsigned int)time(nullptr));

	cout << "Connect-4\n";
	cout << "1. Play a game\n";
	cout << "2. Benchmark: AI vs AI\n";
	cout << "3. Benchmark: AI vs Random\n";
	cout << "4. Benchmark: AI vs Human\n";
	cout << "5. Benchmark: Auto (MCTS vs Minimax all combinations)\n";
	cout << "Choose mode: ";
	int mode; cin >> mode;

	if (mode == 1) {

		char player, secondaryMode, machine, turn, again;
		Move move;
		int principalMode;
		int maxDepth = 9, iterations = 10000;

		cout << "Connect-4\n";

		cout << "Do you want to play against the computer (y/n): ";
		cin >> secondaryMode;
		if (secondaryMode == 'y') {
			cout << "Against Minimax (m) or MCTS (c)? ";
			cin >> secondaryMode;
			if (secondaryMode == 'm') {
				cout << "Minimax depth [10]: ";
				cin >> maxDepth;
			}
			else {
				cout << "MCTS iterations [25000]: ";
				cin >> iterations;
			}

			cout << "Who do you want to play (X/O): ";
			cin >> player;
			machine = (player == 'X') ? 'O' : 'X';
		}
		else {
			player = 'X';
		}
		turn = 'X';

		show(board);

		while (true) {


			if (secondaryMode == 'm' && machine == turn) {
				cout << "\nComputer thinking...\n";
				move = findBestMoveMinimax(board, machine, maxDepth);
			}
			else if (secondaryMode == 'c' && machine == turn) {
				cout << "\nComputer thinking...\n";
				move.col = findBestMoveMCTS(board, machine,iterations);
				move.row = getNextOpenRow(board, move.col);
			}
			else {
				move = playermove(board);
			}

			// Place the disc at the computed row,col
			board[move.row][move.col] = turn;

			if (secondaryMode == 'n' || machine == turn) {
				show(board);
				cout << "column " << move.col + 1 << " is played\n";
			}

			char winner = checkWinner(board);
			if (winner != ' ') {
				cout << winner << " is the winner\n";
				cout << "Do you want to play again? (y/n): ";
				cin >> again;
				if (again == 'y') {
					resetBoard(board);
					turn = 'X';
					continue;
				}
				else {
					break;
				}
			}

			if (isMoveLeft(board) == false) {
				cout << "Draw\n";
				cout << "Do you want to play again? (y/n): ";
				cin >> again;
				if (again == 'y') {
					resetBoard(board);
					turn = 'X';
					continue;
				}
				else {
					break;
				}
			}

			turn = (turn == 'X') ? 'O' : 'X';
		}

		return 0;
	}
	else {
		cout << "Output file path [results.csv]: ";
		string path; cin >> path;
		if (path.empty()) path = "results.csv";

		if (mode == 2) runBenchmarkAIvsAI(path);
		else if (mode == 3) runBenchmarkAIvsRandom(path);
		else if (mode == 4) runBenchmarkAIvsHuman(path);
		else if (mode == 5) runBenchmarkAuto(path);
		else cout << "Invalid mode\n";
	}
	return 0;
}