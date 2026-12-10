using System.Runtime.InteropServices;

namespace PokerGUI.Interop.DTO
{
    [StructLayout(LayoutKind.Sequential)]
    internal struct PlayerDTO
    {
        public int id;
        public int chips;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 2)]
        public CardDTO[] holeCards;
        public int currentBet;
        public int totalBet;
        public int folded;
        public int holeCardCount;

    }
}
