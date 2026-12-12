using System;
using System.Collections.Generic;
using System.Linq;

namespace PokerGUI.Models
{
    internal sealed class HandResult
    {
        public bool IsValid { get; }
        public bool EndedByFold { get; }
        public bool IsSplitPot { get; }

        public int WinnerIndex { get; }
        public int Pot { get; }

        public IReadOnlyList<int> Payouts { get; }
        public IReadOnlyList<HandValue> HandValues { get; }

        public bool HasShowdown => IsValid && !EndedByFold;

        public HandResult(
            bool isValid,
            bool endedByFold,
            bool isSplitPot,
            int winnerIndex,
            int pot,
            IEnumerable<int> payouts,
            IEnumerable<HandValue> handValues)
        {
            IsValid = isValid;
            EndedByFold = endedByFold;
            IsSplitPot = isSplitPot;

            WinnerIndex = winnerIndex;
            Pot = pot;

            Payouts = Array.AsReadOnly(payouts.ToArray());

            HandValues = HasShowdown ? Array.AsReadOnly(handValues.ToArray()) : Array.Empty<HandValue>();
        }
    }
}