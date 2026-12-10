using System.Runtime.InteropServices;

namespace PokerGUI.Interop.DTO
{
    [StructLayout(LayoutKind.Sequential)]
    internal struct HandValueDTO
    {
        public int rank;
        [MarshalAs(UnmanagedType.ByValArray, SizeConst = 5)]
        public int[] tieBreakers;
    }
}
