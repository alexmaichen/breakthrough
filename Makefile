CC= g++
CFLAGS= -Wall -Wextra -O3
PLAYOUT= playout.cpp
PLAYER= AM.cpp
DEFAULTPLAYER= 4

# Default (+ debug output)
AM: $(PLAYER)
	$(CC) $(CFLAGS) $(PLAYER) -o ./Ludii/AM -Dalgo=$(DEFAULTPLAYER) -Debug

# Random
player0: $(PLAYER)
	$(CC) $(CFLAGS) $(PLAYER) -o ./Ludii/AM -Dalgo=0

# DLS
player1: $(PLAYER)
	$(CC) $(CFLAGS) $(PLAYER) -o ./Ludii/AM -Dalgo=1

# IDS
player2: $(PLAYER)
	$(CC) $(CFLAGS) $(PLAYER) -o ./Ludii/AM -Dalgo=2

# ABP
player3: $(PLAYER)
	$(CC) $(CFLAGS) $(PLAYER) -o ./Ludii/AM -Dalgo=3

# MCS
player4: $(PLAYER)
	$(CC) $(CFLAGS) $(PLAYER) -o ./Ludii/AM -Dalgo=4

# MCTS
player5: $(PLAYER)
	$(CC) $(CFLAGS) $(PLAYER) -o ./Ludii/AM -Dalgo=5

playout: $(PLAYOUT)
	$(CC) $(CFLAGS) $(PLAYOUT) -o ./Ludii/AM_playout
