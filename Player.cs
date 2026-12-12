using System;
using System.Collections.Generic;
using System.Linq;

namespace PokerGUI.Models
{
    internal sealed class Player
    {
        public int Id { get; }
        public int Chips { get; }
        public IReadOnlyList<Card> HoleCards { get; }
        public int CurrentBet { get; }
        public int TotalBet { get; }
        public bool IsFolded { get; }

        public int HoleCardCount => HoleCards.Count;

        public bool IsAllIn => Chips == 0 && TotalBet > 0 && !IsFolded;

        public Player(
            int id,
            int chips,
            IEnumerable<Card> holeCards,
            int currentBet,
            int totalBet,
            bool isFolded)
        {
            Id = id;
            Chips = chips;
            HoleCards = Array.AsReadOnly(holeCards.ToArray());
            CurrentBet = currentBet;
            TotalBet = totalBet;
            IsFolded = isFolded;
        }
    }
}