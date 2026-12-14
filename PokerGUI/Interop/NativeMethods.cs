using System.Runtime.InteropServices;
using PokerGUI.Interop.DTO;

namespace PokerGUI.Interop
{
    internal static class NativeMethods
    {
        [DllImport("PokerAPI.dll", CallingConvention = CallingConvention.Cdecl)]
        internal static extern PokerSafeHandle Poker_Create(int startingChips, int smallBlind, int bigBlind, int humanPlayerIndex, int aiType);


        [DllImport("PokerAPI.dll", CallingConvention = CallingConvention.Cdecl)]
        internal static extern void Poker_Destroy(IntPtr handle);


        [DllImport("PokerAPI.dll", CallingConvention = CallingConvention.Cdecl)]
        internal static extern int Poker_StartHand(PokerSafeHandle handle);


        [DllImport("PokerAPI.dll", CallingConvention = CallingConvention.Cdecl)]
        internal static extern int Poker_ApplyHumanAction(PokerSafeHandle handle, int actionType, int amount);


        [DllImport("PokerAPI.dll", CallingConvention = CallingConvention.Cdecl)]
        internal static extern int Poker_PlayAIAction(PokerSafeHandle handle);


        [DllImport("PokerAPI.dll", CallingConvention = CallingConvention.Cdecl)]
        internal static extern int Poker_IsHumanTurn(PokerSafeHandle handle);


        [DllImport("PokerAPI.dll", CallingConvention = CallingConvention.Cdecl)]
        internal static extern int Poker_IsAITurn(PokerSafeHandle handle);


        [DllImport("PokerAPI.dll", CallingConvention = CallingConvention.Cdecl)]
        internal static extern int Poker_IsHandFinished(PokerSafeHandle handle);


        [DllImport("PokerAPI.dll", CallingConvention = CallingConvention.Cdecl)]
        internal static extern int Poker_IsGameOver(PokerSafeHandle handle);


        [DllImport("PokerAPI.dll", CallingConvention = CallingConvention.Cdecl)]
        internal static extern int Poker_GetState(PokerSafeHandle handle, out GameStateDTO result);


        [DllImport("PokerAPI.dll", CallingConvention = CallingConvention.Cdecl)]
        internal static extern int Poker_GetLegalActions(PokerSafeHandle handle, out LegalActionsDTO result);


        [DllImport("PokerAPI.dll", CallingConvention = CallingConvention.Cdecl)]
        internal static extern int Poker_GetHandResult(PokerSafeHandle handle, out HandResultDTO result);
    }
}