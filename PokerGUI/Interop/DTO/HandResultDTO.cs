using System.Runtime.InteropServices;

namespace PokerGUI.Interop.DTO
{
    [StructLayout(LayoutKind.Sequential)]
    internal struct HandResultDTO
    {
        public int valid;
        public int endedByFold;
        public int isSplitPot;

        public int winnerIndex;
        public int pot;

        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 2)]
        public int[] payouts;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 2)]
        public HandValueDTO[] handValues;
    }
}
