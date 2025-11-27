#include "Chess.h"
#include "ChessSquare.h"
#include "Bit.h"
#include "BitHolder.h"
#include <sstream>
#include <cctype>
#include <cmath>
#include <vector>
#include <algorithm>

// =============================================================
// Bitboard Helper Types and Functions
// =============================================================
using U64 = uint64_t;

// Helper to convert (x, y) to a bit index (0-63)
// y=0 is bottom (Rank 1), y=7 is top (Rank 8)
static inline int toIndex(int x, int y) {
    return y * 8 + x;
}

// Convert the current Object-Oriented Grid into a 64-bit Occupancy Bitboard
static U64 getOccupancyBitboard(Grid* grid) {
    U64 occ = 0;
    grid->forEachSquare([&](ChessSquare* sq, int x, int y) {
        if (sq && sq->bit()) {
            occ |= (1ULL << toIndex(x, y));
        }
    });
    return occ;
}

// Get occupancy for a specific player
static U64 getPlayerOccupancyBitboard(Grid* grid, int playerNumber) {
    U64 occ = 0;
    grid->forEachSquare([&](ChessSquare* sq, int x, int y) {
        Bit* b = sq->bit();
        if (b && b->getOwner()->playerNumber() == playerNumber) {
            occ |= (1ULL << toIndex(x, y));
        }
    });
    return occ;
}

// Generate Rook Attacks on the fly (Classical Bitboard Approach)
// (Functionally equivalent to Magic Bitboards lookup but calculated via rays)
static U64 getRookAttacks(int square, U64 occupancy) {
    U64 attacks = 0;
    int r = square / 8;
    int f = square % 8;

    // North
    for (int y = r + 1; y < 8; y++) {
        U64 bit = (1ULL << (y * 8 + f));
        attacks |= bit;
        if (occupancy & bit) break;
    }
    // South
    for (int y = r - 1; y >= 0; y--) {
        U64 bit = (1ULL << (y * 8 + f));
        attacks |= bit;
        if (occupancy & bit) break;
    }
    // East
    for (int x = f + 1; x < 8; x++) {
        U64 bit = (1ULL << (r * 8 + x));
        attacks |= bit;
        if (occupancy & bit) break;
    }
    // West
    for (int x = f - 1; x >= 0; x--) {
        U64 bit = (1ULL << (r * 8 + x));
        attacks |= bit;
        if (occupancy & bit) break;
    }
    return attacks;
}

// Generate Bishop Attacks on the fly
static U64 getBishopAttacks(int square, U64 occupancy) {
    U64 attacks = 0;
    int r = square / 8;
    int f = square % 8;

    // North East
    for (int i = 1; r + i < 8 && f + i < 8; i++) {
        U64 bit = (1ULL << ((r + i) * 8 + (f + i)));
        attacks |= bit;
        if (occupancy & bit) break;
    }
    // North West
    for (int i = 1; r + i < 8 && f - i >= 0; i++) {
        U64 bit = (1ULL << ((r + i) * 8 + (f - i)));
        attacks |= bit;
        if (occupancy & bit) break;
    }
    // South East
    for (int i = 1; r - i >= 0 && f + i < 8; i++) {
        U64 bit = (1ULL << ((r - i) * 8 + (f + i)));
        attacks |= bit;
        if (occupancy & bit) break;
    }
    // South West
    for (int i = 1; r - i >= 0 && f - i >= 0; i++) {
        U64 bit = (1ULL << ((r - i) * 8 + (f - i)));
        attacks |= bit;
        if (occupancy & bit) break;
    }
    return attacks;
}

static U64 getQueenAttacks(int square, U64 occupancy) {
    return getRookAttacks(square, occupancy) | getBishopAttacks(square, occupancy);
}


// =============================================================
// Constructor / Destructor
// =============================================================
Chess::Chess()
{
    _grid = new Grid(8, 8);
}

Chess::~Chess()
{
    delete _grid;
}

// =============================================================
// Helper: Convert tag → Piece
// =============================================================
ChessPiece Chess::tagToPiece(int tag) const
{
    int v = tag;
    if (v >= 128) v -= 128;

    switch (v)
    {
        case 1: return Pawn;
        case 2: return Knight;
        case 3: return Bishop;
        case 4: return Rook;
        case 5: return Queen;
        case 6: return King;
        default: return NoPiece;
    }
}

// =============================================================
// Setup Board (FEN Loader Included)
// =============================================================
static inline bool isPieceChar(char c) {
    return std::string("pnbrqkPNBRQK").find(c) != std::string::npos;
}

void Chess::setUpBoard()
{
    setNumberOfPlayers(2);
    _grid->initializeChessSquares(pieceSize, "boardsquare.png");

    // Standard Chess Opening
    // White at bottom (Row 0), Black at top (Row 7)
    FENtoBoard("RNBQKBNR/PPPPPPPP/8/8/8/8/pppppppp/rnbqkbnr");

    startGame();
}

void Chess::stopGame()
{
    _grid->forEachSquare([](ChessSquare* sq, int, int) {
        sq->destroyBit();
    });
}

// =============================================================
// FEN Loader
// =============================================================
void Chess::FENtoBoard(const std::string &fen)
{
    stopGame();

    int x = 0, y = 0;
    for (char c : fen)
    {
        if (c == '/') { y++; x = 0; continue; }
        if (c >= '1' && c <= '8') { x += (c - '0'); continue; }
        if (!isPieceChar(c)) continue;

        bool white = std::isupper((unsigned char)c);
        ChessPiece p = NoPiece;

        switch (std::tolower((unsigned char)c)) {
            case 'p': p = Pawn; break;
            case 'n': p = Knight; break;
            case 'b': p = Bishop; break;
            case 'r': p = Rook; break;
            case 'q': p = Queen; break;
            case 'k': p = King; break;
        }

        Bit* bit = PieceForPlayer(white ? 0 : 1, p);
        ChessSquare* sq = _grid->getSquare(x, y);

        if (sq && bit)
        {
            ImVec2 pos = sq->getPosition();
            pos.x += pieceSize / 2;
            pos.y += pieceSize / 2;
            bit->setCenterPosition(pos);
            sq->setBit(bit);
        }

        x++;
    }
}

// =============================================================
// Piece Creation
// =============================================================
Bit* Chess::PieceForPlayer(const int playerNum, ChessPiece piece)
{
    const char* file = nullptr;

    if (playerNum == 0) {
        if (piece == Pawn) file="w_pawn.png";
        if (piece == Knight) file="w_knight.png";
        if (piece == Bishop) file="w_bishop.png";
        if (piece == Rook) file="w_rook.png";
        if (piece == Queen) file="w_queen.png";
        if (piece == King) file="w_king.png";
    } else {
        if (piece == Pawn) file="b_pawn.png";
        if (piece == Knight) file="b_knight.png";
        if (piece == Bishop) file="b_bishop.png";
        if (piece == Rook) file="b_rook.png";
        if (piece == Queen) file="b_queen.png";
        if (piece == King) file="b_king.png";
    }

    Bit* bit = new Bit();
    bit->setOwner(getPlayerAt(playerNum));
    bit->setGameTag((playerNum == 0 ? 0 : 128) + (int)piece);
    bit->LoadTextureFromFile(file);
    bit->setSize(pieceSize, pieceSize);
    return bit;
}

// =============================================================
// State Save / Load
// =============================================================
std::string Chess::initialStateString()
{
    return std::string(64, '0');
}

char Chess::pieceNotation(int x, int y) const
{
    ChessSquare* sq = _grid->getSquare(x, y);
    if (!sq || !sq->bit()) return '0';

    int tag = sq->bit()->gameTag();
    static const char* w="0PNBRQK";
    static const char* b="0pnbrqk";

    if (tag >= 128) return b[tag-128];
    return w[tag];
}

std::string Chess::stateString()
{
    std::string s;
    s.reserve(64);

    for (int y=0; y<8; y++)
        for (int x=0; x<8; x++)
            s.push_back(pieceNotation(x, y));

    return s;
}

void Chess::setStateString(const std::string &s)
{
    stopGame();

    int idx=0;

    for (int y=0; y<8; y++)
        for (int x=0; x<8; x++)
        {
            char c = s[idx++];
            if (c=='0') continue;

            bool white = std::isupper((unsigned char)c);
            ChessPiece p = NoPiece;

            switch (std::tolower((unsigned char)c)) {
                case 'p': p=Pawn; break;
                case 'n': p=Knight; break;
                case 'b': p=Bishop; break;
                case 'r': p=Rook; break;
                case 'q': p=Queen; break;
                case 'k': p=King; break;
            }

            ChessSquare* sq = _grid->getSquare(x, y);
            Bit* bit = PieceForPlayer(white?0:1, p);

            ImVec2 pos = sq->getPosition();
            pos.x += pieceSize/2;
            pos.y += pieceSize/2;

            bit->setCenterPosition(pos);
            sq->setBit(bit);
        }
}

// =============================================================
// Drag Handling
// =============================================================
bool Chess::actionForEmptyHolder(BitHolder &) { return false; }

void Chess::holderToXY(BitHolder &h, int &x, int &y) const
{
    x=-1; y=-1;
    _grid->forEachSquare([&](ChessSquare* sq,int sx,int sy){
        if(&h == sq){ x=sx; y=sy; }
    });
}

bool Chess::canBitMoveFrom(Bit &bit, BitHolder &src)
{
    if (!src.bit()) return false;

    int pieceColor = (bit.gameTag() >= 128 ? 1 : 0);
    return pieceColor == getCurrentPlayer()->playerNumber();
}

bool Chess::canBitMoveFromTo(Bit &bit, BitHolder &src, BitHolder &dst)
{
    int sx,sy,dx,dy;
    holderToXY(src,sx,sy);
    holderToXY(dst,dx,dy);

    ChessPiece p = tagToPiece(bit.gameTag());
    int playerNum = getCurrentPlayer()->playerNumber();

    // Move Validation using Bitboards for Sliding Pieces
    // (Pawn/Knight/King use existing helper logic for simplicity, or could be converted too)
    if (p == Rook || p == Bishop || p == Queen) {
        U64 occ = getOccupancyBitboard(_grid);
        U64 attacks = 0;
        int srcIdx = toIndex(sx, sy);
        
        if (p == Rook)   attacks = getRookAttacks(srcIdx, occ);
        if (p == Bishop) attacks = getBishopAttacks(srcIdx, occ);
        if (p == Queen)  attacks = getQueenAttacks(srcIdx, occ);

        // Filter out friendly pieces (cannot capture own)
        U64 friendly = getPlayerOccupancyBitboard(_grid, playerNum);
        attacks &= ~friendly;

        int dstIdx = toIndex(dx, dy);
        return (attacks & (1ULL << dstIdx)) != 0;
    }

    switch(p)
    {
        case Pawn:  return legalPawnMove(bit,sx,sy,dx,dy);
        case Knight:return legalKnightMove(bit,sx,sy,dx,dy);
        case King:  return legalKingMove(bit,sx,sy,dx,dy);
        default: return false;
    }
}

// =============================================================
// Movement Logic (Step-based)
// =============================================================
bool Chess::legalPawnMove(Bit &bit,int sx,int sy,int dx,int dy)
{
    int color = (bit.gameTag()>=128?1:0); 
    int dir   = (color==0 ? 1 : -1); 
    int start = (color==0 ? 1 : 6); 

    ChessSquare* dst = _grid->getSquare(dx, dy);

    // forward
    if (dx==sx && dy==sy+dir)
        return !dst->bit();

    // double
    if (sx==dx && sy==start && dy==sy+2*dir)
    {
        ChessSquare* mid = _grid->getSquare(sx, sy+dir);
        return (!mid->bit() && !dst->bit());
    }

    // capture
    if (dy==sy+dir && std::abs(dx-sx)==1)
        return (dst->bit() && dst->bit()->getOwner()!=bit.getOwner());

    return false;
}

bool Chess::legalKnightMove(Bit &bit,int sx,int sy,int dx,int dy)
{
    int dxAbs = std::abs(dx-sx);
    int dyAbs = std::abs(dy-sy);

    if (!((dxAbs==1 && dyAbs==2) || (dxAbs==2 && dyAbs==1)))
        return false;

    ChessSquare* dst = _grid->getSquare(dx,dy);
    return (!dst->bit() || dst->bit()->getOwner()!=bit.getOwner());
}

bool Chess::legalKingMove(Bit &bit, int sx, int sy, int dx, int dy)
{
    int dxAbs = std::abs(dx - sx);
    int dyAbs = std::abs(dy - sy);

    if (dxAbs <= 1 && dyAbs <= 1 && (dxAbs + dyAbs > 0))
    {
        ChessSquare* dst = _grid->getSquare(dx, dy);
        return (!dst->bit() || dst->bit()->getOwner() != bit.getOwner());
    }

    return false;
}

// =============================================================
// MOVE GENERATOR
// =============================================================
void Chess::runMoveGenerator()
{
    _generatedMovesText.clear();

    std::vector<std::string> moves;
    moves.reserve(40);

    int playerColor = getCurrentPlayer()->playerNumber(); // 0=white, 1=black
    U64 occ = getOccupancyBitboard(_grid);
    U64 friendly = getPlayerOccupancyBitboard(_grid, playerColor);

    // Iterate over all squares to find current player's pieces
    for(int y=0; y<8; y++)
    {
        for(int x=0; x<8; x++)
        {
            ChessSquare* sq = _grid->getSquare(x,y);
            if(!sq || !sq->bit()) continue;

            Bit* bit = sq->bit();
            int color = (bit->gameTag() >= 128 ? 1 : 0);
            if(color != playerColor) continue;

            ChessPiece p = tagToPiece(bit->gameTag());
            int srcIdx = toIndex(x, y);
            U64 attacks = 0;

            // Use Bitboards for Sliding Pieces
            if (p == Rook)   attacks = getRookAttacks(srcIdx, occ);
            else if (p == Bishop) attacks = getBishopAttacks(srcIdx, occ);
            else if (p == Queen)  attacks = getQueenAttacks(srcIdx, occ);
            else {
                // Fallback to iterating for non-sliding if not implementing full bitboards for them yet
                generateMovesForPiece(x, y, bit, moves);
                continue;
            }

            // Mask off friendly pieces
            attacks &= ~friendly;

            // Extract moves from bitboard
            while (attacks) {
                // Get index of Least Significant Bit (LSB)
                // This is equivalent to bitScanForward
#if defined(_MSC_VER) && !defined(__clang__)
                unsigned long targetIdx;
                _BitScanForward64(&targetIdx, attacks);
#else
                int targetIdx = __builtin_ctzll(attacks);
#endif
                int dx = targetIdx % 8;
                int dy = targetIdx / 8;

                std::string m="";
                m += (char)('a'+x);
                m += (char)('1'+y); 
                m += " -> ";
                m += (char)('a'+dx);
                m += (char)('1'+dy);
                moves.push_back(m);

                // Pop LSB
                attacks &= (attacks - 1);
            }

            if(moves.size() >= 20) break;
        }
        if(moves.size() >= 20) break;
    }

    if(moves.size() > 20)
        moves.resize(20);

    std::stringstream ss;
    ss << "Generated " << moves.size() << " moves:\n\n";

    for (auto &m : moves)
        ss << m << "\n";

    _generatedMovesText = ss.str();
}

// =============================================================
// Generate Moves For a Single Piece (Leapers / Fallback)
// =============================================================
void Chess::generateMovesForPiece(int x,int y, Bit* bit,
                                  std::vector<std::string>& moves)
{
    for(int dy=0; dy<8; dy++)
    {
        for(int dx=0; dx<8; dx++)
        {
            if (dx==x && dy==y) continue;

            ChessSquare* src = _grid->getSquare(x,y);
            ChessSquare* dst = _grid->getSquare(dx,dy);

            if (!src || !dst) continue;

            if (canBitMoveFromTo(*bit,*src,*dst))
            {
                std::string m="";
                m += (char)('a'+x);
                m += (char)('1'+y); 
                m += " -> ";
                m += (char)('a'+dx);
                m += (char)('1'+dy);

                moves.push_back(m);
            }
        }
    }
}

