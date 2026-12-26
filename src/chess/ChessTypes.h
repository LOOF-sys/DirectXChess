#pragma once

// Core chess data types.

#include "Common.h"

enum class PieceType
{
    None,
    Pawn,
    Knight,
    Bishop,
    Rook,
    Queen,
    King
};

enum class PieceColor
{
    None,
    White,
    Black
};

struct Piece
{
    PieceType type = PieceType::None;
    PieceColor color = PieceColor::None;
};

struct Square
{
    int row = -1;
    int col = -1;

    bool valid() const
    {
        return row >= 0 && row < 8 && col >= 0 && col < 8;
    }

    bool operator==(const Square& other) const
    {
        return row == other.row && col == other.col;
    }

    bool operator!=(const Square& other) const
    {
        return !(*this == other);
    }
};

struct Move
{
    Square from{};
    Square to{};
    PieceType promotion = PieceType::None;
    bool enPassant = false;
    bool castleKingSide = false;
    bool castleQueenSide = false;
};

struct CastlingRights
{
    bool whiteKingSide = true;
    bool whiteQueenSide = true;
    bool blackKingSide = true;
    bool blackQueenSide = true;
};

enum class BoardVariant
{
    Standard,
    FogOfWar,
    Checkers,
    ComplexCheckers
};

inline bool IsCheckersVariant(BoardVariant variant)
{
    return variant == BoardVariant::Checkers ||
        variant == BoardVariant::ComplexCheckers;
}
