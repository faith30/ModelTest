#include "ExplorerPIEValidationLibrary.h"
#include "Editor.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "PlayInEditorDataTypes.h"

void UExplorerPIEValidationLibrary::StartPIE(bool bMultiplayer)
{
 FRequestPlaySessionParams Params;
 Params.EditorPlaySettings=NewObject<ULevelEditorPlaySettings>();
 Params.EditorPlaySettings->SetPlayNetMode(bMultiplayer ? PIE_Client : PIE_Standalone);
 Params.EditorPlaySettings->SetPlayNumberOfClients(bMultiplayer ? 2 : 1);
 Params.EditorPlaySettings->SetRunUnderOneProcess(true);
 Params.EditorPlaySettings->EnableGameSound=false;
 Params.GlobalMapOverride=TEXT("/ShooterExplorer/Maps/L_InventoryTestMap");
 Params.bAllowOnlineSubsystem=false;
 GEditor->RequestPlaySession(Params);
}
