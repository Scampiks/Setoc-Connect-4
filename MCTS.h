#pragma once
#include <vector>
#include <cmath>
#include <cstdlib>
#include "Game.h"
#include "minimax.h"

using namespace std;
class Node {
public:
    char board[6][7];      
    char playerWhoMoved;   
    int moveCol;         

    Node* parent;
    vector<Node*> children;
    vector<int> untriedMoves; 

    int visits;
    float wins;

    Node(char board[6][7], char playerWhoMoved, int moveCol, Node* parent);
    ~Node();
};

// The 4 MCTS phases
Node* selection(Node* node);
Node* expansion(Node* node);
float simulation(char board[6][7], char playerToSimulate);
void  backpropagation(Node* node, float result, char aiPlayer);

// Entry point : returns the best column to play
int findBestMoveMCTS(char board[6][7], char aiPlayer, int iterations = 10000);