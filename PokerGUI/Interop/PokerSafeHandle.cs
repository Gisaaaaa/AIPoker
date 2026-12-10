using Microsoft.Win32.SafeHandles;

namespace PokerGUI.Interop
{
    internal sealed class PokerSafeHandle : SafeHandleZeroOrMinusOneIsInvalid
    {
        public PokerSafeHandle() : base(true)
        {

        }

        protected override bool ReleaseHandle()
        {
            NativeMethods.Poker_Destroy(handle);
            return true;
        }
    }
}
