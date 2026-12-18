#include "Hunt.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
void AHuntHUD::DrawHUD(){
 auto* H=Cast<AHunter>(GetOwningPawn());if(!H||!Canvas)return;
 float W=Canvas->SizeX,B=Canvas->SizeY,S=FMath::Clamp(W/1400.f,.75f,1.6f);
 FLinearColor White(.93,.94,1),Ink(.008,.012,.03,.88),Lilac(.67,.46,1),Mint(.26,1,.84),Fire(1,.28,.13);
 auto Text=[&](FString Str,float X,float Y,float Size,FLinearColor C,bool Center=false){
 auto* Font=GEngine->GetMediumFont();float A,D;GetTextSize(Str,A,D,Font,S*Size);
 DrawText(Str,C,X-(Center?A/2:0),Y,Font,S*Size);
 };
 auto Bar=[&](float X,float Y,float A,float D,float Value,FLinearColor C){
 DrawRect(Ink,X,Y,A,D);DrawRect(C,X,Y,A*FMath::Clamp(Value,0.f,1.f),D);
 };
 auto Ring=[&](FVector P,float Radius,FLinearColor C,float Start=0,float End=360){
 FVector Prev=FVector::ZeroVector;
 for(int i=0;i<=40;i++){
 FVector Q=Project(P+FRotator(0,Start+(End-Start)*i/40,0).Vector()*Radius+FVector(0,0,6));
 if(i&&Prev.Z>0&&Q.Z>0)DrawLine(Prev.X,Prev.Y,Q.X,Q.Y,C,2*S);
 Prev=Q;
 }
 };
 for(int i=0;i<H->Enemies.Num();i++){
 auto& T=H->Enemies[i];if(T.HP<=0)continue;
 if(T.Warn>0){Ring(T.Strike,300,Fire);Ring(T.Strike,300*(1-T.Warn/1.2),Fire);}
 if(i==H->Lock)Ring(T.P,64,Mint);
 FVector Q=Project(T.P+FVector(0,0,218));if(Q.Z<=0)continue;
 Bar(Q.X-40*S,Q.Y,80*S,5*S,T.HP/500,i==2?Fire:White);
 for(int j=0;j<T.Marks;j++)DrawRect(Lilac,Q.X+(j-1)*15*S-5*S,Q.Y-14*S,10*S,9*S);
 if(T.Flash>0)Text(FString::FromInt(T.Damage),Q.X,Q.Y-(65-T.Flash*60)*S,1.55,White,true);
 if(H->Victim==i)Text(FString::Printf(TEXT("BOUND  %.1f"),H->Bind),Q.X,Q.Y+8*S,1,Mint,true);
 }
 if(H->State!=AHunter::Home){
 Ring(H->Shadow,78,Lilac);
 FVector Q=Project(H->Shadow+FVector(0,0,255));
 if(Q.Z>0)Text(TEXT("ECHO"),Q.X,Q.Y,1,Lilac,true);
 }
 float X=W/2,Y=B/2;
 auto C=H->Lock>=0?Mint:H->Valid?Lilac:White;
 for(int i:{-1,1}){DrawLine(X+i*6,Y,X+i*13,Y,C,2);DrawLine(X,Y+i*6,X,Y+i*13,C,2);}
 if(H->DownL&&!H->UsedL)Bar(X-50,Y+25,100,6,H->L/H->Charge,Mint);
 if(H->Toast>0)Text(H->Note,X,Y+55*S,1.25,White,true);
 DrawRect(Ink,24*S,24*S,348*S,90*S);
 Text(TEXT("SHADOW    /    TRAINING     01"),40*S,35*S,1.15,Lilac);
 Text(TEXT("LMB   Slash + Echo x3  /  Hold: bind"),40*S,64*S,1,White);
 Text(TEXT("RMB   Deploy   /   Hold to recall"),40*S,86*S,1,White);
 Text(TEXT("WASD   /   SPACE Jump   /   R Reset"),W-312*S,34*S,1,White);
 X=W-202*S;
 DrawRect(Ink,X-178*S,B-108*S,356*S,86*S);
 FString Mode=H->State==AHunter::Home?TEXT("VEIL"):H->State==AHunter::Out?TEXT("SWAP"):H->State==AHunter::Bound?TEXT("EXECUTE"):TEXT("FLYING");
 Text(TEXT("[ E ]    ")+Mode,X-159*S,B-97*S,1.5,White);
 Text(H->CD>0?FString::Printf(TEXT("%.1f s"),H->CD):FString("READY"),X+76*S,B-94*S,1.25,H->CD>0?Lilac:Mint);
 Bar(X-158*S,B-60*S,316*S,6*S,1-H->CD/H->Cooldown,Lilac);
 Bar(X-158*S,B-44*S,316*S,8*S,H->HP/100,Mint);
}
