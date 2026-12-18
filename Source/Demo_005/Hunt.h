#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Character.h"
#include "GameFramework/HUD.h"
#include "Components/SkeletalMeshComponent.h"
#include "RootDistance.inl"
#include "Hunt.generated.h"

namespace HunterCut {
 inline constexpr float Duration[]={.72f,.78f,1.02f};
 inline constexpr float Contact[]={.31f,.34f,.51f};
 inline constexpr float Start[]={0.f,Duration[0],Duration[0]+Duration[1]};
 inline constexpr float End=Start[2]+Duration[2];
 inline float Frame(int Id,float T){
    const float Peak=Contact[Id]/Duration[Id];
    return FMath::Clamp(T<Peak?10*T/Peak:10+14*(T-Peak)/(1-Peak),0.f,24.f);
 }
 inline float Distance(int Id,float T){
    const float F=Frame(Id,T);
    const int K=FMath::Min(23,FMath::FloorToInt(F));
    return FMath::Lerp(RootDistance[Id][K],RootDistance[Id][K+1],F-K);
 }
 inline int Style(float Time){return Time<Start[1]?1:Time<Start[2]?2:3;}
 inline float Phase(float Time,int Id){return (Time-Start[Id-1])/Duration[Id-1];}
}

UCLASS()
class UHuntMesh : public USkeletalMeshComponent {
 GENERATED_BODY()
public:
 virtual void FinalizeBoneTransform() override;
 TArray<FTransform> PreviousLocal;
 FVector LocalBladeTip=FVector::ZeroVector;
 TArray<FTransform> BlendSource;
 const UObject* LastClip=nullptr;
 double BlendStart=-1;
};

UCLASS()
class AHuntMode : public AGameModeBase {
 GENERATED_BODY()
public:
 AHuntMode();
 virtual void InitGame(const FString&,const FString&,FString&) override;
};
UCLASS()
class AHuntHUD : public AHUD {
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
};
UCLASS()
class AHunter : public ACharacter {
 GENERATED_BODY()
public:
 AHunter(const FObjectInitializer& Init);
 float CommandTime=0;
 int Combo=0;
 float LastCut=-10,Zoom=0,CutLength=.42f,RecallFX=0,SwapFX=0,Rise=0,Finisher=0;
 FVector OriginFX=FVector::ZeroVector,ReturnFrom=FVector::ZeroVector,StrikePoint=FVector::ZeroVector;
 bool EchoCut=false;
 float Chain=-1,LandTime=0;
 int Hits=0;
 bool BodyPending=false,WasAir=false;
 void AdvanceStrikes(float Dt);
 void Impact(bool BodyHit,bool ShadowHit);
 FVector MoveIntent=FVector::ZeroVector,CutDir=FVector::ForwardVector;
 bool HasMoveInput=false;
 float PreviousGroundSpeed=0;
 float StopTime=0;
 float GroundInputTime=0;
 FVector StepHeading=FVector::ZeroVector;
 float PivotPhase=1.f,PivotYaw=0,PivotAngle=0;
 float StartAge=1.f;
 bool LeadRight=true;
 float AirStride=0, AirPose=0, ImpactSpeed=0, LandingDuration=0;
 float Travel=0,StepProgress=0,Lean=0,QueueTime=0;
 int Focus=-1,EchoFocus=-1;
 float EchoTravel=0;
 bool CanTrack(int Index,FVector From)const;
 void DriveEcho(int Index,float Begin,float End);
 float AssistRange=355,AssistHalfAngle=55,Stride=100;
 void StartStride();
 void Drive(float Dt);
 void Motion(float Dt);
 UPROPERTY() TObjectPtr<UAnimSequence> Walk;
 UPROPERTY() TObjectPtr<UAnimSequence> MeshyWalk;
 UPROPERTY() TObjectPtr<UAnimSequence> MeshyRun;
 UPROPERTY() TObjectPtr<UAnimSequence> MeshyStop;
 UPROPERTY() TObjectPtr<UAnimSequence> Leap;
 UPROPERTY() TObjectPtr<UAnimSequence> Fall;
 UPROPERTY() TObjectPtr<UAnimSequence> Land;
 UPROPERTY() TObjectPtr<UAnimSequence> AttackClip;
 UPROPERTY() TObjectPtr<UAnimSequence> AttackClips[3];
 class UCameraComponent* Lens=nullptr;
 TArray<UStaticMeshComponent*> InkDrops,Parasite;
 void UpdateStyle(float Dt);
 float ChargePose() const;
 bool Pulling=false;
 virtual void BeginPlay() override;
 virtual void Tick(float Dt) override;
 struct FTarget {
 FVector P,Home,Strike;
 AActor* Model=nullptr;
 float HP=500,Respawn=0,MarksLeft=0,Immune=0,Flash=0,Warn=0,Recovery=0;
 int Marks=0,Damage=0;
 bool Aggro=false;
 };
 TArray<FTarget> Enemies;
 enum Phase { Home, Flying, Out, Bound };
 Phase State=Home;
 FVector Shadow,Goal,Aim,Anchor,Safe;
 int Lock=-1,Victim=-1,Follow=-1;
 bool Valid=false,DownL=false,DownR=false,UsedL=false,UsedR=false;
 float L=0,R=0,CD=0,Veil=0,Bind=0,HP=100,Next=0,Arc=0,Toast=0,Clock=0;
 float Cooldown=10,Duration=1.5,RootTime=2.5,Charge=.8,Range=1500,Angle=5,Life=5,Body=.3,Echo=.5;
 FString Note;
 AActor *Ghost=nullptr,*Marker=nullptr;
 class USkeletalMeshComponent* Twin=nullptr;
 UPROPERTY() TObjectPtr<class UAnimSequence> Idle;
 UPROPERTY() TArray<TObjectPtr<UAnimSequence>> Steps;
 void Build();
 void ResetFight();
 void AimAt();
 float HeightLimit=500;
 FVector Feet() const;
 bool FindAnchor(FVector Eye,FVector Direction,FVector& Point,bool& Wall) const;
 void Recall();
 void Attack();
 void Use();
 void Cast();
 void Deploy();
 void Hurt(int Id,int Amount,bool Mark);
 void Notify(FString Text);
 void UpdateEnemies(float Dt);
 bool Clear(FVector A,FVector B) const;
 bool Landing(FVector P,FVector& Result) const;
};



