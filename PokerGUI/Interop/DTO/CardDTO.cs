using System.Runtime.InteropServices;

namespace PokerGUI.Interop.DTO
{
    [StructLayout(LayoutKind.Sequential)]
    internal struct CardDTO
    {
        public int Suit;
        public int Rank;
    }
}
