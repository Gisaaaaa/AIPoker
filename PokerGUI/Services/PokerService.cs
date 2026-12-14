using PokerGUI.Interop;
using PokerGUI.Interop.DTO;
using System;
using System.Collections.Generic;
using System.Text;
using PokerGUI.Models;

namespace PokerGUI.Services
{
    internal sealed class PokerService : IDisposable
    {
        private readonly PokerSafeHandle handle;

        public PokerService(int startingChips, int smallBlind, int bigBlind, int humanPlayerIndex, AIType aiType)
        {
            handle = NativeMethods.Poker_Create(startingChips, smallBlind, bigBlind, humanPlayerIndex, (int)aiType);

            if (handle.IsInvalid)
            {
                handle.Dispose();
                throw new InvalidOperationException("Failed to create poker game.");
            }
        }


        public void StartHand()
        {
            CheckResult(NativeMethods.Poker_StartHand(handle));
        }


        public void ApplyHumanAction(ActionType actionType, int amount)
        {
            CheckResult(NativeMethods.Poker_ApplyHumanAction(handle, (int)actionType, amount));
        }


        public void PlayAIAction()
        {
            CheckResult(NativeMethods.Poker_PlayAIAction(handle));
        }


        public bool IsHumanTurn()
        {
            return CheckResultBool(NativeMethods.Poker_IsHumanTurn(handle));
        }


        public bool IsAITurn()
        {
            return CheckResultBool(NativeMethods.Poker_IsAITurn(handle));
        }


        public bool IsHandFinished()
        {
            return CheckResultBool(NativeMethods.Poker_IsHandFinished(handle));
        }


        public bool IsGameOver()
        {
            return CheckResultBool(NativeMethods.Poker_IsGameOver(handle));
        }


        public GameState GetState()
        {
            CheckResult(NativeMethods.Poker_GetState(handle, out GameStateDTO result));
            return ModelConverter.ConvertGameState(result);
        }


        public LegalActions GetLegalActions()
        {
            CheckResult(NativeMethods.Poker_GetLegalActions(handle, out LegalActionsDTO result));
            return ModelConverter.ConvertLegalActions(result);
        }


        public HandResult GetHandResult()
        {
            CheckResult(NativeMethods.Poker_GetHandResult(handle, out HandResultDTO result));
            return ModelConverter.ConvertHandResult(result);
        }


        public void Dispose()
        {
            handle.Dispose();
        }



        private static void CheckResult(int result)
        {
            if (result != 0)
            {
                throw new InvalidOperationException($"Poker API call failed with error code: {result}");
            }
        }

        private static bool CheckResultBool(int result)
        {
            if (result < 0)
            {
                throw new InvalidOperationException($"Poker API call failed with error code: {result}");
            }
            return result == 1;
        }
    }
}
