
using System;
using System.Collections.Generic;
using System.Collections.ObjectModel;
using System.Threading;
using System.Threading.Tasks;
using PokerGUI.Commands;
using PokerGUI.Models;
using PokerGUI.Services;

namespace PokerGUI.ViewModels
{
    internal sealed class PokerViewModel : ViewModelBase, IDisposable
    {
        private GameSettings settings;

        private readonly Func<GameSettings?> requestSettings;

        private readonly CancellationTokenSource lifetime = new();

        private PokerService pokerService;

        private bool disposed;
        private bool isBusy;
        private bool hasError;
        private bool updatingState;

        private int betAmount;
        private int handNumber;

        private string statusText = "";





        public GameState State { get; private set; }
        public LegalActions LegalActions { get; private set; }
        public HandResult HandResult { get; private set; }

        public bool IsGameOver { get; private set; }

        public ObservableCollection<string> History { get; } = new();




        public RelayCommand StartHandCommand { get; }
        public RelayCommand NewGameCommand { get; }

        public RelayCommand FoldCommand { get; }
        public RelayCommand CheckCommand { get; }
        public RelayCommand CallCommand { get; }
        public RelayCommand BetCommand { get; }
        public RelayCommand RaiseCommand { get; }
        public RelayCommand AllInCommand { get; }

        public RelayCommand MinCommand { get; }
        public RelayCommand HalfPotCommand { get; }
        public RelayCommand PotCommand { get; }
        public RelayCommand MaxCommand { get; }




        public PokerViewModel(
            GameSettings settings,
            Func<GameSettings?> requestSettings)
        {
            this.settings = settings;
            this.requestSettings = requestSettings;

            pokerService = CreateSession(settings);

            try
            {
                State = pokerService.GetState();
                LegalActions = pokerService.GetLegalActions();
                HandResult = pokerService.GetHandResult();
                IsGameOver = pokerService.IsGameOver();
            }
            catch
            {
                pokerService.Dispose();
                lifetime.Dispose();
                throw;
            }

            StartHandCommand = new RelayCommand(
                async () => await StartHandAsync(),
                CanStartHand
            );

            NewGameCommand = new RelayCommand(
                NewGame,
                () => !disposed && !IsBusy
            );

            FoldCommand = new RelayCommand(
                async () => await HumanActionAsync(
                    ActionType.Fold, 0),
                () => CanHumanAct && LegalActions.CanFold
            );

            CheckCommand = new RelayCommand(
                async () => await HumanActionAsync(
                    ActionType.Check, 0),
                () => CanHumanAct && LegalActions.CanCheck
            );

            CallCommand = new RelayCommand(
                async () => await HumanActionAsync(
                    ActionType.Call, LegalActions.CallAmount),
                () => CanHumanAct && LegalActions.CanCall
            );

            BetCommand = new RelayCommand(
                async () => await HumanActionAsync(
                    ActionType.Bet, BetAmount),
                () => CanHumanAct &&
                      LegalActions.CanBet &&
                      BetAmount >= LegalActions.MinBet &&
                      BetAmount <= LegalActions.MaxBet
            );

            RaiseCommand = new RelayCommand(
                async () => await HumanActionAsync(
                    ActionType.Raise, BetAmount),
                () => CanHumanAct &&
                      LegalActions.CanRaise &&
                      BetAmount >= LegalActions.MinRaise &&
                      BetAmount <= LegalActions.MaxRaise
            );

            AllInCommand = new RelayCommand(
                async () => await AllInAsync(),
                CanAllIn
            );

            MinCommand = new RelayCommand(
                () => BetAmount = MinimumBetAmount,
                () => CanAdjustAmount
            );

            HalfPotCommand = new RelayCommand(
                () => SetPreset(0.5),
                () => CanAdjustAmount
            );

            PotCommand = new RelayCommand(
                () => SetPreset(1),
                () => CanAdjustAmount
            );

            MaxCommand = new RelayCommand(
                () => BetAmount = MaximumBetAmount,
                () => CanAdjustAmount
            );

            betAmount = MinimumBetAmount;

            UpdateStatus();

            AddLog($"New match - AI: {settings.AIType}");
        }


        // SESSION

        private static PokerService CreateSession(
            GameSettings settings)
        {
            return new PokerService(
                settings.StartingChips,
                settings.SmallBlind,
                settings.BigBlind,
                0,
                settings.AIType
            );
        }


        // COMMAND VALIDATION

        private bool CanInteract =>
            !disposed && !IsBusy && !hasError;

        private bool CanHumanAct =>
            CanInteract &&
            State.IsHumanTurn &&
            !State.IsHandFinished &&
            !IsGameOver;

        private bool CanStartHand()
        {
            return CanInteract &&
                   !IsGameOver &&
                   (State.Stage == GameStage.WaitingForHand ||
                    State.IsHandFinished);
        }


        // GENERAL PROPERTIES

        public bool IsBusy
        {
            get => isBusy;

            private set
            {
                if (SetProperty(ref isBusy, value))
                {
                    OnPropertyChanged(nameof(CanAdjustAmount));

                    RefreshCommands();
                }
            }
        }

        public string StatusText
        {
            get => statusText;
            private set => SetProperty(ref statusText, value);
        }

        public int HandNumber => handNumber;

        public string HandButtonText =>
            handNumber == 0 ? "Start hand" : "Next hand";


        // BET PROPERTIES

        public bool CanAdjustAmount =>
            CanHumanAct &&
            (LegalActions.CanBet || LegalActions.CanRaise);

        public int MinimumBetAmount =>
            LegalActions.CanBet ? LegalActions.MinBet :
            LegalActions.CanRaise ? LegalActions.MinRaise : 0;

        public int MaximumBetAmount =>
            LegalActions.CanBet ? LegalActions.MaxBet :
            LegalActions.CanRaise ? LegalActions.MaxRaise : 0;

        public int BetAmount
        {
            get => betAmount;

            set
            {
                if (updatingState)
                    return;

                int clamped = Math.Clamp(
                    value,
                    MinimumBetAmount,
                    MaximumBetAmount
                );

                if (SetProperty(ref betAmount, clamped))
                    RefreshCommands();
            }
        }

        public string AmountCaption =>
            LegalActions.CanRaise
                ? "Raise contribution (includes call)"
                : "Bet contribution";


        // PLAYER PROPERTIES

        public string HumanSeat =>
            SeatText(State.HumanPlayerIndex);

        public string AISeat =>
            SeatText(State.AIPlayerIndex);

        private string SeatText(int index)
        {
            if (State.Stage == GameStage.WaitingForHand)
                return "READY";

            return index == State.DealerIndex
                ? "D / SB"
                : "BB";
        }

        public string HumanPlayerStatus =>
            PlayerStatus(State.HumanPlayer);

        public string AIPlayerStatus =>
            PlayerStatus(State.AIPlayer);

        private string PlayerStatus(Player player)
        {
            if (player.IsFolded)
                return "FOLDED";

            if (player.IsAllIn)
                return "ALL-IN";

            if (!State.IsHandFinished &&
                State.CurrentPlayerIndex == player.Id)
            {
                return "TO ACT";
            }

            return "";
        }

        public bool HumanActive =>
            State.IsHumanTurn && !State.IsHandFinished;

        public bool AIActive =>
            State.IsAITurn && !State.IsHandFinished;


        // CARD PROPERTIES

        public IReadOnlyList<CardSlot> HumanCards =>
            MakeSlots(State.HumanPlayer.HoleCards, 2);

        public IReadOnlyList<CardSlot> AICards =>
            MakeSlots(State.AIPlayer.HoleCards, 2);

        public IReadOnlyList<CardSlot> BoardCards =>
            MakeSlots(State.CommunityCards, 5);

        private static IReadOnlyList<CardSlot> MakeSlots(
            IReadOnlyList<Card> cards,
            int count)
        {
            var slots = new CardSlot[count];

            for (int i = 0; i < count; i++)
            {
                slots[i] = new CardSlot(
                    i < cards.Count ? cards[i] : null
                );
            }

            return slots;
        }


        // HAND RESULT

        public string HumanHandText =>
            HandText(State.HumanPlayerIndex);

        public string AIHandText =>
            HandText(State.AIPlayerIndex);

        private string HandText(int index)
        {
            if (HandResult.HasShowdown &&
                HandResult.HandValues.Count > index)
            {
                return HandResult.HandValues[index].RankText;
            }

            return "";
        }

        public string ResultText
        {
            get
            {
                if (!HandResult.IsValid)
                    return "No completed hand";

                if (HandResult.IsSplitPot)
                    return $"Split pot - {HandResult.Pot:N0} chips";

                string winner =
                    HandResult.WinnerIndex == State.HumanPlayerIndex
                        ? "You win"
                        : "AI wins";

                string reason = HandResult.EndedByFold
                    ? "fold"
                    : "showdown";

                return $"{winner} - {HandResult.Pot:N0} chips - {reason}";
            }
        }

        public string PayoutText
        {
            get
            {
                if (!HandResult.IsValid ||
                    HandResult.Payouts.Count < 2)
                {
                    return "";
                }

                return
                    $"You +{HandResult.Payouts[State.HumanPlayerIndex]:N0}" +
                    $"   |   AI +{HandResult.Payouts[State.AIPlayerIndex]:N0}";
            }
        }


        // BET PRESETS

        private void SetPreset(double fraction)
        {
            if (!CanAdjustAmount)
                return;

            int call = LegalActions.CanRaise
                ? LegalActions.CallAmount
                : 0;

            double desired =
                call + (State.Pot + (double)call) * fraction;

            BetAmount = (int)Math.Clamp(
                Math.Ceiling(desired),
                MinimumBetAmount,
                MaximumBetAmount
            );
        }


        // ALL-IN

        private bool CanAllIn()
        {
            if (!CanHumanAct)
                return false;

            int chips = State.HumanPlayer.Chips;

            return
                (LegalActions.CanBet &&
                 LegalActions.MaxBet == chips) ||

                (LegalActions.CanRaise &&
                 LegalActions.MaxRaise == chips) ||

                (LegalActions.CanCall &&
                 LegalActions.CallAmount == chips);
        }

        private Task AllInAsync()
        {
            if (!CanAllIn())
                return Task.CompletedTask;

            int chips = State.HumanPlayer.Chips;

            ActionType type =
                LegalActions.CanBet &&
                LegalActions.MaxBet == chips
                    ? ActionType.Bet
                    : LegalActions.CanRaise &&
                      LegalActions.MaxRaise == chips
                        ? ActionType.Raise
                        : ActionType.Call;

            return HumanActionAsync(type, chips);
        }


        // START HAND

        private Task StartHandAsync()
        {
            if (!CanStartHand())
                return Task.CompletedTask;

            return ExecuteAsync(() =>
            {
                pokerService.StartHand();

                handNumber++;

                AddLog($"--- Hand #{handNumber} ---");
            });
        }


        // HUMAN ACTION

        private Task HumanActionAsync(
            ActionType type,
            int amount)
        {
            if (!CanHumanAct)
                return Task.CompletedTask;

            bool legal = type switch
            {
                ActionType.Fold =>
                    LegalActions.CanFold && amount == 0,

                ActionType.Check =>
                    LegalActions.CanCheck && amount == 0,

                ActionType.Call =>
                    LegalActions.CanCall &&
                    amount == LegalActions.CallAmount,

                ActionType.Bet =>
                    LegalActions.CanBet &&
                    amount >= LegalActions.MinBet &&
                    amount <= LegalActions.MaxBet,

                ActionType.Raise =>
                    LegalActions.CanRaise &&
                    amount >= LegalActions.MinRaise &&
                    amount <= LegalActions.MaxRaise,

                _ => false
            };

            if (!legal)
                return Task.CompletedTask;

            return ExecuteAsync(() =>
            {
                bool allIn =
                    amount > 0 &&
                    amount == State.HumanPlayer.Chips;

                pokerService.ApplyHumanAction(type, amount);

                AddLog(
                    $"You: {type}" +
                    (amount > 0 ? $" {amount:N0}" : "") +
                    (allIn ? " (all-in)" : "")
                );
            });
        }


        // ACTION EXECUTION AND AI

        private async Task ExecuteAsync(Action action)
        {
            if (!CanInteract)
                return;

            var token = lifetime.Token;

            try
            {
                IsBusy = true;

                var previousStage = State.Stage;

                action();

                RefreshState();

                LogTransition(previousStage);

                int aiActions = 0;

                while (!disposed &&
                       State.IsAITurn &&
                       !State.IsHandFinished &&
                       !IsGameOver)
                {
                    if (++aiActions > 100)
                    {
                        throw new InvalidOperationException(
                            "Unexpected AI action loop."
                        );
                    }

                    await Task.Delay(500, token);

                    if (disposed)
                        return;

                    var before = State;

                    pokerService.PlayAIAction();

                    RefreshState();

                    LogAIAction(before);

                    LogTransition(before.Stage);
                }
            }
            catch (OperationCanceledException) when (disposed)
            {
            }
            catch (Exception ex)
            {
                if (!disposed)
                    ReportError(ex);
            }
            finally
            {
                if (!disposed)
                    IsBusy = false;
            }
        }


        // ACTION HISTORY

        private void LogAIAction(GameState before)
        {
            if (State.AIPlayer.IsFolded)
            {
                AddLog("AI: Fold");
                return;
            }

            if (State.IsHandFinished)
            {
                AddLog("AI: acted - hand completed");
                return;
            }

            int amount =
                State.AIPlayer.TotalBet -
                before.AIPlayer.TotalBet;

            if (amount < 0)
            {
                AddLog("AI: acted");
                return;
            }

            int toCall = Math.Max(
                0,
                before.HighestBet -
                before.AIPlayer.CurrentBet
            );

            string type;

            if (amount == 0)
                type = toCall == 0 ? "Check" : "acted";
            else if (amount <= toCall)
                type = "Call";
            else if (before.HighestBet == 0)
                type = "Bet";
            else
                type = "Raise";

            AddLog(
                $"AI: {type}" +
                (amount > 0 ? $" {amount:N0}" : "") +
                (State.AIPlayer.IsAllIn ? " (all-in)" : "")
            );
        }

        private void LogTransition(GameStage previous)
        {
            if (State.IsHandFinished &&
                previous != GameStage.HandFinished)
            {
                AddLog(ResultText);
            }
            else if (State.Stage != previous)
            {
                AddLog($"{State.Stage} - pot {State.Pot:N0}");
            }
        }

        private void AddLog(string text)
        {
            History.Insert(0, text);

            if (History.Count > 200)
                History.RemoveAt(History.Count - 1);
        }


        // NEW MATCH

        private void NewGame()
        {
            if (disposed || IsBusy)
                return;

            PokerService? replacement = null;

            try
            {
                IsBusy = true;

                GameSettings? newSettings = requestSettings();

                if (newSettings == null || disposed)
                    return;

                replacement = CreateSession(newSettings);

                var state = replacement.GetState();
                var legal = replacement.GetLegalActions();
                var result = replacement.GetHandResult();

                bool over = replacement.IsGameOver();

                var previous = pokerService;

                pokerService = replacement;
                replacement = null;

                settings = newSettings;

                previous.Dispose();

                handNumber = 0;
                hasError = false;

                History.Clear();

                Publish(state, legal, result, over);

                AddLog($"New match - AI: {settings.AIType}");
            }
            catch (Exception ex)
            {
                if (!disposed)
                    ReportError(ex);
            }
            finally
            {
                replacement?.Dispose();

                if (!disposed)
                    IsBusy = false;
            }
        }


        // STATE REFRESH

        private void RefreshState()
        {
            Publish(
                pokerService.GetState(),
                pokerService.GetLegalActions(),
                pokerService.GetHandResult(),
                pokerService.IsGameOver()
            );
        }

        private void Publish(
            GameState state,
            LegalActions legal,
            HandResult result,
            bool over)
        {
            updatingState = true;

            try
            {
                State = state;
                LegalActions = legal;
                HandResult = result;
                IsGameOver = over;

                betAmount = MinimumBetAmount;

                foreach (string name in new[]
                {
                    nameof(State),
                    nameof(LegalActions),
                    nameof(HandResult),
                    nameof(IsGameOver),

                    nameof(HandNumber),
                    nameof(HandButtonText),

                    nameof(MaximumBetAmount),
                    nameof(MinimumBetAmount),
                    nameof(BetAmount),
                    nameof(CanAdjustAmount),
                    nameof(AmountCaption),

                    nameof(HumanSeat),
                    nameof(AISeat),

                    nameof(HumanPlayerStatus),
                    nameof(AIPlayerStatus),

                    nameof(HumanActive),
                    nameof(AIActive),

                    nameof(HumanCards),
                    nameof(AICards),
                    nameof(BoardCards),

                    nameof(HumanHandText),
                    nameof(AIHandText),

                    nameof(ResultText),
                    nameof(PayoutText)
                })
                {
                    OnPropertyChanged(name);
                }
            }
            finally
            {
                updatingState = false;
            }

            UpdateStatus();

            RefreshCommands();
        }


        // COMMAND REFRESH

        private void RefreshCommands()
        {
            foreach (var command in new[]
            {
                StartHandCommand,
                NewGameCommand,

                FoldCommand,
                CheckCommand,
                CallCommand,
                BetCommand,
                RaiseCommand,
                AllInCommand,

                MinCommand,
                HalfPotCommand,
                PotCommand,
                MaxCommand
            })
            {
                command.RaiseCanExecuteChanged();
            }
        }


        // STATUS

        private void UpdateStatus()
        {
            if (IsGameOver)
            {
                StatusText =
                    State.HumanPlayer.Chips > 0
                        ? "Match over - you win!"
                        : "Match over - AI wins.";

                return;
            }

            if (State.IsHandFinished)
            {
                StatusText = ResultText;
                return;
            }

            if (State.Stage == GameStage.WaitingForHand)
            {
                StatusText = "Press Start hand to begin.";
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


        // ERROR HANDLING

        private void ReportError(Exception ex)
        {
            hasError = true;

            StatusText =
                $"Error: {ex.Message} - start a new match.";

            AddLog(StatusText);

            OnPropertyChanged(nameof(CanAdjustAmount));

            RefreshCommands();
        }


        // CLEANUP

        public void Dispose()
        {
            if (disposed)
                return;

            disposed = true;

            lifetime.Cancel();
            lifetime.Dispose();

            pokerService.Dispose();
        }
    }


    internal sealed class CardSlot
    {
        private readonly Card? card;

        public CardSlot(Card? card)
        {
            this.card = card;
        }

        public bool IsEmpty => card == null;

        public bool IsHidden => card?.IsHidden ?? false;

        public bool IsRed => card?.IsRed ?? false;

        public string RankText => card?.RankText ?? "";

        public string SuitSymbol => card?.SuitSymbol ?? "";
    }
}
