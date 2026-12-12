namespace PokerGUI.Models
{
    internal sealed class LegalActions
    {
        public bool CanFold { get; }
        public bool CanCheck { get; }
        public bool CanCall { get; }
        public bool CanBet { get; }
        public bool CanRaise { get; }

        public int CallAmount { get; }
        public int MinBet { get; }
        public int MaxBet { get; }
        public int MinRaise { get; }
        public int MaxRaise { get; }

        public LegalActions(
            bool canFold,
            bool canCheck,
            bool canCall,
            bool canBet,
            bool canRaise,
            int callAmount,
            int minBet,
            int maxBet,
            int minRaise,
            int maxRaise)
        {
            CanFold = canFold;
            CanCheck = canCheck;
            CanCall = canCall;
            CanBet = canBet;
            CanRaise = canRaise;

            CallAmount = callAmount;
            MinBet = minBet;
            MaxBet = maxBet;
            MinRaise = minRaise;
            MaxRaise = maxRaise;
        }
    }
}