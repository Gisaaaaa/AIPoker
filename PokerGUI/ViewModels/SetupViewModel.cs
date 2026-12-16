using System;
using PokerGUI.Models;

namespace PokerGUI.ViewModels
{
    internal sealed class SetupViewModel : ViewModelBase
    {
        private int startingChips = 1000;
        private int smallBlind = 10;
        private int bigBlind = 20;

        private AIType selectedAI = AIType.MonteCarloAI;

        private string errorMessage = "";

        public int StartingChips
        {
            get => startingChips;
            set => SetProperty(ref startingChips, value);
        }

        public int SmallBlind
        {
            get => smallBlind;
            set => SetProperty(ref smallBlind, value);
        }

        public int BigBlind
        {
            get => bigBlind;
            set => SetProperty(ref bigBlind, value);
        }

        public AIType SelectedAI
        {
            get => selectedAI;
            set => SetProperty(ref selectedAI, value);
        }

        public AIType[] AvailableAITypes { get; } =
            Enum.GetValues<AIType>();

        public string ErrorMessage
        {
            get => errorMessage;
            private set => SetProperty(ref errorMessage, value);
        }

        public GameSettings CreateSettings()
        {
            ErrorMessage = "";

            try
            {
                return new GameSettings(
                    StartingChips,
                    SmallBlind,
                    BigBlind,
                    SelectedAI
                );
            }
            catch (ArgumentException ex)
            {
                ErrorMessage = ex.Message;
                throw;
            }
        }
    }
}