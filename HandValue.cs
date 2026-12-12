using System;
using System.Collections.Generic;
using System.Linq;

namespace PokerGUI.Models
{
    internal sealed class HandValue
    {
        public HandRank Rank { get; }
        public IReadOnlyList<int> TieBreakers { get; }

        public HandValue(
            HandRank rank,
            IEnumerable<int> tieBreakers)
        {
            Rank = rank;
            TieBreakers = Array.AsReadOnly(tieBreakers.ToArray());
        }

        public string RankText => Rank switch
        {
            HandRank.HighCard => "High Card",
            HandRank.OnePair => "One Pair",
            HandRank.TwoPair => "Two Pair",
            HandRank.ThreeOfAKind => "Three of a Kind",
            HandRank.Straight => "Straight",
            HandRank.Flush => "Flush",
            HandRank.FullHouse => "Full House",
            HandRank.FourOfAKind => "Four of a Kind",

            HandRank.StraightFlush => TieBreakers.Count > 0 && TieBreakers[0] == 14 ? "Royal Flush" : "Straight Flush",
            _ => "Unknown"
        };
    }
}