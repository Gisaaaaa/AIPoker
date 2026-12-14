using System;

namespace PokerGUI.Models
{
    internal sealed class GameSettings
    {
        public int StartingChips { get; }
        public int SmallBlind { get; }
        public int BigBlind { get; }
        public AIType AIType { get; }

        public GameSettings(
            int startingChips,
            int smallBlind,
            int bigBlind,
            AIType aiType)
        {
            if (startingChips <= 0)
                throw new ArgumentException("Starting chips must be positive.");

            if (startingChips > int.MaxValue / 2)
                throw new ArgumentException("Starting chips are too large.");

            if (smallBlind <= 0)
                throw new ArgumentException("Small blind must be positive.");

            if (bigBlind <= smallBlind)
                throw new ArgumentException("Big blind must be greater than small blind.");

            if (startingChips < bigBlind)
                throw new ArgumentException("Starting chips must be at least equal to big blind.");

            if (!Enum.IsDefined(aiType))
                throw new ArgumentException("Invalid AI type.");

            StartingChips = startingChips;
            SmallBlind = smallBlind;
            BigBlind = bigBlind;
            AIType = aiType;
        }
    }
}