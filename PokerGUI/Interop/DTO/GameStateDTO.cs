using System.Runtime.InteropServices;

namespace PokerGUI.Interop.DTO
{
    [StructLayout(LayoutKind.Sequential)]
    internal struct GameStateDTO
    {
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 2)]
        public PlayerDTO[] players;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 5)]
        public CardDTO[] communityCards;
        public int communityCardCount;
        public int stage;
        public int dealerIndex;
        public int currentPlayerIndex;
        public int highestBet;
        public int lastFullRaise;

        public int pot;
        public int smallBlind;
        public int bigBlind;
        public int humanPlayerIndex;
        public int aiPlayerIndex;
    }
}
