#include "Hunt.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Engine/DirectionalLight.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Animation/AnimSequence.h"
#include "UObject/UObjectIterator.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"
#include "SickleMotion.inl"

void UHuntMesh::FinalizeBoneTransform(){
 auto* Hunter=Cast<AHunter>(GetOwner());
 if(!Hunter&&GetOwner())Hunter=Cast<AHunter>(GetOwner()->GetOwner());
 auto& Pose=GetEditableComponentSpaceTransforms();
 if(Hunter&&GetSkeletalMeshAsset()&&Pose.Num()>0){
 const auto& Ref=GetSkeletalMeshAsset()->GetRefSkeleton();
 // Crossfade in local space so switching clips preserves bone lengths.
 auto* Node=GetSingleNodeInstance();
 const UObject* Clip=Node?Node->GetCurrentAsset():nullptr;
 double Now=GetWorld()->GetTimeSeconds();
 if(Clip!=LastClip){
 BlendSource=PreviousLocal;BlendStart=Now;LastClip=Clip;
 }
 PreviousLocal.SetNum(Pose.Num());
 float Alpha=FMath::SmoothStep(0.f,1.f,float((Now-BlendStart)/.115));
 const bool Walking=Clip&&Clip==Hunter->MeshyWalk.Get();
 const int LeftShoulder=Walking?GetBoneIndex("LeftShoulder"):INDEX_NONE;
 const int RightShoulder=Walking?GetBoneIndex("RightShoulder"):INDEX_NONE;
 auto CorrectShoulder=[&](int Index,const FQuat& Rotation){
    return FQuat::Slerp(Rotation,Ref.GetRefBonePose()[Index].GetRotation(),.82).GetNormalized();
 };
 for(int i=Pose.Num()-1;i>=0;--i){
 int Parent=Ref.GetParentIndex(i);
 FTransform Local=Parent<0?Pose[i]:Pose[i].GetRelativeTransform(Pose[Parent]);
 if(i==LeftShoulder||i==RightShoulder){
    // Remove the low clavicle bias before mixing clips. Keep the arm swing.
    Local.SetRotation(CorrectShoulder(i,Local.GetRotation()));
 }else if(Parent>=0&&(Parent==LeftShoulder||Parent==RightShoulder)){
    const int Chest=Ref.GetParentIndex(Parent);
    const FQuat Original=Pose[Chest].GetRotation().Inverse()*Pose[Parent].GetRotation();
    const FQuat Compensation=CorrectShoulder(Parent,Original).Inverse()*Original;
    Local.SetRotation((Compensation*Local.GetRotation()).GetNormalized());
 }
 if(Alpha<1&&BlendSource.Num()==Pose.Num())PreviousLocal[i].Blend(BlendSource[i],Local,Alpha);
 else PreviousLocal[i]=Local;
 }
 if(Alpha<1||Walking)for(int i=0;i<Pose.Num();++i){
 int Parent=Ref.GetParentIndex(i);
 Pose[i]=Parent<0?PreviousLocal[i]:PreviousLocal[i]*Pose[Parent];
 }
 auto AimBone=[&](FName Joint,FName End,FVector Direction,float Weight){
 int J=GetBoneIndex(Joint),K=GetBoneIndex(End);
 if(!Pose.IsValidIndex(J)||!Pose.IsValidIndex(K))return;
 FVector Pivot=Pose[J].GetLocation();
 FQuat Turn=FQuat::FindBetweenNormals((Pose[K].GetLocation()-Pivot).GetSafeNormal(),Direction.GetSafeNormal());
 FQuat Rot=FQuat::Slerp(FQuat::Identity,Turn,FMath::Clamp(Weight,0.f,1.f));
 for(int i=J;i<Pose.Num();i++){
 if(i!=J&&!Ref.BoneIsChildOf(i,J))continue;
 Pose[i].SetLocation(Pivot+Rot.RotateVector(Pose[i].GetLocation()-Pivot));
 Pose[i].SetRotation((Rot*Pose[i].GetRotation()).GetNormalized());
 }
 };
 bool Echo=Hunter->Twin==this;
 float Wind=Echo?0:Hunter->ChargePose();
 auto Bend=[&](FName Name,FVector Axis,float Angle){
 int J=GetBoneIndex(Name);if(!Pose.IsValidIndex(J))return;
 FVector Pivot=Pose[J].GetLocation();FQuat Rot(Axis,Angle);
 for(int i=J;i<Pose.Num();++i){
 if(i!=J&&!Ref.BoneIsChildOf(i,J))continue;
 Pose[i].SetLocation(Pivot+Rot.RotateVector(Pose[i].GetLocation()-Pivot));
 Pose[i].SetRotation((Rot*Pose[i].GetRotation()).GetNormalized());
 }
 };
 bool Chain=Echo&&Hunter->Chain>=0;
 int Style=Chain?HunterCut::Style(Hunter->Chain):Hunter->Combo;
 float T=Chain?HunterCut::Phase(Hunter->Chain,Style):1-Hunter->Arc/Hunter->CutLength;
 // A loaded attack clip owns the body pose. The procedural pose is only a
 // fallback for projects without a compatible attack asset.
 bool Swing=!Echo&&Hunter->Arc>0.f&&!Hunter->AttackClip;
 // An attack owns the whole segment. The previous .23/.70 envelope left
 // most of the segment in the idle arm pose, which looked like a hand lift.
 // Keep only a short blend at the ends so one click visibly plays one strike.
 float W=Swing?1.f:0.f;
 // Fade out the grounded follow-through when a jump interrupts it.
 if(!Echo&&Hunter->GetCharacterMovement()->IsFalling()){
    const float UpSpeed=Hunter->GetVelocity().Z;
    W*=FMath::SmoothStep(460.f,610.f,UpSpeed);
    Swing=W>.001f;
 }
 float Rest=(1-W)*(Echo?1:1-FMath::Clamp(Hunter->L/.42f,0.f,1.f)*float(Hunter->DownL));
 float Moving=Echo?0:FMath::Clamp(float(Hunter->GetVelocity().Size2D()/300),0.f,1.f);
 const bool Meshy=GetBoneIndex("HunterRoot")>=0;
 const bool InFlight=Meshy&&!Echo&&Hunter->GetCharacterMovement()->IsFalling();
 const float FlightFrame=FMath::Clamp(9.f*(1.f-float(Hunter->GetVelocity().Z)/610.f),0.f,18.f);
 auto AirTrack=[&](int Channel){
    const int Frame=FMath::Min(17,FMath::FloorToInt(FlightFrame));
    return FMath::Lerp(JumpMotion[Frame][Channel],JumpMotion[Frame+1][Channel],FlightFrame-Frame).GetSafeNormal();
 };
 if(Meshy&&!Echo){
    const bool Air=Hunter->GetCharacterMovement()->IsFalling();
    const float Age=Hunter->StartAge;
    const float Lift=Hunter->AirPose;
    const float Stride=Hunter->AirStride;
    const float Landing=Hunter->LandTime>0?1.f-Hunter->LandTime/Hunter->LandingDuration:1.f;
    const float Compression=FMath::Sin(PI*FMath::Sqrt(Landing))
        *FMath::SmoothStep(140.f,600.f,Hunter->ImpactSpeed)*(Hunter->HasMoveInput?.45f:1.f);
    const float First=FMath::Sin(PI*FMath::Clamp(Age/.20f,0.f,1.f));
    const float Follow=FMath::Sin(PI*FMath::Clamp((Age-.16f)/.18f,0.f,1.f))*(1-FMath::SmoothStep(170.f,330.f,float(Hunter->GetVelocity().Size2D())));
    const FVector Direction=GetComponentTransform().InverseTransformVectorNoScale(Hunter->StepHeading);
    const float Side=Hunter->LeadRight?1.f:-1.f;
    const float Shift=Side*(First*2.5f-Follow*1.6f);
    const int Hip=GetBoneIndex("pelvis");
    if(Pose.IsValidIndex(Hip)){
        const FVector Offset(Shift,0,-9.f*Compression-1.5f*First);
        for(int i=Hip;i<Pose.Num();++i)
            if(i==Hip||Ref.BoneIsChildOf(i,Hip))Pose[i].AddToTranslation(Offset);
    }
    Bend("pelvis",FVector::UpVector,.11f*Side*First);
    Bend("spine_02",FVector::UpVector,-.15f*Side*First);
    Bend("spine_01",FVector::ForwardVector,-.18f*Compression-Lift*(.08f+.12f*AirTrack(8).Y));
    for(bool Right:{false,true}){
        const bool Lead=Right==Hunter->LeadRight;
        const float Step=Lead?First:Follow;
        const float Reach=Lead?First:-.46f*First;
        const FName Thigh=Right?"thigh_r":"thigh_l";
        if(InFlight){
            const int Leg=Right?4:0;
            // Keep the tuck in the sagittal plane. The capture opens one hip sideways.
            const FVector Captured=AirTrack(Leg);
            const FVector Shin=AirTrack(Leg+1);
            const float Flex=FMath::Clamp(float(FMath::Acos(FMath::Clamp(-Captured.Z,-1.,1.))),0.f,1.23f);
            const float KneeAngle=Flex*(Lead?.71f:.53f)+Stride*Lift*(Lead?.18f:-.59f);
            const float ShinAngle=FMath::Clamp(float(FMath::Acos(FMath::Clamp(-Shin.Z,-1.,1.))),0.f,1.2f);
            const FVector Upper(Right?-.08:.08,FMath::Sin(KneeAngle),-FMath::Cos(KneeAngle));
            const FVector Lower(Right?.03:-.03,-FMath::Sin(ShinAngle),-FMath::Cos(ShinAngle));
            const float Weight=FMath::Clamp(Lift*1.7f,0.f,1.f);
            AimBone(Thigh,Right?"calf_r":"calf_l",Upper,Weight);
            AimBone(Right?"calf_r":"calf_l",Right?"foot_r":"foot_l",Lower,Weight);
            Bend(Right?"foot_r":"foot_l",FVector::ForwardVector,.24f*Lift);
            continue;
        }
        Bend(Thigh,FVector::RightVector,-Direction.X*.22f*Reach);
        Bend(Thigh,FVector::ForwardVector,.38f*Compression+.25f*Step+.23f*Direction.Y*Reach);
        Bend(Right?"calf_r":"calf_l",FVector::ForwardVector,-.76f*Compression-.54f*Step);
        Bend(Right?"foot_r":"foot_l",FVector::ForwardVector,.38f*Compression+.29f*Step+.24f*Lift);
    }
 }
 if(Meshy&&Hunter->Arc<=0.f){
    // Keep wrist flexion relative to the forearm, including during clip transitions.
    for(FName Wrist:{FName("hand_l"),FName("hand_r")}){
        const int Index=GetBoneIndex(Wrist);
        if(!Pose.IsValidIndex(Index))continue;
        const FQuat Neutral=Pose[Ref.GetParentIndex(Index)].GetRotation()*Ref.GetRefBonePose()[Index].GetRotation();
        FQuat Correction=Neutral*Pose[Index].GetRotation().Inverse();
        Correction.EnforceShortestArcWith(FQuat::Identity);
        Bend(Wrist,Correction.GetRotationAxis(),Correction.GetAngle()*(Wrist=="hand_l"?.96f:.82f));
    }
 }
 if(!Echo&&!Swing){
 if(Meshy&&Hunter->Arc<=0.f){
    AimBone("upperarm_r","lowerarm_r",{-.22,.02,-1},.88*(1-Moving));
    AimBone("lowerarm_r","hand_r",{-.13,.22,-1},.85*(1-Moving));
 }
 const float RunWeight=FMath::SmoothStep(230.f,560.f,float(Hunter->GetVelocity().Size2D()));
 constexpr float InertiaScale=.20f;
 Bend("spine_01",FVector::ForwardVector,-.13f*InertiaScale*RunWeight);
 Bend("spine_02",FVector::RightVector,Hunter->Lean*.20f*InertiaScale*RunWeight);
 }
 if(!Echo&&!Swing&&Wind<.05f){
 Bend("spine_03",FVector::UpVector,Hunter->Lean*.11f*Moving);
 Bend("neck_01",FVector::UpVector,Hunter->Lean*.08f*Moving);
 }
 if(Meshy&&Hunter->Arc<=0.f){
    const bool Air=!Echo&&Hunter->GetCharacterMovement()->IsFalling();
    const float SwingAmount=Air?0.f:Moving;
    AimBone("upperarm_l","lowerarm_l",Air?FVector(.65,-.24,-1):FVector(.43,-.16,-1),Rest*(1-.34*SwingAmount));
    AimBone("lowerarm_l","hand_l",Air?FVector(.33,.38,-1):FVector(.24,.38,-1),Rest*(1-.29*SwingAmount));
    if(Air&&!Swing&&Hunter->CommandTime<=0){
        const float Pump=(Hunter->LeadRight?-1.f:1.f)*Hunter->AirStride*Hunter->AirPose;
        AimBone("upperarm_r","lowerarm_r",{-.34,.12+.48*Pump+.22*AirTrack(6).Y,-1},1);
        AimBone("lowerarm_r","hand_r",{-.14,.38+.36*Pump+.23*AirTrack(7).Y,-.92},1);
    }
 }else{
    AimBone("upperarm_l","lowerarm_l",{.32,.12,-1},.52*Rest*(1-Moving));
    AimBone("lowerarm_l","hand_l",{.27,.64,-1},.75*Rest*(1-Moving));
 }
 if(Meshy&&!Echo&&!Swing&&!InFlight&&Hunter->PivotPhase<1){
    const float F=Hunter->PivotPhase*25;
    const int K=FMath::Min(24,FMath::FloorToInt(F));
    const float Weight=FMath::SmoothStep(0.f,5.f,F)*(1-FMath::SmoothStep(17.f,25.f,F));
    auto PivotTrack=[&](int N){return FMath::Lerp(TurnMotion[K][N],TurnMotion[K+1][N],F-K);};
    const int Hip=GetBoneIndex("pelvis");
    const FVector Lower(0,0,FMath::Clamp(PivotTrack(9).Z,-11.,0.)*Weight);
    if(Pose.IsValidIndex(Hip))
        for(int i=Hip;i<Pose.Num();++i)
            if(i==Hip||Ref.BoneIsChildOf(i,Hip))Pose[i].AddToTranslation(Lower);
    Bend("spine_01",FVector::ForwardVector,-Weight*PivotTrack(8).Y*.6);
    for(bool Right:{false,true}){
        const int N=Right?4:0;
        AimBone(Right?"thigh_r":"thigh_l",Right?"calf_r":"calf_l",PivotTrack(N),Weight*.76f);
        AimBone(Right?"calf_r":"calf_l",Right?"foot_r":"foot_l",PivotTrack(N+1),Weight*.76f);
        AimBone(Right?"upperarm_r":"upperarm_l",Right?"lowerarm_r":"lowerarm_l",PivotTrack(N+2),Weight*.65f);
        AimBone(Right?"lowerarm_r":"lowerarm_l",Right?"hand_r":"hand_l",PivotTrack(N+3),Weight*.65f);
    }
 }
 auto Grip=[&](FVector Target,float Weight){
 // The weapon is mounted on the left hand. Never switch the grip target to
 // the right hand just because this is an attack pose.
 int Hand=GetBoneIndex(TEXT("hand_l"));
 if(!Pose.IsValidIndex(Hand))return;
 FVector LocalAxis=-FVector::UpVector;
 if(GetBoneIndex("HunterRoot")>=0){
    const auto RestHand=Ref.GetRefBonePose()[Hand];
    FTransform Bind(RestHand);
    for(int j=Ref.GetParentIndex(Hand);j>=0;j=Ref.GetParentIndex(j))Bind*=Ref.GetRefBonePose()[j];
    LocalAxis=Bind.InverseTransformVectorNoScale(FVector(-.66,.60,.45).GetSafeNormal());
 }
 FVector Axis=Pose[Hand].GetRotation().RotateVector(LocalAxis);
 if(Meshy&&!Swing){
    // Roll the forearm around its length before flexing the wrist.
    const int Elbow=GetBoneIndex(TEXT("lowerarm_l"));
    const FVector Forearm=(Pose[Hand].GetLocation()-Pose[Elbow].GetLocation()).GetSafeNormal();
    const FVector From=FVector::VectorPlaneProject(Axis,Forearm).GetSafeNormal();
    const FVector To=FVector::VectorPlaneProject(Target,Forearm).GetSafeNormal();
    const double Roll=FMath::Atan2(Forearm.Dot(From.Cross(To)),From.Dot(To));
    Bend(TEXT("lowerarm_l"),Forearm,FMath::Clamp(Roll,-1.55,1.55)*Weight);
    Axis=Pose[Hand].GetRotation().RotateVector(LocalAxis);
 }
 FQuat Delta=FQuat::FindBetweenNormals(Axis,Target.GetSafeNormal());
 Bend("hand_l",Delta.GetRotationAxis(),(Meshy?FMath::Min(Delta.GetAngle(),Swing?.25:.58):Delta.GetAngle())*Weight);
 };
 if(Meshy&&!Swing&&Hunter->Arc<=0.f)Grip({.42,1,-.55},Rest);
 else if(!Meshy)Grip({.6,.7,-.55},Rest*(1-.76f*Moving));
 if(Swing&&Style>=1&&Style<=3){
    // Keep the attack on the Hunter skeleton. The imported Mixamo vectors are
    // used for timing and root travel only because their armature differs.
    const float Sweep=FMath::SmoothStep(.08f,.88f,T);
    const float Side=(1.f-2.f*Sweep)*(Style==2?-1.f:1.f);
    const float Turn=FMath::Sin(PI*FMath::Clamp(T,0.f,1.f))*.22f;
    Bend("spine_01",FVector::UpVector,Turn*.42f*W);
    Bend("spine_03",FVector::UpVector,Turn*.58f*W);
    AimBone("upperarm_l","lowerarm_l",FVector(.72f+Side*.30f,.16f+Turn,-.62f),W);
    AimBone("lowerarm_l","hand_l",FVector(.32f+Side*.55f,.72f,-.36f),W);
    if(Echo){
        AimBone("upperarm_l","lowerarm_l",FVector(-.24f,.06f,-.98f),W*.12f);
        AimBone("lowerarm_l","hand_l",FVector(-.14f,.24f,-.96f),W*.10f);
    }
    Grip(FVector(Side*1.12f,1.f,.42f-.92f*Sweep),W*.72f);
 } for(auto Finger:{TEXT("index"),TEXT("middle"),TEXT("ring"),TEXT("pinky")}){
 for(int k=1;k<=3;k++){
 FName Bone(*FString::Printf(TEXT("%s_0%d_l"),Finger,k));
 int J=GetBoneIndex(Bone);
 if(Pose.IsValidIndex(J))Bend(Bone,Pose[J].GetRotation().GetAxisZ(),-.78);
 }
 }
 if(!Echo){
 float Lift=Hunter->DownL&&!Hunter->UsedL?FMath::Clamp(Hunter->L/.46f,0.f,1.f):0;
 if(Hunter->State==AHunter::Bound&&Hunter->CommandTime>0)Lift=Hunter->CommandTime/.4f;
 if(Lift>0){
 AimBone("upperarm_l","lowerarm_l",{.85,1,.34},Lift);
 AimBone("lowerarm_l","hand_l",{.28,.52,1},Lift);
 }
 if(Hunter->CommandTime>0||Wind>0){
 float GestureT=FMath::Clamp(1-Hunter->CommandTime/.4f,0.f,1.f);
 float Reach=Hunter->Pulling?1-GestureT:FMath::SmoothStep(0.f,.55f,GestureT);
 float GestureWeight=Wind>0?FMath::Min(1.f,Wind*4):FMath::Min(1.f,(1-GestureT)*5);
 if(Wind>0||Hunter->State==AHunter::Bound)Reach=1;
 AimBone("upperarm_r","lowerarm_r",{-.85+.7*Reach,1,-.64+.68*Reach},GestureWeight);
 AimBone("lowerarm_r","hand_r",{.7-.65*Reach,.2+Reach,.88-.9*Reach},GestureWeight);
 float Fist=Wind>0?FMath::SmoothStep(.5f,1.f,Wind):Hunter->Pulling?GestureT:Hunter->State==AHunter::Bound?1:0;
 for(auto Finger:{TEXT("index"),TEXT("middle"),TEXT("ring"),TEXT("pinky"),TEXT("thumb")}){
 for(int k=1;k<=3;k++){
 FName Bone(*FString::Printf(TEXT("%s_0%d_r"),Finger,k));
 int J=GetBoneIndex(Bone);
 if(Pose.IsValidIndex(J))Bend(Bone,Pose[J].GetRotation().GetAxisZ(),GestureWeight*(.88f*Fist-.27f));
 }
 }
 }
 }
 }
 // Weapon orientation is authored at the hand socket.
 Super::FinalizeBoneTransform();}
AHunter::AHunter(const FObjectInitializer& Init):Super(Init.SetDefaultSubobjectClass<UHuntMesh>(ACharacter::MeshComponentName)){
 PrimaryActorTick.bCanEverTick=true;
 bUseControllerRotationYaw=false;
 auto* Arm=CreateDefaultSubobject<USpringArmComponent>("Boom");
 Arm->SetupAttachment(RootComponent);
 Arm->TargetArmLength=395;
 Arm->TargetOffset=FVector(0,0,73);
 Arm->SocketOffset=FVector(0,82,10);
 Arm->bUsePawnControlRotation=true;
 auto* Camera=CreateDefaultSubobject<UCameraComponent>("Camera");
 Lens=Camera;
 Camera->SetupAttachment(Arm);
 Camera->FieldOfView=88;
 auto* Move=GetCharacterMovement();
 Move->MaxAcceleration=HasMoveInput?2650.f:2050.f;
 Move->BrakingDecelerationWalking=HasMoveInput?1950.f:1280.f;
 Move->GroundFriction=HasMoveInput?6.f:4.2f;
 Move->bOrientRotationToMovement=false;
 Move->bUseControllerDesiredRotation=false;
 Move->JumpZVelocity=610;Move->GravityScale=1.5;Move->AirControl=.52;
 GetMesh()->SetRelativeLocationAndRotation(FVector(0,0,-88),FRotator(0,-90,0));
 GetMesh()->SetSkeletalMesh(LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple")));
 auto Anim=[](FString Path){
 FString Name=FPaths::GetCleanFilename(Path);
 return LoadObject<UAnimSequence>(nullptr,*(FString("/Game/Characters/Mannequins/Anims/Unarmed/")+Path+"."+Name));
 };
 Idle=Anim("MM_Idle");
 Walk=Anim("Walk/MF_Unarmed_Walk_Fwd");
 Leap=Anim("Jump/MM_Jump");Fall=Anim("Jump/MM_Fall_Loop");Land=Anim("Jump/MM_Land");
 for(auto D:{"Fwd","Fwd_Right","Right","Bwd_Right","Bwd","Bwd_Left","Left","Fwd_Left"})
 Steps.Add(Anim(FString("Jog/MF_Unarmed_Jog_")+D));
}
namespace {
AActor* Node(UWorld* W){
 auto* A=W->SpawnActor<AActor>();
 auto* Root=NewObject<USceneComponent>(A);
 A->SetRootComponent(Root);Root->RegisterComponent();
 return A;
}
UStaticMeshComponent* Part(USceneComponent* Parent,FVector P,FVector S,FLinearColor Color,const TCHAR* Kind=TEXT("Cube"),bool Solid=false,FName Socket=NAME_None){
 auto* M=NewObject<UStaticMeshComponent>(Parent->GetOwner());
 M->SetupAttachment(Parent,Socket);
 M->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),Kind,Kind)));
 M->SetCollisionEnabled(Solid?ECollisionEnabled::QueryAndPhysics:ECollisionEnabled::NoCollision);
 M->SetRelativeLocation(P);M->SetRelativeScale3D(S);
 M->RegisterComponent();
 if(auto* Mat=M->CreateDynamicMaterialInstance(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"))))
 Mat->SetVectorParameterValue("Color",Color);
 return M;
}
void Dress(USkeletalMeshComponent* Mesh,bool Dark){
 if(Mesh->GetSkeletalMeshAsset()&&(Mesh->GetSkeletalMeshAsset()->GetName()==TEXT("SK_Hunter")||(Mesh->GetSkeletalMeshAsset()->GetName()==TEXT("HunterBody")||Mesh->GetSkeletalMeshAsset()->GetName()==TEXT("TripleComboRig")))){
 const bool Meshy=(Mesh->GetSkeletalMeshAsset()->GetName()==TEXT("HunterBody")||Mesh->GetSkeletalMeshAsset()->GetName()==TEXT("TripleComboRig"));
 static const TMap<FName,FLinearColor> Palette={
 {"Charcoal",{.019,.016,.029}},{"Lapel",{.051,.039,.064}},{"Wine",{.23,.018,.041}},
 {"Void",{.003,.002,.006}},{"Shadow",{.016,.005,.033}},{"Veins",{.55,.08,1}},
 {"Patina",{.018,.012,.023}},{"Oxblood",{.072,.025,.021}},{"AntiqueBrass",{.57,.28,.083}},
 {"Gunmetal",{.09,.08,.13}},{"HonedSilver",{.83,.79,.88}}};
 auto Paint=[Dark](UMeshComponent* PartMesh){
 auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Hunter/M_Hunter.M_Hunter"));
 for(FName Slot:PartMesh->GetMaterialSlotNames()){
 const FLinearColor* Dye=Palette.Find(Slot);
 if(auto* Mat=PartMesh->CreateDynamicMaterialInstance(PartMesh->GetMaterialIndex(Slot),Base)){
 const bool Bright=Slot=="Veins"||Slot=="HonedSilver";
 const bool Metal=Slot=="AntiqueBrass"||Slot=="Gunmetal"||Slot=="HonedSilver";
 Mat->SetScalarParameterValue("Metal",Metal?.55f:0.f);
 Mat->SetScalarParameterValue("Rough",Metal||Slot=="Shadow"?.29f:.72f);
 Mat->SetVectorParameterValue("Color",Dark?(Bright?FLinearColor(.45,.1,1):FLinearColor(.012,.005,.03)):(Dye?*Dye:FLinearColor(.045,.035,.055)));
 }
 }
 };
 if(Meshy){
    if(auto* Coat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Hunter/PlayableCM/M_Coat.M_Coat")))
        Mesh->SetMaterial(0,Coat);
 }else Paint(Mesh);
 if(auto* Blade=LoadObject<UStaticMesh>(nullptr,TEXT("/Game/Hunter/SM_HunterSickle.SM_HunterSickle"))){
 auto* Weapon=NewObject<UStaticMeshComponent>(Mesh->GetOwner());
 Weapon->SetupAttachment(Mesh,TEXT("hand_l"));
 Weapon->SetStaticMesh(Blade);
 Weapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  const double HandScale=Mesh->GetSocketTransform(TEXT("hand_l")).GetScale3D().GetAbsMax();
 Weapon->SetAbsolute(false,false,true);
 Weapon->SetRelativeLocationAndRotation(FVector(8,0,0)/FMath::Max(HandScale,0.001),FRotator(180,0,0));
 UE_LOG(LogTemp,Display,TEXT("HandScale %.3f"),HandScale);
 if(Meshy){
    const auto& Ref=Mesh->GetSkeletalMeshAsset()->GetRefSkeleton();
    FTransform Bind=FTransform::Identity;
    for(int j=Mesh->GetBoneIndex(TEXT("hand_l"));j>=0;j=Ref.GetParentIndex(j))Bind*=Ref.GetRefBonePose()[j];
    // The blade exits the thumb side of the curled hand.
    const FQuat GripFrame=FRotationMatrix::MakeFromZY(FVector(-.66,.60,.45),FVector(.60,.66,0)).ToQuat();
    const FQuat Orientation=GripFrame*FQuat(FVector::UpVector,-.65)*FQuat(FVector::RightVector,-.24);
    Weapon->SetRelativeLocationAndRotation(Bind.InverseTransformPosition(FVector(49,9,95)*(188./189.5)),Bind.InverseTransformRotation(Orientation));
 }
 const double Span=Blade->GetBounds().BoxExtent.GetMax()*2.;
 if(Span>.001)Weapon->SetRelativeScale3D(FVector(46./Span));
 if(Meshy){
    // SM_HunterSickle tip measured in mesh centimetres. The weapon uses absolute scale.
    const FVector Tip(-32.8504,.0112,9.04);
    CastChecked<UHuntMesh>(Mesh)->LocalBladeTip=Weapon->GetRelativeLocation()*HandScale
        +Weapon->GetRelativeTransform().TransformVector(Tip);
 }
 UE_LOG(LogTemp,Display,TEXT("HUNTER SICKLE span %.3f cm, socket %s"),Span,*Weapon->GetAttachSocketName().ToString());
 Weapon->RegisterComponent();
 // Keep the baked PBR material on the hunter. The shadow copy still uses the ink palette.
 if(!Meshy && (Dark || Blade->GetStaticMaterials().Num()>1))Paint(Weapon);
 }
 return;
 }
 const FLinearColor Ink(.025,.018,.055),Silver(.85,.73,1);
 Part(Mesh,{4,0,0},{.48,.48,.025},Ink,TEXT("Cylinder"),false,"head")->SetRelativeRotation(FRotator(90,0,0));
 Part(Mesh,{11,0,0},{.26,.26,.16},Ink,TEXT("Cylinder"),false,"head")->SetRelativeRotation(FRotator(90,0,0));
 FLinearColor Brass(.55,.27,.08);
 Part(Mesh,{8,0,-18},{.036,.036,.86},Ink,TEXT("Cylinder"),false,"hand_l");
 for(int i=0;i<9;i++)
 Part(Mesh,{8,0,12.-i*8},{.048,.048,.017},i%4==0?Brass:FLinearColor(.12,.055,.04),TEXT("Cylinder"),false,"hand_l");
 Part(Mesh,{8,0,-60},{.12,.08,.1},Brass,TEXT("Sphere"),false,"hand_l");
 for(int i=0;i<16;i++){
 float T=i*.122f,Width=11.f-i*.62f;
 FVector N(FMath::Sin(T),0,-FMath::Cos(T));
 FVector C=FVector(8,0,-25)+N*37;
 auto Blade=[&](FVector P,float Size,FLinearColor Dye){
 Part(Mesh,P,{.059,.027,Size*.01},Dye,TEXT("Cube"),false,"hand_l")->SetRelativeRotation(FRotator(T*57.296,0,0));
 };
 Blade(C,Width,Ink);Blade(C-N*(Width*.48),1.55,Silver);
 }
 if(Dark){
 for(int i=0;i<Mesh->GetNumMaterials();i++){
 auto* M=Mesh->CreateDynamicMaterialInstance(i);
 if(M){M->SetVectorParameterValue("Paint Tint",Ink);M->SetVectorParameterValue("LogoTint",Ink);}
 }
 }
}
}
void AHunter::Build(){
 if(!FParse::Param(FCommandLine::Get(),TEXT("HuntLegacy"))){
 if(auto* HunterAsset=LoadObject<USkeletalMesh>(nullptr,TEXT("/Game/Hunter/PlayableCM/HunterBody.HunterBody"))){
 GetMesh()->SetSkeletalMesh(HunterAsset);
 auto LoadClip=[HunterAsset](const TCHAR* Action){
    const FString Name=FString("Hunter")+Action;
    auto* Clip=LoadObject<UAnimSequence>(nullptr,*FString::Printf(TEXT("/Game/Hunter/PlayableCM/%s.%s"),*Name,*Name));
    if(!ensure(Clip && Clip->GetSkeleton()==HunterAsset->GetSkeleton() && Clip->GetPlayLength()>0))return (UAnimSequence*)nullptr;
    UE_LOG(LogTemp,Display,TEXT("Hunter clip %s %.2f"),*Name,Clip->GetPlayLength());
    return Clip;
 };
 Idle=LoadClip(TEXT("Idle"));
 MeshyWalk=LoadClip(TEXT("Walk"));
 MeshyRun=LoadClip(TEXT("Run"));
 MeshyStop=LoadClip(TEXT("Stop"));
 Leap=LoadClip(TEXT("Jump"));
 Fall=LoadClip(TEXT("Fall"));
 Land=LoadClip(TEXT("Land"));
 
 // The three clips were baked from the same HunterBody reference skeleton.
 // They are selected per click in Combat::Attack and played by Motion.
 for(int i=0;i<3;i++){
    AttackClips[i]=LoadObject<UAnimSequence>(nullptr,*FString::Printf(TEXT("/Game/Hunter/PlayableCM/HunterAttack_0%d.HunterAttack_0%d"),i+1,i+1));
    if(AttackClips[i]&&AttackClips[i]->GetSkeleton()!=HunterAsset->GetSkeleton())AttackClips[i]=nullptr;
 }
 AttackClip=AttackClips[0];
 if(auto* BestJump=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Hunter/MeshyGenerated/Animations/MeshyJumpBest.MeshyJumpBest"))) if(BestJump->GetSkeleton()==HunterAsset->GetSkeleton()) Leap=BestJump;
 UE_LOG(LogTemp,Display,TEXT("HUNTER MODEL %s height %.1f"),*HunterAsset->GetName(),HunterAsset->GetBounds().BoxExtent.Z*2);
 }
 }
 auto* W=GetWorld();
 auto* Root=Node(W)->GetRootComponent();
 FLinearColor Floor(.085,.103,.15),Line(.23,.29,.38),Wall(.045,.055,.095),Gold(1,.44,.1),Purple(.56,.23,1);
 Part(Root,{400,0,-50},{52,44,1},Floor,TEXT("Cube"),true);
 for(int i=-10;i<=10;i++){
 Part(Root,{400,i*200.,.25},{52,.012,.004},Line);
 Part(Root,{400+i*200.,0,.3},{.012,44,.004},Line);
 }
 for(int s:{-1,1}){
 Part(Root,{400,2200.*s,160},{52,1,3.2},Wall,TEXT("Cube"),true);
 Part(Root,{400+s*2600.,0,160},{1,44,3.2},Wall,TEXT("Cube"),true);
 for(int i=-5;i<=5;i++){
 Part(Root,{400+i*450.,2150.*s,210},{.12,.1,4.2},Purple);
 Part(Root,{400+2550.*s,i*380.,210},{.1,.12,4.2},Gold);
 }
 }
 for(FVector P:{FVector(850,-690,0),FVector(-650,780,0)}){
 Part(Root,P+FVector(0,0,180),{2,2,3.6},Wall,TEXT("Cube"),true);
 Part(Root,P+FVector(0,0,130),{2.02,2.02,.07},Gold);
 }
 for(float Y:{72.f,-104.f,350.f}){
 FTarget T; T.P=T.Home=FVector(Y>200?1700:600,Y,0);
 T.Model=Node(W);T.Model->SetActorLocation(T.P);
 auto* B=T.Model->GetRootComponent();
 Part(B,{0,0,5},{1,1,.1},Wall,TEXT("Cylinder"));
 Part(B,{0,0,80},{.39,.72,1.38},Y>200?FLinearColor(.9,.07,.015):Gold,TEXT("Cylinder"));
 Part(B,{0,0,171},{.42,.42,.42},Wall,TEXT("Sphere"));
 Part(B,{-20,0,175},{.04,.32,.07},Gold);
 Part(B,{0,0,126},{.46,1.02,.2},Wall);
 Enemies.Add(T);
 }
 Ghost=Node(W);Marker=Node(W);
 Ghost->SetOwner(this);
 Twin=NewObject<UHuntMesh>(Ghost);
 Twin->SetupAttachment(Ghost->GetRootComponent());
 Twin->SetRelativeRotation(GetMesh()->GetRelativeRotation());
 Twin->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Twin->SetSkeletalMesh(GetMesh()->GetSkeletalMeshAsset());Twin->RegisterComponent();
 Dress(GetMesh(),false);Dress(Twin,true);
 auto* FX=Node(W)->GetRootComponent();
 FLinearColor Tar(.006,.003,.016);
 for(int i=0;i<60;i++){
 auto* Drop=Part(FX,{0,0,0},{1,1,1},i>=54?Purple:Tar,TEXT("Sphere"));
 Drop->SetVisibility(false);Drop->SetCastShadow(false);InkDrops.Add(Drop);
 }
 for(int i=0;i<12;i++){
 auto* Blot=Part(GetMesh(),{0,0,0},{.1,.1,.1},i==11?Purple:Tar,TEXT("Sphere"),false,"hand_r");
 Parasite.Add(Blot);
 }
 Part(Marker->GetRootComponent(),{0,0,2},{.48,.48,.03},Purple,TEXT("Cylinder"));
 for(float Y:{-30.f,150.f}){
 auto* Sun=W->SpawnActor<ADirectionalLight>();
 auto* Light=Sun->GetLightComponent();Light->SetMobility(EComponentMobility::Movable);
 CastChecked<UDirectionalLightComponent>(Light)->SetForwardShadingPriority(Y<0?1:0);
 Sun->SetActorRotation(FRotator(-50,Y,0));
 Light->SetIntensity(Y<0?5:2);
 Light->SetLightColor(Y<0?FLinearColor(1,.91,.83):FLinearColor(.55,.65,1));
 }
}
void AHunter::BeginPlay(){
 Super::BeginPlay();
 auto Read=[](const TCHAR* Key,float& V){float N;if(GConfig->GetFloat(TEXT("Hunter"),Key,N,GGameIni)&&N>0)V=N;};
 Read(TEXT("Cooldown"),Cooldown);Read(TEXT("VeilDuration"),Duration);Read(TEXT("BindDuration"),RootTime);
 Read(TEXT("BindCharge"),Charge);Read(TEXT("AimDegrees"),Angle);Read(TEXT("MarkDuration"),Life);
 Read(TEXT("BodyRefund"),Body);Read(TEXT("EchoRefund"),Echo);
 Read(TEXT("MeleeAssistCm"),AssistRange);Read(TEXT("MeleeAngle"),AssistHalfAngle);Read(TEXT("MeleeStepCm"),Stride);
 float M=15;Read(TEXT("RangeMeters"),M);Range=M*100;
 M=5;Read(TEXT("VerticalRangeMeters"),M);HeightLimit=M*100;
 Build(); ResetFight();
 if(FParse::Param(FCommandLine::Get(),TEXT("HuntCheck"))){
 auto Check=[](const TCHAR* Label,bool Ok){
 UE_LOG(LogTemp,Display,TEXT("HUNT CHECK %s %s"),Label,Ok?TEXT("PASS"):TEXT("FAIL"));
 };
 Use();Check(TEXT("Veil"),Veil>0&&CD==Cooldown);
 ResetFight();
 State=Out;Shadow=FVector(300,350,0);Use();
 FVector Spot=GetActorLocation();Use();
 Check(TEXT("SwapCooldown"),FVector::Dist2D(Spot,FVector(300,350,0))<2&&Spot.Equals(GetActorLocation())&&CD>0);
 ResetFight();Lock=0;Aim=Enemies[0].P;Cast();Use();
 Check(TEXT("Zero"),Enemies[0].HP==400&&State==Home);
 ResetFight();State=Out;Shadow=Enemies[0].P;Lock=0;Aim=Shadow;CD=5;
 Check(TEXT("LiquidIdle"),Chain<0&&Leap&&Land&&Fall);
 Attack();Arc=0;AdvanceStrikes(.34);Next=0;Attack();
 Check(TEXT("NoRestart"),Hits==1&&Chain>.2f);
 AdvanceStrikes(.81);AdvanceStrikes(.92);AdvanceStrikes(.5);
 Check(TEXT("Marks"),Enemies[0].Marks==3&&Enemies[0].HP==464&&Chain<0&&FMath::IsNearlyEqual(CD,5-3*Echo,.01f));
 CD=0;Cast();Use();
 Check(TEXT("Full"),Enemies[0].HP==314&&Enemies[0].Marks==0);
 ResetFight();SetActorLocation({420,-80,90});State=Out;Shadow=Enemies[0].P;CD=5;Attack();
 Arc=0;AdvanceStrikes(.34);
 Check(TEXT("RefundCap"),FMath::IsNearlyEqual(CD,5-Body-Echo,.01f));
 ResetFight();Check(TEXT("Reset"),CD==0&&Enemies[0].HP==500&&State==Home&&Victim<0);
 Check(TEXT("ArmRig"),GetMesh()->IsA<UHuntMesh>()&&GetMesh()->GetBoneIndex("upperarm_l")>=0&&GetMesh()->GetBoneIndex("hand_l")>=0&&GetMesh()->GetBoneIndex("hand_r")>=0);
 Attack();Next=0;Attack();Next=0;Attack();
 Check(TEXT("Combo3"),Combo==3&&Arc==HunterCut::Duration[2]);
 Next=0;Attack();Check(TEXT("ComboWrap"),Combo==1);
 DownL=true;L=Charge;UpdateStyle(.02f);
 Check(TEXT("Zoom"),FMath::IsNearlyEqual(Lens->FieldOfView,68.f));
 ResetFight();Check(TEXT("ResetPose"),Zoom==0&&Lens->FieldOfView==88&&Combo==0&&Arc==0);
 FVector Eye(0,0,160),Point;bool Wall=false;
 Check(TEXT("FarClamp"),FindAnchor(Eye,FVector(1,0,-.06).GetSafeNormal(),Point,Wall)&&FMath::IsNearlyEqual(Point.X,1500.,1.));
 Check(TEXT("SkyClamp"),FindAnchor(Eye,FVector(1,0,.3).GetSafeNormal(),Point,Wall)&&FMath::IsNearlyEqual(Point.X,1500.,1.));
 FVector Pillar=(FVector(850,-690,235)-Eye).GetSafeNormal();
 Check(TEXT("PillarTop"),FindAnchor(Eye,Pillar,Point,Wall)&&Wall&&FMath::IsNearlyEqual(Point.Z,360.,1.));
 Shadow=Point;State=Out;Use();
 Check(TEXT("SwapUp"),Feet().Z>350&&Shadow.Z<5&&CD>0);
 CD=0;Use();Check(TEXT("SwapDown"),Feet().Z<5&&Shadow.Z>350);
 ResetFight();float SavedHeight=HeightLimit;HeightLimit=200;
 Check(TEXT("HeightCap"),FindAnchor(Eye,Pillar,Point,Wall)&&Point.Z<5&&Point.X<750);
 HeightLimit=SavedHeight;
 Check(TEXT("FullBodyAssets"),Walk&&Idle&&UE_ARRAY_COUNT(SickleMotion)==3&&SickleMotion[2][10][1].IsNormalized());
 ResetFight();SetActorLocation({285,10,90});
 // BeginPlay precedes the first floor update. Exercise a grounded attack.
 GetCharacterMovement()->SetMovementMode(MOVE_Walking);
 Attack();
 UE_LOG(LogTemp,Display,TEXT("MELEE focus %d distance %.2f dir %s falling %d"),Focus,Travel,*CutDir.ToString(),GetCharacterMovement()->IsFalling());
 Check(TEXT("SoftAssist"),Focus==0&&CutDir.Y>0&&Travel>60);
 FVector Heading=CutDir;
 if(Controller)Controller->SetControlRotation(FRotator(0,120,0));
 Arc=.39f;Drive(.33f);AdvanceStrikes(.33f);
 Check(TEXT("StepLocked"),Heading.Equals(CutDir)&&GetActorLocation().X>340&&Enemies[0].HP==480);
 MoveIntent=FVector::RightVector;HasMoveInput=true;
 Next=0;Attack();Enemies[0].P.Y+=60;Arc-=.04f;Drive(.04f);
 Check(TEXT("TrackWhileMoving"),Focus==0&&CutDir.Y>Heading.Y&&GetPendingMovementInputVector().Y>0);
 ConsumeMovementInputVector();
 ResetFight();State=Out;Shadow=Enemies[0].P-FVector(295,0,0);
 Attack();AdvanceStrikes(.32f);
 Check(TEXT("EchoAdvance"),EchoFocus==0&&Enemies[0].HP==488&&FVector::Dist2D(Shadow,Enemies[0].P)<250);
 Enemies[0].HP=0;Enemies[1].P=Shadow+FVector(0,210,0);
 AdvanceStrikes(.8f);
 Check(TEXT("EchoRelock"),EchoFocus==1&&Enemies[1].HP==488&&Ghost->GetActorForwardVector().Y>.99);
 ResetFight();StepHeading=FVector::ForwardVector;MoveIntent=-StepHeading;HasMoveInput=true;
 Drive(.18f);
 Check(TEXT("PivotStart"),PivotPhase>0&&PivotPhase<1&&FMath::Abs(GetActorForwardVector().Y)>.8);
 Drive(.26f);
 Check(TEXT("PivotFinish"),GetActorForwardVector().X<-.99);
 ConsumeMovementInputVector();
 ResetFight();SetActorLocation({285,10,90});MoveIntent=-FVector::ForwardVector;Attack();
 Check(TEXT("IgnoreBehind"),Focus<0&&CutDir.X<0);
 ResetFight();
 }
 UE_LOG(LogTemp,Display,TEXT("HUNT READY: targets=%d mesh=%d idle=%d attack=%d jog=%d"),Enemies.Num(),!!GetMesh()->GetSkeletalMeshAsset(),!!Idle,int(UE_ARRAY_COUNT(SickleMotion)),!!Steps[0]);
}

























