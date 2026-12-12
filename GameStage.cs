namespace PokerGUI.Models
{
    internal enum GameStage
    {
        WaitingForHand = 0,
        Preflop,
        Flop,
        Turn,
        River,
        Showdown,
        HandFinished
    }
}