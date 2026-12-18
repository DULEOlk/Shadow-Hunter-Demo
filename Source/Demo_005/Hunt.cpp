#include "Hunt.h"
#include "GameFramework/PlayerStart.h"
#include "Animation/AnimSequence.h"
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, Demo_005, "Demo_005");
AHuntMode::AHuntMode(){DefaultPawnClass=AHunter::StaticClass();HUDClass=AHuntHUD::StaticClass();}
void AHuntMode::InitGame(const FString& Map,const FString& Options,FString& Error){
 Super::InitGame(Map,Options,Error);
 GetWorld()->SpawnActor<APlayerStart>(FVector(0,0,100),FRotator::ZeroRotator);
}
