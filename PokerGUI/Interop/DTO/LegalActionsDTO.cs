using System.Runtime.InteropServices;

namespace PokerGUI.Interop.DTO
{
    [StructLayout(LayoutKind.Sequential)]
    internal struct LegalActionsDTO
    {
        public int canFold;
        public int canCheck;
        public int canCall;
        public int canBet;
        public int canRaise;

        public int callAmount;
        public int minBet;
        public int maxBet;
        public int minRaise;
        public int maxRaise;
    }
}
