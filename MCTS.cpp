#include <iostream>
#include <algorithm>
#include <cmath>
#include <vector>
#include <cstdlib>
#include "MCTS.h"
#include "Game.h"

using namespace std;
//Constructor
Node::Node(char board[6][7], char playerWhoMoved, int moveCol, Node* parent){
	this->visits = 0;
	this->wins = 0;
	this->parent = parent;
	this->playerWhoMoved = playerWhoMoved;
	this->moveCol = moveCol;
	this->untriedMoves.clear();
	this->children.clear();
	
	// Copy the board state
	for (int r = 0; r < 6; ++r)
		for (int c = 0; c < 7; ++c)
			this->board[r][c] = board[r][c];
	// Initialize untried moves (columns that are not full)
	for (int c = 0; c < 7; ++c) {
		if (isValidLocation(this->board, c)) {
			untriedMoves.push_back(c);
		}
	}
}
//Destructor to clean up child nodes
Node::~Node() {
	for (Node* child : children) {
		delete child;
	}
}

Node* selection(Node* node) {
	// case 1 : node has untried moves, let expansion handle it
	if (!node->untriedMoves.empty())
		return node;

	// case 2 : terminal node
	if (checkWinner(node->board) != ' ' || !isMoveLeft(node->board))
		return node;

	// Recursive case : pick best child by UCB1 and descend
	Node* bestChild = nullptr;
	float bestScore = -1.0f;
	for (Node* child : node->children) {
		float ucb1 = (child->wins / child->visits)
			+ 1.414f * sqrt(log((float)node->visits) / child->visits);
		if (ucb1 > bestScore) {
			bestScore = ucb1;
			bestChild = child;
		}
	}
	return selection(bestChild);
}

Node* expansion(Node* node) {
	char player = (node->playerWhoMoved == 'X') ? 'O' : 'X';

	int index = rand() % node->untriedMoves.size();
	int moveCol = node->untriedMoves[index];
	node->untriedMoves.erase(node->untriedMoves.begin() + index);
	// Create new board state for the child
	char newBoard[6][7];
	for (int r = 0; r < 6; ++r)
		for (int c = 0; c < 7; ++c)
			newBoard[r][c] = node->board[r][c];
	int row = getNextOpenRow(newBoard, moveCol);
	
	newBoard[row][moveCol] = player;
	Node* child = new Node(newBoard, player, moveCol, node);
	node->children.push_back(child);
	return child;
}

float simulation(char board[6][7], char PlayerToSimulate) {
	char simulationBoard[6][7];
	for (int r = 0; r < 6; ++r)
		for (int c = 0; c < 7; ++c)
			simulationBoard[r][c] = board[r][c];
	char player = PlayerToSimulate;
	vector<int> validMoves;
	while (true) {
		char winner = checkWinner(simulationBoard);
		if (winner == PlayerToSimulate) return 1.0f; // PlayerToSimulate win
		if (winner != ' ' && winner != PlayerToSimulate) return 0.0f; // Opponent win
		if (!isMoveLeft(simulationBoard)) return 0.5f; // Draw
		// Randomly select a valid move
		validMoves.clear();
		for (int c = 0; c < 7; ++c) {
			if (isValidLocation(simulationBoard, c)) {
				validMoves.push_back(c);
			}
		}
		int size = validMoves.size();
		int moveCol = validMoves[rand() % size];
		int row = getNextOpenRow(simulationBoard, moveCol);
		simulationBoard[row][moveCol] = player;
		player = (player == 'X') ? 'O' : 'X';
	}
}

void backpropagation(Node* node, float result, char aiPlayer) {
	while (node != nullptr) {
		node->visits += 1;
		if (node->playerWhoMoved == aiPlayer)
			node->wins += result;        // 1.0 if AI won
		else
			node->wins += (1.0f - result); // invert for opponent nodes
		node = node->parent;
	}
}

int findBestMoveMCTS(char board[6][7], char aiPlayer, int iterations) {
	Node* root = new Node(board, (aiPlayer == 'X') ? 'O' : 'X', -1, nullptr);
	for (int i = 0; i < iterations; ++i) {
		Node* selectedNode = selection(root);

		bool isTerminal = (checkWinner(selectedNode->board) != ' ' || !isMoveLeft(selectedNode->board));
		
		Node* nodeToSimulate = isTerminal ? selectedNode :  expansion(selectedNode);
		float result = simulation(nodeToSimulate->board, aiPlayer);
		backpropagation(nodeToSimulate, result, aiPlayer);
	}
	// Find child with most visits
	Node* bestChild = nullptr;
	int bestVisits = -1;
	for (Node* child : root->children) {
		if (child->visits > bestVisits) {
			bestVisits = child->visits;
			bestChild = child;
		}
	}
	int bestMoveCol = (bestChild != nullptr) ? bestChild->moveCol : -1;
	delete root; // Clean up memory
	return bestMoveCol;
}