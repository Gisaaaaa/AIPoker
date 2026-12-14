using System;
using System.Windows;
using PokerGUI.Models;
using PokerGUI.ViewModels;

namespace PokerGUI
{
    public partial class MainWindow : Window
    {
        private readonly PokerViewModel viewModel;

        internal MainWindow(GameSettings settings)
        {
            InitializeComponent();

            viewModel = new PokerViewModel(
                settings,
                RequestSettings
            );

            try
            {
                DataContext = viewModel;
            }
            catch
            {
                viewModel.Dispose();
                throw;
            }
        }

        private GameSettings? RequestSettings()
        {
            var window = new SetupWindow
            {
                Owner = this,

                WindowStartupLocation =
                    WindowStartupLocation.CenterOwner
            };

            return window.ShowDialog() == true
                ? window.Settings
                : null;
        }

        protected override void OnClosed(EventArgs e)
        {
            viewModel.Dispose();

            base.OnClosed(e);
        }
    }
}