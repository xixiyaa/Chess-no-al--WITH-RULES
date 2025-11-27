#pragma once

#include <string>
#include <vector>
#include "Game.h"
#include "Grid.h"
#include "Bit.h"
#include "BitHolder.h"

constexpr int pieceSize = 80;

enum ChessPiece
{
    NoPiece = 0,
    Pawn    = 1,
    Knight  = 2,
    Bishop  = 3,
    Rook    = 4,
    Queen   = 5,
    King    = 6
};

class Chess : public Game
{
public:
    Chess();
    ~Chess();

    // ============================
    // Game lifecycle
    // ============================
    void setUpBoard() override;
    void stopGame() override;

    bool actionForEmptyHolder(BitHolder &holder) override;
    bool canBitMoveFrom(Bit &bit, BitHolder &src) override;
    bool canBitMoveFromTo(Bit &bit, BitHolder &src, BitHolder &dst) override;

    Player* checkForWinner() override { return nullptr; }
    bool checkForDraw() override { return false; }

    // ============================
    // State Save / Load
    // ============================
    std::string initialStateString() override;
    std::string stateString() override;
    void setStateString(const std::string &s) override;

    Grid* getGrid() override { return _grid; }

    // ============================
    // Move Generator Public API
    // ============================
    void runMoveGenerator();  
    const std::string& getGeneratedMovesText() const
    {
        return _generatedMovesText;
    }

private:
    // ============================
    // Helpers
    // ============================
    Bit* PieceForPlayer(const int playerNumber, ChessPiece piece);
    Player* ownerAt(int x,int y) const;
    void holderToXY(BitHolder &h, int &x, int &y) const;
    ChessPiece tagToPiece(int tag) const;
    bool isInside(int x,int y) const { return x>=0 && x<8 && y>=0 && y<8; }

    // ============================
    // Movement Rules
    // ============================
    bool legalPawnMove(Bit &bit,int sx,int sy,int dx,int dy);
    bool legalKnightMove(Bit &bit,int sx,int sy,int dx,int dy);
    bool legalKingMove(Bit &bit, int sx, int sy, int dx, int dy);


    // ============================
    // Move Generator Internal
    // ============================
    void generateMovesForPiece(
        int x,int y,
        Bit* bit,
        std::vector<std::string>& moves
    );

    // for UI display
    std::string _generatedMovesText;

private:
    void FENtoBoard(const std::string &fen);
    char pieceNotation(int x,int y) const;

    Grid* _grid;
};
