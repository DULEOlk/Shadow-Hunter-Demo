#include "Hunt.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "GameFramework/CharacterMovementComponent.h"

bool AHunter::CanTrack(int Index,FVector From)const{
 if(!Enemies.IsValidIndex(Index))return false;
 const auto& E=Enemies[Index];
 return E.HP>0&&FVector::Dist2D(From,E.P)<=AssistRange+45&&FMath::Abs(E.P.Z-From.Z)<=105&&Clear(From,E.P);
}
void AHunter::StartStride(){
 const FVector P=Feet();
 const FVector CameraDir=FRotator(0,GetControlRotation().Yaw,0).Vector();
 const FVector Intent=MoveIntent.IsNearlyZero()?CameraDir:MoveIntent;
 CutDir=Intent;
 const int Previous=Combo>1&&CanTrack(Focus,P)?Focus:-1;
 Focus=-1;
 Travel=Stride*(Combo==1?.66f:Combo==2?.48f:.9f);
 StepProgress=0;
 float Score=-10;
 for(int i=0;i<Enemies.Num();i++){
 const auto& Target=Enemies[i];
 FVector Delta=Target.P-P;
 float Distance=Delta.Size2D();
 if(Target.HP<=0||(Distance>AssistRange&&i!=Previous)||Distance<1||FMath::Abs(Delta.Z)>105||!Clear(P,Target.P))continue;
 FVector Dir=Delta.GetSafeNormal2D();
 float Dot=Intent.Dot(Dir);
 if(i!=Previous&&Dot<FMath::Cos(FMath::DegreesToRadians(AssistHalfAngle)))continue;
 float Rank=(i==Previous?4.f:0.f)+Dot+.18f*CameraDir.Dot(Dir)-.27f*Distance/AssistRange+(i==Lock?.17f:0.f);
 if(Rank>Score){Score=Rank;Focus=i;CutDir=Dir;}
 }
 if(Focus>=0){
 float Gap=FVector::Dist2D(Enemies[Focus].P,P);
 Travel=FMath::Clamp(Gap-138.f,0.f,Stride*(Combo==3?1.2f:1.06f));
 }
 if(AttackClip)Travel*=.38f;
 if(GetCharacterMovement()->IsFalling())Travel=0;

}

void AHunter::Drive(float Dt){
 float T=1-Arc/CutLength;
 bool Committed=Arc>0&&Finisher<=0&&Combo>=1&&Combo<=3;
 if(Committed&&Focus>=0){
    if(!CanTrack(Focus,Feet()))Focus=-1;
    else{
        const FVector To=(Enemies[Focus].P-Feet()).GetSafeNormal2D();
        if(!To.IsNearlyZero())CutDir=To;
    }
 }
 const bool GroundStep=MeshyWalk&&!Committed&&Finisher<=0&&Veil<=0&&GetCharacterMovement()->IsMovingOnGround();
 StartAge=GroundStep?FMath::Min(1.f,StartAge+Dt):1.f;
 const bool Reversing=StepHeading.Dot(MoveIntent)<-.55;
 if(GroundStep&&!WasAir&&HasMoveInput&&(Reversing||(GroundInputTime==0&&GetVelocity().Size2D()<90))){
    const double Side=GetActorRightVector().Dot(MoveIntent);
    LeadRight=FMath::Abs(Side)>.25?Side>0:!LeadRight;
    StartAge=0;
 }
 if(!GroundStep||!HasMoveInput||ChargePose()>0)PivotPhase=1;
 else if(Reversing&&GetActorForwardVector().Dot(MoveIntent)<-.74){
    PivotYaw=GetActorRotation().Yaw;
    PivotAngle=FMath::FindDeltaAngleDegrees(PivotYaw,float(MoveIntent.Rotation().Yaw));
    PivotPhase=0;
 }
 if(HasMoveInput)StepHeading=MoveIntent;
 FVector Facing=Committed?CutDir:MoveIntent;
 if(Finisher>0)Facing=(Feet()-StrikePoint).GetSafeNormal2D();
 else if(!Committed&&ChargePose()>0)Facing=FRotator(0,GetControlRotation().Yaw,0).Vector();
 float Turn=0;
 if(!Facing.IsNearlyZero()){
 Turn=FMath::FindDeltaAngleDegrees(float(GetActorRotation().Yaw),float(Facing.Rotation().Yaw));
 // Ease into the last few degrees, brake briefly when reversing.
 float Rate=Committed?1250.f:FMath::Clamp(12.f*FMath::Abs(Turn),130.f,GetCharacterMovement()->IsFalling()?365.f:810.f);
 if(GroundStep&&ChargePose()<=0)Rate*=FMath::SmoothStep(.09f,.23f,StartAge);
 if(PivotPhase<1&&FMath::Abs(FMath::FindDeltaAngleDegrees(PivotYaw+PivotAngle,float(Facing.Rotation().Yaw)))>35)PivotPhase=1;
 if(PivotPhase<1){
    PivotPhase=FMath::Min(1.f,PivotPhase+Dt/.43f);
    SetActorRotation(FRotator(0,PivotYaw+PivotAngle*FMath::Clamp((25*PivotPhase-1)/19,0.f,1.f),0));
 }else SetActorRotation(FRotator(0,GetActorRotation().Yaw+FMath::Clamp(Turn,-Rate*Dt,Rate*Dt),0));
 }
 Lean=FMath::FInterpTo(Lean,FMath::Clamp(Turn/65.f,-1.f,1.f),Dt,9);
 if(!Committed&&Finisher<=0){
 const float Pivot=FMath::SmoothStep(65.f,155.f,FMath::Abs(Turn));
 const float Push=FMath::Lerp(.55f,1.f,FMath::SmoothStep(0.f,.12f,StartAge));
 AddMovementInput(MoveIntent,FMath::SmoothStep(.4f,.8f,PivotPhase)*Push*(1.f-.69f*Pivot));
 return;
 }
 // Direction keys are locked during an attack. Movement comes only from the
 // strike's authored root-distance curve below.
 if(!Committed||Travel<=0||GetCharacterMovement()->IsFalling())return;
 float Progress=HunterCut::Distance(Combo-1,T);
 float Step=Travel*(Progress-StepProgress);
 StepProgress=Progress;
 if(Step<=0)return;
 FVector P=Feet();
 for(const auto& E:Enemies){
 if(E.HP<=0||FMath::Abs(E.P.Z-P.Z)>105)continue;
 FVector To=E.P-P;
 float Along=To.Dot(CutDir);
 float SideSq=To.SizeSquared2D()-Along*Along;
 if(Along>0&&SideSq<10000)Step=FMath::Min(Step,FMath::Max(0.f,Along-FMath::Sqrt(10000-SideSq)));
 }
 // Reject steps off ledges; sweep the capsule against solid scenery.
 FVector Q=P+CutDir*(Step+32);
 FHitResult Floor;
 if(GetWorld()->LineTraceSingleByChannel(Floor,Q+FVector(0,0,20),Q-FVector(0,0,38),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))&&Floor.ImpactNormal.Z>.75)
 AddActorWorldOffset(CutDir*Step,true);
}

void AHunter::Motion(float Dt){
 auto* Move=GetCharacterMovement();
 const float Speed=GetVelocity().Size2D();
 const bool Air=Move->IsFalling();
 const bool SustainedRun=GroundInputTime>=.32f && PreviousGroundSpeed>410.f;
 GroundInputTime=HasMoveInput&&!Air?GroundInputTime+Dt:0.f;
 if(Air || HasMoveInput || Arc>0)StopTime=0;
 else if(SustainedRun && MeshyStop)
    StopTime=MeshyStop->GetPlayLength()*.57f/1.35f;
 else StopTime=FMath::Max(0.f,StopTime-Dt);
 PreviousGroundSpeed=Speed;
 if(Air){
    if(!WasAir){
        AirStride=FMath::SmoothStep(50.f,450.f,Speed);
        LeadRight=GetMesh()->GetSocketLocation("foot_r").Z>=GetMesh()->GetSocketLocation("foot_l").Z;
        LandTime=0;
        AirPose=0;
    }
    const float Vertical=GetVelocity().Z;
    ImpactSpeed=FMath::Max(0.f,-Vertical);
    const float Lift=FMath::SmoothStep(0.f,1.f,1.f-FMath::Abs(Vertical)/610.f);
    AirPose=FMath::FInterpConstantTo(AirPose,Lift,Dt,6.f);
 }else if(WasAir){
    LandingDuration=FMath::Lerp(.12f,.32f,FMath::SmoothStep(160.f,680.f,ImpactSpeed));
    LandTime=ImpactSpeed>150?LandingDuration:0;
    AirPose=0;
 }else LandTime=FMath::Max(0.f,LandTime-Dt);
 WasAir=Air;
 const bool Walking=Move->MaxWalkSpeed<=320 || Speed<290;
 UAnimSequence* Base=Idle;
 bool Attacking=AttackClip&&Arc>0.f;
 if(Attacking) Base=AttackClip;
 if(Attacking) Base=AttackClip;
 else if(MeshyWalk&&(Air||(StartAge<.21f&&Speed<290)))Base=Idle;
 else if(Air)Base=GetVelocity().Z>0?Leap.Get():Fall.Get();
 else if(!MeshyWalk&&LandTime>0)Base=Land;
 else if(StopTime>0)Base=MeshyStop;
 else if(Speed>10){
    if(MeshyWalk && MeshyRun)Base=Walking?MeshyWalk.Get():MeshyRun.Get();
    else {
        const float MoveAngle=GetActorRotation().UnrotateVector(GetVelocity()).Rotation().Yaw;
        const int Direction=(FMath::RoundToInt(MoveAngle/45.f)+8)%8;
        Base=Walking?Walk.Get():Steps[Direction].Get();
    }
 }
 auto Play=[&](USkeletalMeshComponent* M,UAnimSequence* Clip){
 auto* Inst=M->GetSingleNodeInstance();

 if(!Clip)return;
 if(!Inst||Inst->GetCurrentAsset()!=Clip){
 const auto* Old=Inst?Inst->GetCurrentAsset():nullptr;
 float Phase=LeadRight?.42f:.92f;
 // Casual Walk contains three strides; Run contains one.
 if(Old&&Old==MeshyWalk.Get())Phase=FMath::Frac(3.f*Inst->GetCurrentTime()/MeshyWalk->GetPlayLength());
 if(Old&&Old==MeshyRun.Get())Phase=Inst->GetCurrentTime()/MeshyRun->GetPlayLength();
 M->PlayAnimation(Clip,Clip!=Leap.Get()&&Clip!=Land.Get()&&Clip!=MeshyStop.Get()&&Clip!=AttackClip.Get());
 Inst=M->GetSingleNodeInstance();
 if(Inst&&(Clip==MeshyWalk.Get()||Clip==MeshyRun.Get())){
    const float Strides=Clip==MeshyWalk.Get()?3.f:1.f;
    Inst->SetPosition(Phase*Clip->GetPlayLength()/Strides,false);
 }
 // Skip the deep lunge at the start of the sprint-stop clip.
 if(Inst&&Clip==MeshyStop.Get())Inst->SetPosition(Clip->GetPlayLength()*.43f,false);
 }
 if(!Inst)return;
 Inst->SetPlaying(true);
 float Rate=1.f;
 if(Clip==MeshyWalk.Get())Rate=Speed/90.f;
 if(Clip==MeshyRun.Get())Rate=Speed/450.f;
 if(Clip==MeshyStop.Get())Rate=1.35f;
 for(int StrikeIndex=0;StrikeIndex<3;StrikeIndex++)if(Clip==AttackClips[StrikeIndex].Get())Rate=1.65f;
 Inst->SetPlayRate(FMath::Clamp(Rate,.65f,2.1f));
 };
 Play(GetMesh(),Base);
 const int EchoStyle=Chain>=0?HunterCut::Style(Chain):0;
 UAnimSequence* EchoClip=EchoStyle>=1&&EchoStyle<=3?AttackClips[EchoStyle-1]:nullptr;
 UAnimSequence* PlayerClip=Attacking?AttackClip.Get():Idle.Get();
 Play(Twin,Chain>=0?EchoClip:PlayerClip);
}






