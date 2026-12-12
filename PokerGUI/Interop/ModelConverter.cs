using System;
using System.Collections.Generic;
using PokerGUI.Interop.DTO;
using PokerGUI.Models;

namespace PokerGUI.Interop
{
    internal static class ModelConverter
    {
        public static Card ConvertCard(CardDTO dto)
        {
            return new Card(
                (Suit)dto.Suit,
                (Rank)dto.Rank,
                dto.Suit == -1
            );
        }


        public static Player ConvertPlayer(PlayerDTO dto)
        {
            List<Card> holeCards = new List<Card>();

            for (int i = 0; i < dto.holeCardCount; i++)
            {
                holeCards.Add(ConvertCard(dto.holeCards[i]));
            }

            return new Player(
                dto.id,
                dto.chips,
                holeCards,
                dto.currentBet,
                dto.totalBet,
                dto.folded != 0
            );
        }


        public static GameState ConvertGameState(GameStateDTO dto)
        {
            List<Player> players = new List<Player>();
            List<Card> communityCards = new List<Card>();

            for (int i = 0; i < 2; i++)
            {
                players.Add(ConvertPlayer(dto.players[i]));
            }

            for (int i = 0; i < dto.communityCardCount; i++)
            {
                communityCards.Add(
                    ConvertCard(dto.communityCards[i])
                );
            }

            return new GameState(
                players,
                communityCards,
                (GameStage)dto.stage,
                dto.dealerIndex,
                dto.currentPlayerIndex,
                dto.highestBet,
                dto.lastFullRaise,
                dto.pot,
                dto.smallBlind,
                dto.bigBlind,
                dto.humanPlayerIndex,
                dto.aiPlayerIndex
            );
        }


        public static LegalActions ConvertLegalActions(
            LegalActionsDTO dto)
        {
            return new LegalActions(
                dto.canFold != 0,
                dto.canCheck != 0,
                dto.canCall != 0,
                dto.canBet != 0,
                dto.canRaise != 0,
                dto.callAmount,
                dto.minBet,
                dto.maxBet,
                dto.minRaise,
                dto.maxRaise
            );
        }


        public static HandValue ConvertHandValue(HandValueDTO dto)
        {
            return new HandValue((HandRank)dto.rank, dto.tieBreakers);
        }


        public static HandResult ConvertHandResult(HandResultDTO dto)
        {
            List<HandValue> handValues = new List<HandValue>();

            if (dto.valid != 0 && dto.endedByFold == 0)
            {
                for (int i = 0; i < 2; i++)
                {
                    handValues.Add(
                        ConvertHandValue(dto.handValues[i])
                    );
                }
            }

            return new HandResult(
                dto.valid != 0,
                dto.endedByFold != 0,
                dto.isSplitPot != 0,
                dto.winnerIndex,
                dto.pot,
                dto.payouts,
                handValues
            );
        }
    }
}