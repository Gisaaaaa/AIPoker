using System;
using System.Collections.Generic;
using System.Linq;

namespace PokerGUI.Models
{
    internal sealed class GameState
    {
        public IReadOnlyList<Player> Players { get; }
        public IReadOnlyList<Card> CommunityCards { get; }

        public GameStage Stage { get; }
        public int DealerIndex { get; }
        public int CurrentPlayerIndex { get; }
        public int HighestBet { get; }
        public int LastFullRaise { get; }
        public int Pot { get; }
        public int SmallBlind { get; }
        public int BigBlind { get; }
        public int HumanPlayerIndex { get; }
        public int AIPlayerIndex { get; }

        public int CommunityCardCount => CommunityCards.Count;

        public Player HumanPlayer => Players[HumanPlayerIndex];
        public Player AIPlayer => Players[AIPlayerIndex];

        public bool IsHumanTurn => CurrentPlayerIndex == HumanPlayerIndex;

        public bool IsAITurn => CurrentPlayerIndex == AIPlayerIndex;

        public bool IsHandFinished => Stage == GameStage.HandFinished;

        public GameState(
            IEnumerable<Player> players,
            IEnumerable<Card> communityCards,
            GameStage stage,
            int dealerIndex,
            int currentPlayerIndex,
            int highestBet,
            int lastFullRaise,
            int pot,
            int smallBlind,
            int bigBlind,
            int humanPlayerIndex,
            int aiPlayerIndex)
        {
            Players = Array.AsReadOnly(players.ToArray());
            CommunityCards = Array.AsReadOnly(communityCards.ToArray());

            Stage = stage;
            DealerIndex = dealerIndex;
            CurrentPlayerIndex = currentPlayerIndex;
            HighestBet = highestBet;
            LastFullRaise = lastFullRaise;
            Pot = pot;
            SmallBlind = smallBlind;
            BigBlind = bigBlind;
            HumanPlayerIndex = humanPlayerIndex;
            AIPlayerIndex = aiPlayerIndex;
        }
    }
}