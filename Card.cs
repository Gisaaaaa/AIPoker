namespace PokerGUI.Models
{
    internal sealed class Card
    {
        public Suit Suit { get; }
        public Rank Rank { get; }
        public bool IsHidden { get; }

        public Card(Suit suit, Rank rank, bool isHidden = false)
        {
            Suit = suit;
            Rank = rank;
            IsHidden = isHidden;
        }

        public string RankText => IsHidden ? "" : Rank switch
        {
            Rank.Ace => "A",
            Rank.King => "K",
            Rank.Queen => "Q",
            Rank.Jack => "J",
            _ => ((int)Rank).ToString()
        };

        public string SuitSymbol => IsHidden ? "" : Suit switch
        {
            Suit.Clubs => "♣",
            Suit.Diamonds => "♦",
            Suit.Hearts => "♥",
            Suit.Spades => "♠",
            _ => ""
        };

        public bool IsRed =>
            !IsHidden && (Suit == Suit.Hearts || Suit == Suit.Diamonds);
    }
}