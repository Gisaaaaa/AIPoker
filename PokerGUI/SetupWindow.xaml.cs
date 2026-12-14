using System;
using System.Windows;
using System.Windows.Controls;
using PokerGUI.Models;
using PokerGUI.ViewModels;

namespace PokerGUI
{
    public partial class SetupWindow : Window
    {
        private readonly SetupViewModel viewModel;

        internal GameSettings? Settings { get; private set; }

        public SetupWindow()
        {
            InitializeComponent();

            viewModel = new SetupViewModel();
            DataContext = viewModel;
        }

        private void StartMatch_Click(
            object sender,
            RoutedEventArgs e)
        {
            if (Validation.GetHasError(StartingChipsInput) ||
                Validation.GetHasError(SmallBlindInput) ||
                Validation.GetHasError(BigBlindInput))
            {
                MessageBox.Show(
                    this,
                    "Please enter valid integer values.",
                    "Invalid input",
                    MessageBoxButton.OK,
                    MessageBoxImage.Warning
                );

                return;
            }

            try
            {
                Settings = viewModel.CreateSettings();
                DialogResult = true;
            }
            catch (ArgumentException)
            {
                // ErrorMessage is displayed through binding.
            }
        }
    }
}