
using System;
using System.Threading.Tasks;
using PokerGUI.Models;
using PokerGUI.Services;
using PokerGUI.Commands;

namespace PokerGUI.ViewModels
{
    internal sealed class PokerViewModel : ViewModelBase, IDisposable
    {
        private readonly PokerService pokerService;

        private int betAmount;
        private bool isBusy;
        private bool disposed;
        private bool hasError;
        private string statusText = "";

        public GameState State { get; private set; }
        public LegalActions LegalActions { get; private set; }
        public HandResult HandResult { get; private set; }

        public bool IsGameOver { get; private set; }



        public RelayCommand StartHandCommand { get; }
        public RelayCommand FoldCommand { get; }
        public RelayCommand CheckCommand { get; }
        public RelayCommand CallCommand { get; }
        public RelayCommand BetCommand { get; }
        public RelayCommand RaiseCommand { get; }



        public int BetAmount
        {
            get => betAmount;
            set
            {
                if (SetProperty(ref betAmount, value))
                {
                    BetCommand.RaiseCanExecuteChanged();
                    RaiseCommand.RaiseCanExecuteChanged();
                }
            }
        }

        public bool IsBusy
        {
            get => isBusy;
            private set
            {
                if (SetProperty(ref isBusy, value))
                    RefreshCommands();
            }
        }

        public string StatusText
        {
            get => statusText;
            private set => SetProperty(ref statusText, value);
        }

        public int MinimumBetAmount =>  LegalActions.CanBet ? LegalActions.MinBet :LegalActions.CanRaise ? LegalActions.MinRaise : 0;

        public int MaximumBetAmount => LegalActions.CanBet ? LegalActions.MaxBet : LegalActions.CanRaise ? LegalActions.MaxRaise : 0;

        private bool CanInteract => !IsBusy && !disposed && !hasError;

        private bool CanHumanAct => CanInteract && State.IsHumanTurn;



        public PokerViewModel(PokerService pokerService)
        {
            this.pokerService = pokerService;

            State = pokerService.GetState();
            LegalActions = pokerService.GetLegalActions();
            HandResult = pokerService.GetHandResult();
            IsGameOver = pokerService.IsGameOver();

            StartHandCommand = new RelayCommand(async () => await StartHand(), CanStartHand);

            FoldCommand = new RelayCommand(async () => await Fold(),() => CanHumanAct && LegalActions.CanFold);

            CheckCommand = new RelayCommand(async () => await Check(), () => CanHumanAct && LegalActions.CanCheck);

            CallCommand = new RelayCommand(async () => await Call(), () => CanHumanAct && LegalActions.CanCall);

            BetCommand = new RelayCommand(async () => await Bet(), CanBet);

            RaiseCommand = new RelayCommand(async () => await Raise(), CanRaise);

            BetAmount = MinimumBetAmount;

            UpdateStatus();
        }



        private Task StartHand()
        {
            return ExecuteActionAsync(() =>
            {
                pokerService.StartHand();
            });
        }

        private Task Fold()
        {
            return ExecuteActionAsync(() =>
            {
                pokerService.ApplyHumanAction(ActionType.Fold, 0);
            });
        }

        private Task Check()
        {
            return ExecuteActionAsync(() =>
            {
                pokerService.ApplyHumanAction(ActionType.Check, 0);
            });
        }

        private Task Call()
        {
            return ExecuteActionAsync(() =>
            {
                pokerService.ApplyHumanAction(
                    ActionType.Call,
                    LegalActions.CallAmount
                );
            });
        }

        private Task Bet()
        {
            return ExecuteActionAsync(() =>
            {
                pokerService.ApplyHumanAction(
                    ActionType.Bet,
                    BetAmount
                );
            });
        }

        private Task Raise()
        {
            return ExecuteActionAsync(() =>
            {
                pokerService.ApplyHumanAction(
                    ActionType.Raise,
                    BetAmount
                );
            });
        }



        private async Task ExecuteActionAsync(Action action)
        {
            if (!CanInteract)
                return;

            try
            {
                IsBusy = true;

                action();

                RefreshState();

                await PlayAITurnsAsync();
            }
            catch (Exception ex)
            {
                if (!disposed)
                {
                    hasError = true;
                    StatusText = $"Error: {ex.Message}";
                }
            }
            finally
            {
                if (!disposed)
                    IsBusy = false;
            }
        }

        private async Task PlayAITurnsAsync()
        {
            while (!disposed &&
                   State.IsAITurn &&
                   !State.IsHandFinished &&
                   !IsGameOver)
            {
                await Task.Delay(500);

                if (disposed)
                    return;

                pokerService.PlayAIAction();

                RefreshState();
            }
        }



        private bool CanStartHand()
        {
            return CanInteract &&
                   !IsGameOver &&
                   (State.Stage == GameStage.WaitingForHand ||
                    State.IsHandFinished);
        }

        private bool CanBet()
        {
            return CanHumanAct &&
                   LegalActions.CanBet &&
                   BetAmount >= LegalActions.MinBet &&
                   BetAmount <= LegalActions.MaxBet;
        }

        private bool CanRaise()
        {
            return CanHumanAct &&
                   LegalActions.CanRaise &&
                   BetAmount >= LegalActions.MinRaise &&
                   BetAmount <= LegalActions.MaxRaise;
        }



        private void RefreshState()
        {
            State = pokerService.GetState();
            LegalActions = pokerService.GetLegalActions();
            HandResult = pokerService.GetHandResult();
            IsGameOver = pokerService.IsGameOver();

            OnPropertyChanged(nameof(State));
            OnPropertyChanged(nameof(LegalActions));
            OnPropertyChanged(nameof(HandResult));
            OnPropertyChanged(nameof(IsGameOver));

            OnPropertyChanged(nameof(MinimumBetAmount));
            OnPropertyChanged(nameof(MaximumBetAmount));

            BetAmount = MinimumBetAmount;

            UpdateStatus();
            RefreshCommands();
        }

        private void RefreshCommands()
        {
            StartHandCommand.RaiseCanExecuteChanged();
            FoldCommand.RaiseCanExecuteChanged();
            CheckCommand.RaiseCanExecuteChanged();
            CallCommand.RaiseCanExecuteChanged();
            BetCommand.RaiseCanExecuteChanged();
            RaiseCommand.RaiseCanExecuteChanged();
        }


        private void UpdateStatus()
        {
            if (IsGameOver)
            {
                StatusText = State.HumanPlayer.Chips > 0
                    ? "Game over. You won the game!"
                    : "Game over. AI won the game.";

                return;
            }

            if (State.Stage == GameStage.WaitingForHand)
            {
                StatusText = "Press Start Hand to begin.";
                return;
            }

            if (State.IsHandFinished && HandResult.IsValid)
            {
                if (HandResult.IsSplitPot)
                {
                    StatusText =
                        $"Split pot: {HandResult.Pot} chips.";
                }
                else
                {
                    string winner =
                        HandResult.WinnerIndex == State.HumanPlayerIndex
                            ? "You"
                            : "AI";

                    string reason = HandResult.EndedByFold
                        ? " by fold"
                        : "";

                    StatusText =
                        $"{winner} won {HandResult.Pot} chips{reason}.";
                }

                return;
            }

            if (State.IsAITurn)
            {
                StatusText = "AI is thinking...";
                return;
            }

            if (State.IsHumanTurn)
            {
                StatusText = "Your turn.";
                return;
            }

            StatusText = State.Stage.ToString();
        }


        public void Dispose()
        {
            disposed = true;
        }
    }
}
