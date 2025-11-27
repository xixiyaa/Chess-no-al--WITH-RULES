#include "Application.h"
#include "imgui/imgui.h"

#include "classes/TicTacToe.h"
#include "classes/Checkers.h"
#include "classes/Othello.h"
#include "classes/Connect4.h"
#include "classes/Chess.h"

namespace ClassGame {

//
// Global variables
//
Game* game = nullptr;
bool gameOver = false;
int gameWinner = -1;

//
// Startup (called once at beginning)
//
void GameStartUp() 
{
    game = nullptr;
}

//
// Render Loop (called every frame)
//
void RenderGame() 
{
    ImGui::DockSpaceOverViewport();

    // ==========================
    // Settings Panel
    // ==========================
    ImGui::Begin("Settings");

    // Game finished?
    if (gameOver)
    {
        ImGui::Text("Game Over!");
        ImGui::Text("Winner: %d", gameWinner);

        if (ImGui::Button("Reset Game"))
        {
            game->stopGame();
            game->setUpBoard();
            gameOver = false;
            gameWinner = -1;
        }
    }

    // No game running → Show start buttons
    if (!game)
    {
        // ------------ Chess (Normal) ------------
        if (ImGui::Button("Start Chess"))
        {
            game = new Chess();
            game->setUpBoard();
        }

        // ------------ Chess Move Generator Mode ------------
        if (ImGui::Button("Run Chess Move Generator"))
        {
            game = new Chess();
            game->setUpBoard();

            // Run generator
            ((Chess*)game)->runMoveGenerator();
        }

        ImGui::Separator();

        // Other games (original)
        if (ImGui::Button("Start Tic-Tac-Toe"))
        {
            game = new TicTacToe();
            game->setUpBoard();
        }
        if (ImGui::Button("Start Checkers"))
        {
            game = new Checkers();
            game->setUpBoard();
        }
        if (ImGui::Button("Start Othello"))
        {
            game = new Othello();
            game->setUpBoard();
        }
        if (ImGui::Button("Start Connect 4"))
        {
            game = new Connect4();
            game->setUpBoard();
        }
    }
    else
    {
        // ==========================
        // A game is running
        // ==========================
        ImGui::Text("Current Player: %d", game->getCurrentPlayer()->playerNumber());

        std::string bs = game->stateString();
        int stride = game->_gameOptions.rowX;
        int height = game->_gameOptions.rowY;

        // Show board rows
        for (int y = 0; y < height; y++)
            ImGui::Text("%s", bs.substr(y * stride, stride).c_str());

        ImGui::Text("Full Board State: %s", game->stateString().c_str());

        // If game is Chess → show Move Generator output
        Chess* chess = dynamic_cast<Chess*>(game);
        if (chess)
        {
            ImGui::Separator();
            ImGui::Text("Move Generator Output:");
            ImGui::TextWrapped("%s", chess->getGeneratedMovesText().c_str());

            if (ImGui::Button("Run Generator Again"))
            {
                chess->runMoveGenerator();
            }
        }

        ImGui::Separator();
        if (ImGui::Button("Quit Game"))
        {
            delete game;
            game = nullptr;
        }
    }

    ImGui::End();

    // ==========================
    // Game Window (board UI)
    // ==========================
    ImGui::Begin("GameWindow");

    if (game)
    {
        // If AI is enabled
        if (game->gameHasAI() &&
            (game->getCurrentPlayer()->isAIPlayer() || game->_gameOptions.AIvsAI))
        {
            game->updateAI();
        }

        // Draw board
        game->drawFrame();
    }

    ImGui::End();
}

//
// End of Turn
//
void EndOfTurn() 
{
    Player* winner = game->checkForWinner();

    if (winner)
    {
        gameOver = true;
        gameWinner = winner->playerNumber();
    }

    if (game->checkForDraw())
    {
        gameOver = true;
        gameWinner = -1;
    }
}

} // namespace ClassGame

