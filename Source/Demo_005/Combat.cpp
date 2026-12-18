#include "Hunt.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "InputKeyEventArgs.h"
#include "UnrealClient.h"
#include "Components/CapsuleComponent.h"
#include "Camera/CameraComponent.h"
namespace {
float Dist(FVector A,FVector B){return FVector::Dist(A,B);}
}
FVector AHunter::Feet()const{
 return GetActorLocation()-FVector(0,0,GetCapsuleComponent()->GetScaledCapsuleHalfHeight()+2);
}
void AHunter::Notify(FString Text){Note=Text;Toast=1;}
void AHunter::ResetFight(){
 SetActorLocationAndRotation({0,0,90},FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
 if(Controller)Controller->SetControlRotation(FRotator(-8,0,0));
 GetCharacterMovement()->StopMovementImmediately();
 for(auto& T:Enemies){
 auto Old=T;T=FTarget();T.P=T.Home=Old.Home;T.Model=Old.Model;
 T.Model->SetActorLocation(T.P);T.Model->SetActorHiddenInGame(false);
 }
 HP=100;CD=Veil=Bind=L=R=Next=Arc=Toast=0;
 GroundInputTime=StopTime=PreviousGroundSpeed=0;HasMoveInput=false;
 StepHeading=FVector::ZeroVector;
 PivotPhase=1.f;StartAge=1.f;
 LeadRight=true;
 AirStride=AirPose=ImpactSpeed=LandingDuration=0;
 EchoFocus=Focus=-1;MoveIntent=FVector::ZeroVector;QueueTime=Travel=StepProgress=Lean=0;
 CommandTime=0;Pulling=false;
 StopJumping();Chain=-1;Hits=0;BodyPending=WasAir=false;LandTime=0;
 Combo=0;LastCut=-10;Zoom=RecallFX=SwapFX=Rise=Finisher=0;EchoCut=false;
 Lens->SetFieldOfView(88);
 GetMesh()->SetRelativeLocation(FVector(0,0,-88));
 GetMesh()->SetRelativeScale3D(FVector(1.f));
 GetMesh()->SetRelativeRotation(FRotator(0,-90,0));
 for(auto* Drop:InkDrops)Drop->SetVisibility(false);
 Lock=Victim=Follow=-1;DownL=DownR=UsedL=UsedR=false;
 Safe=Shadow=FVector::ZeroVector;State=Home;
 Ghost->SetActorHiddenInGame(true);GetMesh()->SetVisibility(true,true);
 GetMesh()->PlayAnimation(Idle,true);Twin->PlayAnimation(Idle,true);
}
bool AHunter::Clear(FVector A,FVector B)const{
 return !GetWorld()->LineTraceTestByChannel(A+FVector(0,0,85),B+FVector(0,0,85),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this));
}
bool AHunter::Landing(FVector P,FVector& Result)const{
 for(int i=-1;i<8;i++){
 FVector Q=P+(i<0?FVector::ZeroVector:FRotator(0,i*45,0).Vector()*105);
 if(Q.X<-2100||Q.X>2900||FMath::Abs(Q.Y)>2100||!Clear(P,Q))continue;
 FHitResult Floor;
 if(!GetWorld()->LineTraceSingleByChannel(Floor,Q+FVector(0,0,12),Q-FVector(0,0,18),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this))||Floor.ImpactNormal.Z<.75)continue;
 Q=Floor.ImpactPoint;
 if(GetWorld()->OverlapBlockingTestByChannel(Q+FVector(0,0,92),FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(43,89),FCollisionQueryParams(NAME_None,false,this)))continue;
 if(Enemies.ContainsByPredicate([&](const FTarget& T){return T.HP>0&&Dist(Q,T.P)<80;}))continue;
 Result=Q;return true;
 }
 return false;
}
bool AHunter::FindAnchor(FVector Eye,FVector Direction,FVector& Point,bool& Wall)const{
 const FVector Origin=Feet(),Up=FVector::UpVector;
 FCollisionQueryParams Params(NAME_None,false,this);
 auto Trace=[&](FHitResult& Hit,FVector A,FVector B){
 return GetWorld()->LineTraceSingleByChannel(Hit,A,B,ECC_Visibility,Params);
 };
 FHitResult Surface;
 bool Found=Trace(Surface,Eye,Eye+Direction*(Range+2000));
 FVector Target=Found?Surface.ImpactPoint:Eye+Direction*(Range+2000);
 FVector Ray=(Target-Origin).GetSafeNormal2D();
 double Reach=FMath::Min<double>(Range,FVector::Dist2D(Target,Origin));
 Wall=Found&&Surface.ImpactNormal.Z<.5&&FVector::Dist2D(Target,Origin)<=Range;
 // A wall hit selects the nearest walkable ledge above it, inset from the edge.
 if(Wall){
 FVector Center=Surface.GetComponent()->Bounds.Origin;
 FVector Inset=Target+(Center-Target).GetSafeNormal2D()*78;
 FVector Top;
 if(Landing(Inset+Up*(Surface.GetComponent()->Bounds.BoxExtent.Z+Center.Z-Inset.Z),Top)
 &&FVector::Dist2D(Top,Origin)<=Range&&FMath::Abs(Top.Z-Origin.Z)<=HeightLimit
 &&FVector::Dist2D(Top,Target)<150){
 Point=Top;return true;
 }
 Reach-=55;
 }
 // Walk back from the range cap until the whole capsule fits.
 FHitResult Block;
 FVector Start=Origin+Up*75;
 if(Trace(Block,Start,Start+Ray*Reach))Reach=Block.Distance-55;
 for(double Rng=Reach;Rng>=100;Rng-=40){
 FVector Base=Origin+Ray*Rng;
 FHitResult Floor;
 if(!Trace(Floor,Base+Up*(HeightLimit+5),Base-Up*(HeightLimit+5)))continue;
 FVector Q=Floor.ImpactPoint;
 if(FMath::Abs(Q.Z-Origin.Z)>HeightLimit||Floor.ImpactNormal.Z<.75)continue;
 if(GetWorld()->OverlapBlockingTestByChannel(Q+Up*92,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(43,89),Params))continue;
 Point=Q;return true;
 }
 return false;
}
void AHunter::AimAt(){
 FVector Eye;FRotator View;Controller->GetPlayerViewPoint(Eye,View);
 FVector D=View.Vector(),P=Feet();
 float Max=DownL&&L>=.25?1200:Range;
 bool Wall=false;
 Valid=FindAnchor(Eye,D,Aim,Wall);
 if(Wall){Lock=-1;return;}
 int Best=-1;float Score=-1;
 for(int i=0;i<Enemies.Num();i++){
 auto& T=Enemies[i]; if(T.HP<=0||Dist(P,T.P)>Max||FMath::Abs(T.P.Z-P.Z)>HeightLimit||!Clear(P,T.P))continue;
 FVector V=T.P+FVector(0,0,95)-Eye;
 float Cos=D.Dot(V.GetSafeNormal());
 if(Cos<FMath::Cos(FMath::DegreesToRadians(Angle+(Lock==i?2:0))))continue;
 float S=Cos+(Lock==i?.0004f:0);
 if(S>Score){Score=S;Best=i;}
 }
 Lock=Best;
 if(Lock>=0){Aim=Enemies[Lock].P;Valid=true;}
}
void AHunter::Recall(){
 Chain=-1;
 if(Victim>=0)Enemies[Victim].Immune=4;
 State=Home;Follow=Victim=-1;Bind=0;Shadow=Feet();
}
void AHunter::Deploy(){
 if(!Valid||State==Bound||State==Flying){Notify(TEXT("NO ANCHOR"));return;}
 if(State==Home){
 Shadow=Feet();FHitResult Floor;
 if(GetCharacterMovement()->IsFalling()&&GetWorld()->LineTraceSingleByChannel(Floor,Shadow+FVector(0,0,12),Shadow-FVector(0,0,1000),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)))Shadow=Floor.ImpactPoint;
 }
 OriginFX=Shadow;RecallFX=Finisher=0;EchoCut=false;
 Chain=-1;
 Follow=Lock;State=Flying;Goal=Anchor=Aim;
 CommandTime=.4;Pulling=false;
}
void AHunter::Cast(){
 if(Lock<0||State==Bound||State==Flying||Enemies[Lock].Immune>0||Dist(GetActorLocation(),Aim)>1200){Notify(TEXT("NEED VALID TARGET"));return;}
 Victim=Lock;Shadow=Enemies[Lock].P;State=Bound;Bind=RootTime;Follow=-1;
 LastCut=-10;RecallFX=Finisher=0;
 Chain=-1;
 CommandTime=.4;Pulling=false;
 Notify(TEXT("BOUND"));
}
void AHunter::Hurt(int Id,int Amount,bool Mark){
 auto& T=Enemies[Id];T.HP-=Amount;T.Flash=.55;T.Damage=Amount;
 if(Mark){T.Marks=FMath::Min(3,T.Marks+1);T.MarksLeft=Life;}
 if(T.HP<=0){T.Respawn=3;T.Marks=0;T.Model->SetActorHiddenInGame(true);if(Victim==Id)Recall();}
}
void AHunter::Attack(){
 if(Next>0){if(Next<.16f)QueueTime=.18f;return;}
 Combo=Clock-LastCut>1.35f?1:Combo%3+1;
 LastCut=Clock;Next=CutLength=HunterCut::Duration[Combo-1];
 Notify(FString::Printf(TEXT("ATTACK %d/3"),Combo));
 AttackClip=AttackClips[Combo-1];
 if(AttackClip){ CutLength=Arc=AttackClip->GetPlayLength()/1.65f; } else { Arc=CutLength; } BodyPending=true;
 StartStride();
 
 if(State==Out&&Chain<0){
    Chain=0;Hits=0;EchoFocus=Follow;Follow=-1;
    FVector Spot;
    if(Landing(Shadow,Spot))Shadow=Spot;
 }
}
void AHunter::DriveEcho(int Index,float Begin,float End){
 if(Begin<=0||!CanTrack(EchoFocus,Shadow)){
    if(!CanTrack(EchoFocus,Shadow)){
        EchoFocus=-1;
        float Best=AssistRange;
        for(int i=0;i<Enemies.Num();++i){
            const float Gap=Dist(Shadow,Enemies[i].P);
            if(Gap<=Best&&CanTrack(i,Shadow)){EchoFocus=i;Best=Gap;}
        }
    }
    EchoTravel=EchoFocus<0?0:FMath::Clamp(Dist(Shadow,Enemies[EchoFocus].P)-120.f,0.f,Stride*(Index==2?1.2f:1.06f));
 }
 if(EchoFocus<0)return;
 const FVector Delta=Enemies[EchoFocus].P-Shadow;
 const FVector Dir=Delta.GetSafeNormal2D();
 if(Dir.IsNearlyZero())return;
 Ghost->SetActorRotation(Dir.Rotation());
 const float Progress=HunterCut::Distance(Index,End)-HunterCut::Distance(Index,Begin);
 const float Step=FMath::Min(EchoTravel*Progress,float(Delta.Size2D())-100.f);
 if(Step<=0)return;
 const FVector GoalPoint=Shadow+Dir*Step;
 FVector Spot;
 if(Clear(Shadow,GoalPoint)&&Landing(GoalPoint,Spot)&&FVector::Dist2D(Spot,GoalPoint)<1)Shadow=Spot;
}
void AHunter::AdvanceStrikes(float Dt){
 bool Strike=BodyPending&&CutLength-Arc>=HunterCut::Contact[Combo-1];
 if(Strike)BodyPending=false;
 if(State!=Out)Chain=-1;
 if(Chain>=0){
    // Split long frames at contacts so a later step cannot change an earlier hit.
    const float Until=Chain+Dt;
    for(int i=0;i<3;++i){
        const float Start=HunterCut::Start[i],Length=HunterCut::Duration[i];
        if(Until<=Start||Chain>=Start+Length)continue;
        float Begin=FMath::Max(0.f,(Chain-Start)/Length);
        const float End=FMath::Min(1.f,(Until-Start)/Length);
        if(Hits==i&&Until>=Start+HunterCut::Contact[i]){
            const float Hit=HunterCut::Contact[i]/Length;
            DriveEcho(i,Begin,Hit);
            ++Hits;Impact(Strike,true);Strike=false;
            Begin=Hit;
        }
        if(End>Begin)DriveEcho(i,Begin,End);
    }
    Chain=Until>=HunterCut::End?-1.f:Until;
 }
 if(Strike)Impact(true,false);
}
void AHunter::Impact(bool BodyHit,bool ShadowHit){
 bool A=false,B=false;
 for(int i=0;i<Enemies.Num();i++){
 auto& T=Enemies[i];if(T.HP<=0)continue;
 FVector P=Feet();
 if(BodyHit&&Dist(P,T.P)<=250&&CutDir.Dot((T.P-P).GetSafeNormal2D())>=.5&&Clear(P,T.P)){A=true;Hurt(i,20,false);}
 if(ShadowHit&&State==Out&&T.HP>0&&Dist(Shadow,T.P)<=250&&Clear(Shadow,T.P)&&
 (Dist(Shadow,T.P)<45||Ghost->GetActorForwardVector().Dot((T.P-Shadow).GetSafeNormal())>=.5)){B=true;Hurt(i,12,true);}
 }
 if(CD>0&&(A||B)){
 const float BodyRefund=Cooldown*.25f;
 const float EchoRefund=Cooldown*.125f;
 float Refund=(A?BodyRefund:0)+(B?EchoRefund:0);
 CD=FMath::Max(0.f,CD-Refund);
 Notify(FString::Printf(TEXT("E   -%.1fs"),Refund));
 }
}
void AHunter::Use(){
 if(CD>0||State==Flying)return;
 FVector P=Feet(),Dest;
 if(State==Home){Veil=Duration;Safe=P;Notify(TEXT("VEIL"));RecallFX=Finisher=Arc=CommandTime=0;}
 else if(State==Out){
 if(!Landing(Shadow,Dest)){Notify(TEXT("BLOCKED"));return;}
 SwapFX=.15f;CommandTime=.4;Pulling=false;Arc=0;
 FHitResult Ground;
 if(GetWorld()->LineTraceSingleByChannel(Ground,P+FVector(0,0,12),P-FVector(0,0,1000),ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)))P=Ground.ImpactPoint;
 GetCharacterMovement()->StopMovementImmediately();
 SetActorLocation(Dest+FVector(0,0,90));Shadow=P;Follow=-1;Notify(TEXT("SWAP"));
 }else{
 int Id=Victim;auto& T=Enemies[Id];
 FVector Dir=(T.P-P).GetSafeNormal2D();
 if(!Landing(T.P+Dir*150,Dest)||!Clear(T.P,Dest)){Notify(TEXT("BLOCKED"));return;}
 SetActorLocation(Dest+FVector(0,0,90));
 int Damage=100+T.Marks*15+(T.Marks==3?5:0);
 T.Marks=0;Recall();Hurt(Id,Damage,false);
 StrikePoint=T.P;Finisher=.75f;Combo=3;AttackClip=AttackClips[2];
 Arc=CutLength=AttackClip?AttackClip->GetPlayLength()/1.65f:.75f;Next=Arc;EchoCut=true;
 Ghost->SetActorRotation(Dir.Rotation());
 Notify(FString::Printf(TEXT("EXECUTE   %d"),Damage));
 }
 CD=Cooldown;LastCut=-10;Chain=-1;BodyPending=false;QueueTime=0;
}
void AHunter::UpdateEnemies(float Dt){
 for(int i=0;i<Enemies.Num();i++){
 auto& T=Enemies[i];
 if(T.HP<=0){
 T.Respawn-=Dt;
 if(T.Respawn<=0){auto Old=T;T=FTarget();T.Model=Old.Model;T.P=T.Home=Old.Home;T.Model->SetActorHiddenInGame(false);T.Model->SetActorLocation(T.P);}
 continue;
 }
 T.Flash-=Dt;T.Immune-=Dt;T.MarksLeft-=Dt;if(T.MarksLeft<=0)T.Marks=0;
 T.Model->SetActorScale3D(FVector(1,1,T.Flash>.42?.87:1));
 FVector P=Feet();float D=Dist(P,T.P);
 if(i==2){
 T.Aggro|=D<900||T.HP<500;
 if(T.Warn>0){
 T.Warn-=Dt;
 if(T.Warn<=0&&Veil<=0&&Dist(P,T.Strike)<300&&Clear(P,T.P)){HP-=30;Notify(TEXT("HIT   -30"));if(HP<=0){ResetFight();return;}}
 }else if(T.Aggro){
 T.Recovery-=Dt;
 if(D<230&&T.Recovery<=0){T.Warn=1.2;T.Recovery=2.8;T.Strike=T.P;}
 else if(Victim!=i&&D>145&&Clear(P,T.P))T.P+=(P-T.P).GetSafeNormal2D()*235*Dt;
 }
 T.Model->SetActorLocation(T.P);
 }
 if(Veil<=0&&D<78)SetActorLocation(T.P+(P-T.P).GetSafeNormal2D()*80+FVector(0,0,90),true);
 }
}
void AHunter::Tick(float Dt){
 Super::Tick(Dt);
 auto* PC=::Cast<APlayerController>(Controller);
 if(!PC||!Ghost)return;
 Clock+=Dt;
 CommandTime-=Dt;
 static const bool Replay=FParse::Param(FCommandLine::Get(),TEXT("HuntReplay"));
 if(Replay){
 auto Press=[&](FKey K,float At,float Length=.1f){
 for(int j=0;j<2;j++){
 float When=At+j*Length;
 if(Clock>=When&&Clock-Dt<When)
 PC->InputKey(FInputKeyEventArgs(nullptr,FInputDeviceId::CreateFromInternalId(0),K,j?IE_Released:IE_Pressed,j?0.f:1.f,false,FPlatformTime::Cycles64()));
 }
 };
 if(FParse::Param(FCommandLine::Get(),TEXT("StepPreview"))){
    Press(EKeys::D,1,.14);
    Press(EKeys::R,1.8);
    Press(EKeys::A,2,.14);
    Press(EKeys::R,2.8);
    Press(EKeys::SpaceBar,3);
    Press(EKeys::D,4.3,1.85);
    Press(EKeys::SpaceBar,4.9);
    Press(EKeys::R,6.6);
    Press(EKeys::D,7,.48);
    Press(EKeys::A,7.48,.55);
    for(float At:{1.1f,1.25f,2.1f,2.25f,3.12f,3.4f,3.7f,3.94f,5.03f,5.3f,5.6f,5.84f,7.6f,7.85f}){
        if(Clock>=At&&Clock-Dt<At)
            FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Step_%03d.png"),FMath::RoundToInt(At*100)),false,false);
    }
    if(Clock>8.5f)FPlatformMisc::RequestExit(false);
 }else{
 Press(EKeys::LeftMouseButton,2,1);Press(EKeys::E,3.65);
 Press(EKeys::R,5.4);
 Press(EKeys::RightMouseButton,6.5);
 Press(EKeys::LeftMouseButton,7.6);Press(EKeys::SpaceBar,7.95);
 Press(EKeys::LeftMouseButton,10.3,1);Press(EKeys::E,12);
 Press(EKeys::R,14);Press(EKeys::RightMouseButton,15);Press(EKeys::E,16);
 Press(EKeys::RightMouseButton,17,.5);Press(EKeys::LeftMouseButton,18);
 Press(EKeys::R,26);Press(EKeys::W,26.3,.61);
 for(float At:{27.15f,27.91f,28.73f})Press(EKeys::LeftMouseButton,At);
 Press(EKeys::D,28.08,.28);
 Press(EKeys::D,29.88,.16);Press(EKeys::S,30.05,.48);Press(EKeys::A,30.6,.85);
 Press(EKeys::LeftShift,31.5,1.2);Press(EKeys::W,31.5,1.2);
 Press(EKeys::R,19);Press(EKeys::W,19.7,1.8);Press(EKeys::E,23.85);
 if(FMath::FloorToInt(Clock)!=FMath::FloorToInt(Clock-Dt))
 UE_LOG(LogTemp,Display,TEXT("REPLAY %.1f state %d lock %d target %.0f marks %d cd %.1f hp %.0f x %.0f"),Clock,int(State),Lock,Enemies[0].HP,Enemies[0].Marks,CD,HP,GetActorLocation().X);
 if(FParse::Param(FCommandLine::Get(),TEXT("HuntRecord")))
 FScreenshotRequest::RequestScreenshot(true);
 if(FParse::Param(FCommandLine::Get(),TEXT("HunterPreview"))){
 for(float At:{1.5f,2.7f,7.92f,8.27f,20.4f,20.6f,21.7f,27.4f,27.5f,27.6f,28.2f,28.3f,28.4f,29.1f,29.3f,29.5f,30.f,30.14f,31.02f,31.9f,32.1f,32.4f})
 if(Clock>=At&&Clock-Dt<At)
 FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/FString::Printf(TEXT("Hunter_%03d.png"),FMath::RoundToInt(At*10)),false,false);
 if(Clock>33)FPlatformMisc::RequestExit(false);
 }
 }
 }
 if(PC->WasInputKeyJustPressed(EKeys::R)){ResetFight();return;}
 if(PC->WasInputKeyJustPressed(EKeys::SpaceBar)&&Veil<=0)Jump();
 if(PC->WasInputKeyJustReleased(EKeys::SpaceBar))StopJumping();
 auto Key=[PC](FKey K){return PC->IsInputKeyDown(K)?1.f:0.f;};
 FRotator V=PC->GetControlRotation();
 float DX,DY;PC->GetInputMouseDelta(DX,DY);
 DX*=1-.2f*Zoom;DY*=1-.2f*Zoom;
 V.Yaw+=DX*1.6f;
 V.Pitch=FMath::Clamp(FRotator::NormalizeAxis(V.Pitch)+DY*1.6f,-65.f,38.f);
 PC->SetControlRotation(V);
 float X=Key(EKeys::W)-Key(EKeys::S),Y=Key(EKeys::D)-Key(EKeys::A);
 GetCharacterMovement()->MaxWalkSpeed=Veil>0?840:ChargePose()>0?250:Key(EKeys::LeftShift)?185:560;
 MoveIntent=FRotator(0,V.Yaw,0).RotateVector(FVector(X,Y,0)).GetSafeNormal2D();
 HasMoveInput=!MoveIntent.IsNearlyZero();
 auto* Movement=GetCharacterMovement();
 Movement->MaxAcceleration=GroundInputTime<.15f?1550.f:2650.f;
 Movement->BrakingDecelerationWalking=2100.f;
 Movement->GroundFriction=HasMoveInput?6.f:4.5f;
 CD=FMath::Max(0.f,CD-Dt);Next-=Dt;Arc-=Dt;Toast-=Dt;
 if(QueueTime>0&&Next<=0){QueueTime=0;Attack();}
 QueueTime-=Dt;
 Drive(Dt);
 FVector P=Feet();
 if(Veil>0){
 Veil-=Dt;FVector Q;
 if(Landing(P,Q))Safe=Q;
 if(Veil<=0)SetActorLocation(Safe+FVector(0,0,90));
 }
 UpdateEnemies(Dt);
 if(State==Flying){
 Shadow=FMath::VInterpConstantTo(Shadow,Goal,Dt,2500);
 if(Dist(Shadow,Goal)<1){State=Out;Rise=.22f;}
 }
 if(State==Out&&Chain<0&&Follow>=0){
 auto& T=Enemies[Follow];
 if(T.HP<=0||Dist(T.P,Anchor)>300||!Clear(Shadow,T.P))Follow=-1;
 else Shadow=T.P;
 }
 if(State==Bound&&(Bind-=Dt)<=0){Enemies[Victim].Immune=4;Victim=-1;State=Out;}
 if(State!=Home&&Dist(P,Shadow)>2000)Recall();
 AimAt();
 AdvanceStrikes(Dt);
 if(Veil>0&&PC->WasInputKeyJustPressed(EKeys::LeftMouseButton)){
    int Target=-1; float Best=420.f;
    for(int i=0;i<Enemies.Num();++i){
       if(Enemies[i].HP<=0)continue;
       const float Gap=Dist(Feet(),Enemies[i].P);
       if(Gap<Best){Best=Gap;Target=i;}
    }
    if(Target>=0){
       const FVector Dir=(Enemies[Target].P-Feet()).GetSafeNormal2D();
       SetActorLocation(Enemies[Target].P-Dir*125+FVector(0,0,90));
       CutDir=Dir;Veil=0;State=Home;Combo=1;LastCut=Clock;
       AttackClip=AttackClips[0];Arc=CutLength=AttackClip?AttackClip->GetPlayLength()/1.65f:.75f;
       Next=Arc;BodyPending=true;Notify(TEXT("SHADOW LEAP"));
    }
 }
 if(Veil<=0){
 auto Held=[&](FKey K,bool& Down,float& Time,bool& Used,float Limit,auto Long,auto Short){
 if(PC->WasInputKeyJustPressed(K)){Down=true;Time=0;Used=false;}
 if(!Down)return;
 Time+=Dt;
 if(!Used&&Time>=Limit){Used=true;Long();}
 if(!PC->IsInputKeyDown(K)){Down=false;if(!Used&&Time<.25)Short();}
 };
 Held(EKeys::RightMouseButton,DownR,R,UsedR,.25f,[&]{
 if(State!=Home){ReturnFrom=Shadow;RecallFX=.4f;}
 Recall();DownL=false;Pulling=true;CommandTime=.4;
 },[&]{Deploy();});
 Held(EKeys::LeftMouseButton,DownL,L,UsedL,Charge,[&]{Cast();},[&]{
    Attack();
 });
 if(PC->WasInputKeyJustPressed(EKeys::E)){DownL=false;Use();}
 }
 Marker->SetActorHiddenInGame(!Valid||Veil>0||State==Bound);
 Marker->SetActorLocation(Aim);
 UpdateStyle(Dt);
  Motion(Dt);
}










