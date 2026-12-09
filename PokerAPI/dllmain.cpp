// dllmain.cpp : Defines the entry point for the DLL application.
#include "pch.h"
#include "PokerGame.h"

extern "C" __declspec(dllexport) int TestConnection() {
    PokerGame game(1000, 10, 20);
    game.startHand();

    return game.getState().getPot();
}


BOOL APIENTRY DllMain( HMODULE hModule,
                       DWORD  ul_reason_for_call,
                       LPVOID lpReserved
                     )
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}

