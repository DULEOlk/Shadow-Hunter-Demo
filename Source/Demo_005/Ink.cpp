#include "Hunt.h"
#include "Camera/CameraComponent.h"

float AHunter::ChargePose()const{
 return DownL&&!UsedL&&L>=.25f?FMath::Clamp((L-.25f)/FMath::Max(.01f,Charge-.25f),0.f,1.f):0;
}

void AHunter::UpdateStyle(float Dt){
 float Wind=ChargePose();
 if(Wind>0)LastCut=-10;
 Zoom=Wind>0?Wind:FMath::Max(0.f,Zoom-Dt/.18f);
 Lens->SetFieldOfView(88-20*FMath::SmoothStep(0.f,1.f,Zoom));
 for(float* T:{&RecallFX,&SwapFX,&Rise,&Finisher})*T=FMath::Max(0.f,*T-Dt);
 FVector P=Feet(),Up=FVector::UpVector;
 if(WasAir){
 FHitResult Floor;
 if(GetWorld()->LineTraceSingleByChannel(Floor,P+Up*12,P-Up*1000,ECC_Visibility,FCollisionQueryParams(NAME_None,false,this)))P=Floor.ImpactPoint;
 }
 auto Radial=[](float T){return FVector(FMath::Cos(T),FMath::Sin(T),0);};
 for(auto* Drop:InkDrops)Drop->SetVisibility(false);
 auto Blob=[&](int I,FVector Pos,FVector Size,FVector Axis=FVector(1,0,0)){
 auto* M=InkDrops[I];M->SetVisibility(true);
 M->SetWorldLocationAndRotation(Pos,Axis.Rotation());M->SetWorldScale3D(Size*.02);
 };
 auto Strand=[&](int I,FVector A,FVector B,float Width){
 Blob(I,(A+B)*.5,{(A-B).Size()*.59+Width,Width,Width},B-A);
 };
 float Sink=Veil>0?FMath::Clamp(FMath::Min(Duration-Veil,Veil)/.2f,0.f,1.f):0;
 float Shift=SwapFX/.15f;
 float Fade=FMath::Max(Sink,Shift);
 GetMesh()->SetRelativeLocation(FVector(0,0,-88-195*Fade));
 GetMesh()->SetVisibility(Fade<.995,true);
 float Turn=Finisher>0?FMath::SmoothStep(0.f,.14f,Finisher):0;
 GetMesh()->SetRelativeRotation(FRotator(0,-90+180*Turn,0));
 float Mass=State==Home?1:.46;
 float Radius=Mass*49+Fade*35;
 Blob(0,P+Up*1.3,{Radius,Radius*.94,2.6});
 for(int i=0;i<12;i++){
 float T=i*PI/6+.18*Clock;
 float D=Radius*(.72+.12*FMath::Sin(Clock*3+i*2));
 Blob(i+1,P+Up*.85+Radial(T)*D,{Radius*.51,Radius*.29,.72},Radial(T+1.35));
 }
 const double SocketScale=FMath::Max(0.001,GetMesh()->GetSocketTransform("hand_r").GetScale3D().GetAbsMax());
 for(int i=0;i<Parasite.Num();i++){
 float T=i*2.4+Clock*2;
 float K=(i%6)/5.f;
 auto* M=Parasite[i];
 if(true){
    M->SetVisibility(false);
    continue;
 }
 // Small purple right-hand glow and restrained black vapor.
 const FVector RightHand=GetMesh()->GetSocketLocation(TEXT("hand_r"));
 Blob(42,RightHand+Up*2,{7,7,7});
 Blob(43,RightHand+FVector(0,0,-5),{4,4,5});
 // Sickle trail during the active attack window.
 if(Arc>0&&AttackClip){
    const FVector Tip=GetMesh()->GetComponentTransform().TransformPosition(
       static_cast<UHuntMesh*>(GetMesh())->LocalBladeTip);
    const FVector Back=Tip-GetActorForwardVector()*75+GetActorRightVector()*22;
    Strand(21,Back,Tip,5.5f);
    Strand(22,Back-GetActorRightVector()*18,Tip-GetActorRightVector()*8,3.f);
 }
 M->SetVisibility(true);
 M->SetRelativeLocation(FVector(K*(13+Wind*9+Mass*7)-4,3*FMath::Cos(T),3*FMath::Sin(T))/SocketScale);
 float Size=(i==11?.032:.076+.013*FMath::Sin(Clock*4+i))*(.65+.35*Mass);
 M->SetRelativeScale3D(FVector(Size*1.85,Size,Size)/SocketScale);
 }
 bool Returning=RecallFX>0;
 bool Execution=Finisher>0;
 bool Show=State!=Home||Execution;
 FVector End=Execution?StrikePoint-GetActorForwardVector()*115:Returning?ReturnFrom:Shadow;
 Ghost->SetActorHiddenInGame(!Show);Ghost->SetActorLocation(End);
 Twin->SetWorldLocation(End);
 float H=Execution?FMath::Min(1.f,Finisher/.25f):FMath::SmoothStep(0.f,.15f,Chain)*(1-FMath::SmoothStep(HunterCut::End-.32f,HunterCut::End,Chain));
 H=FMath::Clamp(H*(1-Shift),.001f,1.f);
 Twin->SetRelativeScale3D({1.1,1.1,H*1.13});
 Twin->SetVisibility(H>.01&&State!=Flying,true);
 if(Show){
 Blob(13,End+Up*2,{54,49,2.5});
 for(int i=0;i<6;i++)Blob(14+i,End+Radial(i*PI/3+Clock)*41+Up*2,{19,16,2.1});
 }
 if(State==Flying||Returning){
 FVector A=Returning?ReturnFrom:OriginFX,B=Returning?P:Goal;
 float U=Returning?FMath::Clamp(1-RecallFX/.32f,0.f,1.f):1-FVector::Dist(Shadow,B)/FMath::Max(1.,FVector::Dist(A,B));
 auto Path=[&](float T){
 float XY=T,Z=T;
 if(B.Z>A.Z+60){XY=FMath::Min(1.f,T*1.35f);Z=FMath::SmoothStep(.5f,.78f,T);}
 if(A.Z>B.Z+60){XY=FMath::Max(0.f,1.35f*T-.35f);Z=FMath::SmoothStep(.22f,.5f,T);}
 FVector Q=FMath::Lerp(A,B,XY);Q.Z=FMath::Lerp(A.Z,B.Z,Z)+4;
 return Q;
 };
 FVector Lead=Path(U);
 Blob(20,Lead,{48,30,10},B-A);
 for(int i=0;i<21;i++){
 float V=i/21.f;
 float Frac=U*V;
 if(U>.55f)Frac=U*(V<.5?V*.36f:1-(1-V)*.36f);
 FVector Q=Path(Frac),NextPoint=Path(Frac+U*(U>.55?.36:1)/21);
 float W=(7+13*FMath::Square(2*V-1))*(U>.55?1-U:1);
 Strand(21+i,Q,NextPoint,FMath::Max(W,1.f));
 }
 for(int i=0;i<9;i++)Blob(42+i,Lead+Radial(i*2.1)*(37+i*3)+Up*(8+12*FMath::Sin(i+Clock*18)),{4,4,5});
 }
 if(State==Bound){
 for(int i=0;i<32;i++){
 auto Helix=[&](int N){return End+Radial(N*.53+Clock*3)*45+Up*(N*4.8+3);};
 Strand(20+i,Helix(i),Helix(i+1),4.4);
 }
 }
 if(Execution||SwapFX>0){
 FVector Center=Execution?StrikePoint:P;
 for(int i=0;i<6;i++){
 float T=Clock*12+i*PI/3;
 Strand(54+i,Center+Radial(T)*90+Up*15,Center+Radial(T+2.8)*70+Up*165,1.7);
 }
 }
}
