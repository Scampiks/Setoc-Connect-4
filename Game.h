
#pragma once
#include "minimax.h"
void resetBoard(char board[6][7]);
void show(char board[6][7]);
int evaluate(char board[6][7], char Maxplayer); // heuristic evaluation for minimax
Move playermove(char board[6][7]);
bool isValidLocation(char board[6][7], int col);
int getNextOpenRow(char board[6][7], int col);
char checkWinner(char board[6][7]);
bool isMoveLeft(char board[6][7]); // forward declaration kept for usage across files