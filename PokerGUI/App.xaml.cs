using System;
using System.Windows;

namespace PokerGUI
{
    public partial class App : Application
    {
        protected override void OnStartup(StartupEventArgs e)
        {
            base.OnStartup(e);

            ShutdownMode = ShutdownMode.OnExplicitShutdown;

            try
            {
                var setupWindow = new SetupWindow();

                if (setupWindow.ShowDialog() != true ||
                    setupWindow.Settings == null)
                {
                    Shutdown();
                    return;
                }

                var mainWindow = new MainWindow(
                    setupWindow.Settings
                );

                MainWindow = mainWindow;

                ShutdownMode = ShutdownMode.OnMainWindowClose;

                mainWindow.Show();
            }
            catch (Exception ex)
            {
                MessageBox.Show(
                    ex.Message,
                    "AI Poker - Startup error",
                    MessageBoxButton.OK,
                    MessageBoxImage.Error
                );

                Shutdown();
            }
        }
    }
}