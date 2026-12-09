using System.Runtime.InteropServices;

namespace PokerGUI.Interop
{
    internal static class NativeMethods
    {
        [DllImport("PokerAPI.dll",
            CallingConvention = CallingConvention.Cdecl)]
        internal static extern int TestConnection();
    }
}