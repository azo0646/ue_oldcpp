#include "SortWorld.h"
#include "CoreGlobals.h"
#include "SortRewardMath.h"
#include "SortFrontMath.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/LightComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"
#include "Engine/World.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Misc/Paths.h"
#include "Misc/Guid.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "InputCoreTypes.h"
namespace {
UStaticMesh* Shape(const TCHAR* N){return LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),N,N));}
void Color(UStaticMeshComponent* C,FLinearColor V){if(auto* B=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")))if(auto* M=C->CreateDynamicMaterialInstance(0,B))M->SetVectorParameterValue(TEXT("Color"),V);}
float D(FVector A,FVector B){return FVector::Dist2D(A,B);} FVector Flat(FVector V){V.Z=0;return V;}
UClass* LA(const TCHAR* M,const TCHAR* N){return LoadObject<UClass>(nullptr,*FString::Printf(TEXT("/Script/%s.%s"),M,N));}
UClass* BP(const TCHAR* N){return LoadClass<UObject>(nullptr,*FString::Printf(TEXT("/Game/RobotLearning/Blueprints/%s.%s_C"),N,N));}
FProperty* Find(UStruct* S,const TCHAR* N){return S?S->FindPropertyByName(FName(N)):nullptr;}
struct Call {
 UObject* Obj; UFunction* Fn; TUniquePtr<FStructOnScope> Data;
 Call(UObject* O,const TCHAR* N):Obj(O),Fn(O?O->FindFunction(FName(N)):nullptr){if(!Fn){UE_LOG(LogTemp,Error,TEXT("RobotLearning: missing %s"),N);return;}Data=MakeUnique<FStructOnScope>(Fn);
#if WITH_EDITOR
 for(TFieldIterator<FProperty> I(Fn);I;++I){auto* P=*I;if(!P->HasAnyPropertyFlags(CPF_Parm)||P->HasAnyPropertyFlags(CPF_ReturnParm))continue;FString K=TEXT("CPP_Default_")+P->GetName();if(Fn->HasMetaData(*K))P->ImportText_Direct(*Fn->GetMetaData(*K),P->ContainerPtrToValuePtr<void>(Mem()),Obj,PPF_None);}
#endif
 }
 Call(UClass* C,const TCHAR* N):Call(C?C->GetDefaultObject():nullptr,N){}
 uint8* Mem(){return Data?Data->GetStructMemory():nullptr;} FProperty* Prop(const TCHAR* N){return Find(Fn,N);}
 bool ObjArg(const TCHAR* N,UObject* V){if(auto* P=CastField<FObjectPropertyBase>(Prop(N))){P->SetObjectPropertyValue_InContainer(Mem(),V);return true;}return false;}
 void BoolArg(const TCHAR* N,bool V){if(auto* P=CastField<FBoolProperty>(Prop(N)))P->SetPropertyValue_InContainer(Mem(),V);}
 void IntArg(const TCHAR* N,int V){if(auto* P=CastField<FIntProperty>(Prop(N)))P->SetPropertyValue_InContainer(Mem(),V);}
 void FloatArg(const TCHAR* N,float V){if(auto* P=CastField<FFloatProperty>(Prop(N)))P->SetPropertyValue_InContainer(Mem(),V);}
 void NameArg(const TCHAR* N,const TCHAR* V){if(auto* P=CastField<FNameProperty>(Prop(N)))P->SetPropertyValue_InContainer(Mem(),FName(V));}
 void StructInt(const TCHAR* N,const TCHAR* K,int V){if(auto* P=CastField<FStructProperty>(Prop(N)))if(auto* Q=CastField<FIntProperty>(Find(P->Struct,K)))Q->SetPropertyValue_InContainer(P->ContainerPtrToValuePtr<void>(Mem()),V);}
 bool StructFloat(const TCHAR* N,const TCHAR* K,float V){if(auto* P=CastField<FStructProperty>(Prop(N)))if(auto* Q=CastField<FFloatProperty>(Find(P->Struct,K))){Q->SetPropertyValue_InContainer(P->ContainerPtrToValuePtr<void>(Mem()),V);return true;}return false;}
 void StructEnum(const TCHAR* N,const TCHAR* K,const TCHAR* V){if(auto* P=CastField<FStructProperty>(Prop(N))){void* S=P->ContainerPtrToValuePtr<void>(Mem());if(auto* Q=CastField<FEnumProperty>(Find(P->Struct,K)))for(int I=0;I<Q->GetEnum()->NumEnums();++I)if(Q->GetEnum()->GetNameStringByIndex(I).EndsWith(V)){Q->GetUnderlyingProperty()->SetIntPropertyValue(Q->ContainerPtrToValuePtr<void>(S),Q->GetEnum()->GetValueByIndex(I));break;}}}
 bool Path(const FString& V){if(auto* P=CastField<FStructProperty>(Prop(TEXT("File"))))if(auto* Q=CastField<FStrProperty>(Find(P->Struct,TEXT("FilePath")))){Q->SetPropertyValue_InContainer(P->ContainerPtrToValuePtr<void>(Mem()),V);return true;}return false;}
 bool CopyTo(Call& To,const TCHAR* N){auto* R=Fn?Fn->GetReturnProperty():nullptr;auto* P=To.Prop(N);if(!R||!P||!P->SameType(R))return false;P->CopyCompleteValue(P->ContainerPtrToValuePtr<void>(To.Mem()),R->ContainerPtrToValuePtr<void>(Mem()));return true;}
 bool Run(){if(!Obj||!Fn)return false;Obj->ProcessEvent(Fn,Mem());return true;}
 UObject* Object(){auto* P=Fn?CastField<FObjectPropertyBase>(Fn->GetReturnProperty()):nullptr;return P?P->GetObjectPropertyValue_InContainer(Mem()):nullptr;}
 bool Bool(){auto* P=Fn?CastField<FBoolProperty>(Fn->GetReturnProperty()):nullptr;return P&&P->GetPropertyValue_InContainer(Mem());}
 int Int(){auto* P=Fn?CastField<FIntProperty>(Fn->GetReturnProperty()):nullptr;return P?P->GetPropertyValue_InContainer(Mem()):-1;}
};
void Manager(Call& C,ULearningAgentsManager* M){C.ObjArg(TEXT("InManager"),M);C.ObjArg(TEXT("Manager"),M);} void Inter(Call& C,UObject* I){C.ObjArg(TEXT("InInteractor"),I);C.ObjArg(TEXT("Interactor"),I);}
ASortRobot* Agent(UObject* L,int Id){Call C(L,TEXT("GetAgent"));C.IntArg(TEXT("AgentId"),Id);C.ObjArg(TEXT("AgentClass"),ASortRobot::StaticClass());C.Run();return Cast<ASortRobot>(C.Object());}
FString LegacyDir(){return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("RobotLearning/Networks"));}
FString FrontDir(){return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("RobotLearning/Networks_FrontOnly"));}
FString Dir(){return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("RobotLearning/Networks_FrontCollectorV5"));}
const TCHAR* Names[]={TEXT("Encoder"),TEXT("Policy"),TEXT("Decoder"),TEXT("Critic")};
FString ReadDir(){for(const TCHAR* Name:Names)if(FPaths::FileExists(Dir()/(FString(Name)+TEXT(".bin"))))return Dir();return FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("RobotLearning/Networks_FrontCurriculumV4"));}
// FIX04: Check the exact UE 5.6 snapshot layout used by this project's trained networks.
// A snapshot is not a UObject; create the internal data UObject before importing it.
bool ReadCheckpoint(const FString& SourceDir, int32 Index, TArray<uint8>& Bytes, FString& Error)
{
 const FString File = SourceDir / (FString(Names[Index]) + TEXT(".bin"));
 if (!FFileHelper::LoadFileToArray(Bytes, *File) || Bytes.Num() < 24)
 { Error = TEXT("Missing/invalid snapshot: ") + File; return false; }
 uint32 Header[6]; FMemory::Memcpy(Header, Bytes.GetData(), sizeof(Header));
 const uint32 Inputs[] = {24,88,4,88};
 const uint32 Outputs[] = {24,68,4,1};
 const uint32 Compatibility[] = {3340793514u,3367994567u,2416359994u,2691314880u};
 if (Header[0] != 513477760u || Header[1] != 1u || Header[2] != Inputs[Index] ||
     Header[3] != Outputs[Index] || Header[4] != Compatibility[Index] ||
     Header[5] != static_cast<uint32>(Bytes.Num() - sizeof(Header)))
 { Error = TEXT("Snapshot format or network architecture mismatch: ") + File; return false; }
 return true;
}
bool LoadCheckedSnapshot(const FString& SourceDir, UObject* Net, int32 Index, const TArray<uint8>& Original, FString& Error)
{
 if (!Net) { Error = TEXT("Cannot create neural network asset"); return false; }
 auto* DataProp = CastField<FObjectPropertyBase>(Find(Net->GetClass(), TEXT("NeuralNetworkData")));
 if (!DataProp || !DataProp->PropertyClass)
 { Error = TEXT("Learning Agents NeuralNetworkData property missing"); return false; }
 if (!DataProp->GetObjectPropertyValue_InContainer(Net))
 {
  UObject* Data = NewObject<UObject>(Net, DataProp->PropertyClass);
  if (!Data) { Error = TEXT("Cannot create internal neural network data"); return false; }
  DataProp->SetObjectPropertyValue_InContainer(Net, Data);
 }
 const FString File = SourceDir / (FString(Names[Index]) + TEXT(".bin"));
 UE_LOG(LogTemp, Display, TEXT("FIX04: loading %s (%d bytes); internal network data initialized"), Names[Index], Original.Num());
 Call Load(Net, TEXT("LoadNetworkFromSnapshot"));
 if (!Load.Path(File) || !Load.Run()) { Error = TEXT("Snapshot load function unavailable: ") + File; return false; }
 // UE 5.6 LoadNetworkFromSnapshot has no success return. Verify the imported data
 // by saving it to a separate, unique scratch file; never overwrite the checkpoint.
 const FString ScratchDir = FPaths::ProjectSavedDir() / TEXT("RobotLearning/SnapshotVerification");
 IFileManager::Get().MakeDirectory(*ScratchDir, true);
 const FString Scratch = FPaths::ConvertRelativePathToFull(ScratchDir / (FString(Names[Index]) + TEXT("_") + FGuid::NewGuid().ToString() + TEXT(".bin")));
 Call Save(Net, TEXT("SaveNetworkToSnapshot"));
 TArray<uint8> RoundTrip;
 const bool bVerified = Save.Path(Scratch) && Save.Run() && FFileHelper::LoadFileToArray(RoundTrip, *Scratch) && RoundTrip == Original;
 IFileManager::Get().Delete(*Scratch, false, true);
 if (!bVerified) { Error = TEXT("Snapshot round-trip validation failed: ") + File; return false; }
 UE_LOG(LogTemp, Display, TEXT("FIX04_SNAPSHOT_OK: %s (%d bytes)"), Names[Index], Original.Num());
 return true;
}


UStaticMeshComponent* NamedMesh(ASortRobot* Robot,const TCHAR* Name){
 if(auto* Prop=FindFProperty<FObjectPropertyBase>(Robot->GetClass(),FName(Name)))
  if(auto* Part=Cast<UStaticMeshComponent>(Prop->GetObjectPropertyValue_InContainer(Robot)))return Part;
 TArray<UStaticMeshComponent*> Parts;Robot->GetComponents<UStaticMeshComponent>(Parts);
 for(auto* Part:Parts)if(Part&&(Part->GetName().Equals(Name)||Part->GetName().Equals(FString(Name)+TEXT("_GEN_VARIABLE"))))return Part;
 return nullptr;
}
struct FCollectorRect {
 double X=0,Y=0,UX=1,UY=0,HX=0,HY=0,Z=0,HZ=0;
 SortFront::Contact ContactAt(double x,double y) const {
  const double dx=x-X,dy=y-Y;
  const auto C=SortFront::BoxContact(dx*UX+dy*UY,-dx*UY+dy*UX,HX,HY);
  return {C.distance,C.nx*UX-C.ny*UY,C.nx*UY+C.ny*UX,X+C.px*UX-C.py*UY,Y+C.px*UY+C.py*UX};
 }
};
FCollectorRect CollectorRect(UStaticMeshComponent* Part,const FVector& P,const FVector& F,const FVector& R){
 const auto B=Part->GetStaticMesh()->GetBounds();const auto T=Part->GetComponentTransform();
 const FVector Center=T.TransformPosition(B.Origin)-P;
 const FVector Ax=T.TransformVector(FVector(B.BoxExtent.X,0,0));
 const FVector Ay=T.TransformVector(FVector(0,B.BoxExtent.Y,0));
 const FVector Az=T.TransformVector(FVector(0,0,B.BoxExtent.Z));
 FVector U=Flat(Ax).GetSafeNormal();if(U.IsNearlyZero())U=F;
 const FVector V(-U.Y,U.X,0);
 auto Ext=[&](const FVector& Axis){return FMath::Abs(FVector::DotProduct(Ax,Axis))+FMath::Abs(FVector::DotProduct(Ay,Axis))+FMath::Abs(FVector::DotProduct(Az,Axis));};
 return {FVector::DotProduct(Center,F),FVector::DotProduct(Center,R),FVector::DotProduct(U,F),FVector::DotProduct(U,R),Ext(U),Ext(V),Center.Z,Ext(FVector::UpVector)};
}

}
ASortCup::ASortCup(){Mesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CupPhysics"));SetRootComponent(Mesh);Mesh->SetStaticMesh(Shape(TEXT("Cylinder")));Mesh->SetRelativeScale3D(FVector(.32,.32,.42));Mesh->SetCollisionProfileName(TEXT("PhysicsActor"));Mesh->SetSimulatePhysics(true);Mesh->SetMassOverrideInKg(NAME_None,1);Mesh->SetLinearDamping(2);Mesh->SetAngularDamping(5);Mesh->BodyInstance.bLockXRotation=true;Mesh->BodyInstance.bLockYRotation=true;Mesh->SetUseCCD(true);}
void ASortCup::Place(FVector P,bool Blue){IsBlue=Blue;SetActorScale3D(FVector(.32,.32,.42));Color(Mesh,Blue?FLinearColor(.015,.12,.9):FLinearColor(.85,.035,.025));SetActorLocationAndRotation(P,FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);Mesh->SetPhysicsLinearVelocity(FVector::ZeroVector);Mesh->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);Mesh->WakeAllRigidBodies();}
ASortGoal::ASortGoal(){Zone=CreateDefaultSubobject<UBoxComponent>(TEXT("CollectionZone"));SetRootComponent(Zone);Zone->SetBoxExtent(FVector(75,75,50));Zone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);Zone->SetCollisionResponseToAllChannels(ECR_Overlap);Marker=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BlueFloor"));Marker->SetupAttachment(Zone);Marker->SetStaticMesh(Shape(TEXT("Cube")));Marker->SetRelativeScale3D(FVector(1.5,1.5,.025));Marker->SetRelativeLocation(FVector(0,0,-28));Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
ASortArena::ASortArena(){auto* Root=CreateDefaultSubobject<USceneComponent>(TEXT("Root"));SetRootComponent(Root);auto Add=[&](const TCHAR* N,FVector P,FVector S){auto* M=CreateDefaultSubobject<UStaticMeshComponent>(FName(N));M->SetupAttachment(Root);M->SetStaticMesh(Shape(TEXT("Cube")));M->SetRelativeLocation(P);M->SetRelativeScale3D(S);M->SetCollisionProfileName(TEXT("BlockAll"));};Add(TEXT("Floor"),FVector(0,0,-12),FVector(10,10,.24));Add(TEXT("North"),FVector(0,500,35),FVector(10,.16,.7));Add(TEXT("South"),FVector(0,-500,35),FVector(10,.16,.7));Add(TEXT("East"),FVector(500,0,35),FVector(.16,10,.7));Add(TEXT("West"),FVector(-500,0,35),FVector(.16,10,.7));}
ASortRobot::ASortRobot(){PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.bStartWithTickEnabled=true;PrimaryActorTick.TickGroup=TG_PrePhysics;Body=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RobotChassis"));SetRootComponent(Body);Body->SetStaticMesh(Shape(TEXT("Cylinder")));Body->SetRelativeScale3D(FVector(.65,.65,.35));Body->SetCollisionProfileName(TEXT("PhysicsActor"));Body->SetSimulatePhysics(true);Body->SetMassOverrideInKg(NAME_None,12);Body->BodyInstance.bLockXRotation=true;Body->BodyInstance.bLockYRotation=true;Body->SetUseCCD(true);Nose=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadingMarker"));Nose->SetupAttachment(Body);Nose->SetStaticMesh(Shape(TEXT("Cube")));Nose->SetRelativeLocation(FVector(31,0,48));Nose->SetRelativeScale3D(FVector(.30,.13,.12));Nose->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
void ASortRobot::Configure(ASortManager* M,FVector C,int S){Host=M;Origin=C;SetActorTickEnabled(true);Random.Initialize(S);SetActorScale3D(FVector(.65,.65,.35));Color(Body,FLinearColor(.12,.14,.16));Color(Nose,FLinearColor(1,.65,.04));
 // Both cup physics meshes use PhysicsBody. The chassis keeps floor/wall collisions,
 // but cannot transfer collision impulses to cups. A force-based virtual roller replaces that contact.
 Body->SetCollisionResponseToChannel(ECC_PhysicsBody,ECR_Ignore);
 Target->Mesh->SetCollisionObjectType(ECC_PhysicsBody);
 Waste->Mesh->SetCollisionObjectType(ECC_PhysicsBody);
 // Keep all Blueprint-added cosmetic meshes out of contact and mass calculations.
 TArray<UStaticMeshComponent*> Visuals;GetComponents<UStaticMeshComponent>(Visuals);
 for(UStaticMeshComponent* Part:Visuals)if(Part&&Part!=Body){Part->SetSimulatePhysics(false);Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);Part->SetGenerateOverlapEvents(false);}
 // All added meshes remain NoCollision; only these five get virtual contact response.
 CollectorParts.Reset();ForbiddenParts.Reset();
 const TCHAR* CollectorNames[]={TEXT("Front_Roller"),TEXT("Guide_Left"),TEXT("Guide_Right"),TEXT("Guide_Left_Tip"),TEXT("Guide_Right_Tip")};
 for(const TCHAR* Name:CollectorNames){
  auto* Part=NamedMesh(this,Name);
  if(!Part||!Part->GetStaticMesh()){UE_LOG(LogTemp,Error,TEXT("FIX09_MISSING_PART: %s"),Name);continue;}
  CollectorParts.Add(Part);
  if(!Host||Host->ArenaCount==1){const auto B=CollectorRect(Part,GetActorLocation(),Flat(GetActorForwardVector()).GetSafeNormal(),Flat(GetActorRightVector()).GetSafeNormal());UE_LOG(LogTemp,Display,TEXT("FIX09_PART: %s center=(%.2f,%.2f,%.2f) half=(%.2f,%.2f,%.2f)"),Name,B.X,B.Y,B.Z,B.HX,B.HY,B.HZ);}
 }
 const TCHAR* ForbiddenNames[]={TEXT("Visual_Body"),TEXT("Rear_Bumper"),TEXT("Track_Left"),TEXT("Track_Right"),TEXT("Track_Left_Front_Curve"),TEXT("Track_Left_Rear_Curve"),TEXT("Track_Right_Front_Curve"),TEXT("Track_Right_Rear_Curve"),TEXT("Wheel_Left_Front"),TEXT("Wheel_Left_Rear"),TEXT("Wheel_Right_Front"),TEXT("Wheel_Right_Rear")};
 for(const TCHAR* Name:ForbiddenNames)if(auto* Part=NamedMesh(this,Name))if(Part->GetStaticMesh())ForbiddenParts.Add(Part);
 if(!Host||Host->ArenaCount==1||!HasCollector())UE_LOG(LogTemp,Display,TEXT("FIX09_COLLECTOR: %d/5 parts, virtual contact"),CollectorParts.Num());
}
void ASortRobot::ResetEpisode(){if(!Target||!Waste||!Goal)return;Steps=Outcome=0;bHadFrontPush=bWrongContact=false;FrontPushFrames=0;GuideContactMask=0;EpisodeReturn=DiscountedReturn=LastReward=Throttle=Steer=0;bWasteTouch=bWallTouch=bSampled=bLogged=false;bool R=Host&&Host->bRandomize;SpawnDifficulty=R?Host->TrainingSpawnDifficulty():0.f;float A=R?Random.FRandRange(-180,180):0;FVector RP=Origin+FVector(R?Random.FRandRange(-340,-180):-260,R?Random.FRandRange(-260,260):0,19),TP=Origin+FVector(R?Random.FRandRange(-70,90):0,R?Random.FRandRange(-200,200):0,22),GP=Origin+FVector(R?Random.FRandRange(240,370):330,R?Random.FRandRange(-250,250):0,29),WP=Origin+FVector(0,270,22);
 if(R&&SpawnDifficulty<1.f){
  const FVector ToGoal=Flat(GP-TP).GetSafeNormal();
  FVector Easy=TP-ToGoal*180.; Easy.Z=RP.Z;
  Easy.X=FMath::Clamp(Easy.X,Origin.X-380.,Origin.X+380.);
  Easy.Y=FMath::Clamp(Easy.Y,Origin.Y-380.,Origin.Y+380.);
  RP=Easy+(RP-Easy)*static_cast<double>(SpawnDifficulty);
  A=static_cast<float>(Flat(TP-RP).Rotation().Yaw+A*FMath::Lerp(0.05555556f,1.f,SpawnDifficulty));
 }
 if(R)for(int I=0;I<40;++I){FVector P=Origin+FVector(Random.FRandRange(-330,330),Random.FRandRange(-350,350),22);if(D(P,RP)>105&&D(P,TP)>100&&D(P,GP)>130){WP=P;break;}}SetActorLocationAndRotation(RP,FRotator(0,A,0),false,nullptr,ETeleportType::TeleportPhysics);Body->SetPhysicsLinearVelocity(FVector::ZeroVector);Body->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);Body->WakeAllRigidBodies();Target->Place(TP,true);Waste->Place(WP,false);Goal->SetActorLocation(GP);Color(Goal->Marker,FLinearColor(.02,.22,.85));PrevRobot=RobotDist();PrevGoal=GoalDist();PrevBehind=BehindDist();PrevAlign=Alignment();}
void ASortRobot::FrontContactStep(float Dt){
 if(Outcome||bWrongContact||!HasCollector())return;
 const FVector P=GetActorLocation(),F=Flat(GetActorForwardVector()).GetSafeNormal(),R=Flat(GetActorRightVector()).GetSafeNormal();
 ASortCup* Cups[]={Target.Get(),Waste.Get()};
 const double Requested=Throttle*MaxSpeed,Omega=FMath::DegreesToRadians(static_cast<double>(Steer*MaxTurn));
 FCollectorRect Parts[5];for(int I=0;I<5;++I)Parts[I]=CollectorRect(CollectorParts[I].Get(),P,F,R);
 struct FCupContact {ASortCup* Cup=nullptr; double Radius=16; SortFront::Contact Contacts[5]; bool Valid[5]={}; bool Any=false;};
 FCupContact Data[2];
 // Classify both cups before transferring any velocity. Guide contacts are permitted,
 // even at zero throttle or during rotation. Leaving the guides is not a terminal.
 for(int K=0;K<2;++K){
  auto* Cup=Cups[K];auto& C=Data[K];C.Cup=Cup;
  const FVector Q=Cup->GetActorLocation()-P;const double X=FVector::DotProduct(Q,F),Y=FVector::DotProduct(Q,R);
  const FVector Ext=Cup->Mesh->Bounds.BoxExtent;C.Radius=FMath::Min(Ext.X,Ext.Y);
  const double CupZ=Cup->Mesh->Bounds.Origin.Z-P.Z;
  for(int I=0;I<5;++I){const auto& B=Parts[I];C.Contacts[I]=B.ContactAt(X,Y);C.Valid[I]=FMath::Abs(CupZ-B.Z)<=Ext.Z+B.HZ+1.5&&SortFront::Touch(C.Contacts[I].distance,C.Radius);C.Any|=C.Valid[I];}
  bool Wrong=FMath::Abs(Q.Z)<=40&&X*X+Y*Y<=46*46;
  // Also reject body/bumper/side panel contacts outside the original chassis circle.
  for(const auto& Part:ForbiddenParts){const auto B=CollectorRect(Part.Get(),P,F,R);Wrong|=FMath::Abs(CupZ-B.Z)<=Ext.Z+B.HZ&&B.ContactAt(X,Y).distance<=C.Radius;}
  // In overlapping proxy regions, the actual front assembly gets precedence.
  // A deeply penetrated chassis center is still invalid even if a guide overlaps.
  const bool DeepChassis=FMath::Abs(Q.Z)<=40&&X*X+Y*Y<25*25;
  if((Wrong&&!C.Any)||DeepChassis){
   if(Host&&Host->ArenaCount==1)UE_LOG(LogTemp,Display,TEXT("FIX09_WRONG: cup=%s x=%.2f y=%.2f z=%.2f guide=%d push_frames=%d"),K==0?TEXT("blue"):TEXT("red"),X,Y,Q.Z,C.Any?1:0,FrontPushFrames);
   bWrongContact=true;Throttle=Steer=0;FVector V=Body->GetPhysicsLinearVelocity();V.X=V.Y=0;Body->SetPhysicsLinearVelocity(V);Body->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);return;
  }
 }
 double Fraction=1.;
 for(int K=0;K<2;++K){auto& C=Data[K];if(!C.Any||!C.Cup->Mesh->IsSimulatingPhysics())continue;
  FVector CV=C.Cup->Mesh->GetPhysicsLinearVelocity();const FVector Initial=CV;bool bPushed=false;
  for(int I=0;I<5;++I){if(!C.Valid[I])continue;
   const auto& Hit=C.Contacts[I];const FVector N=F*Hit.nx+R*Hit.ny;
   const double Gap=Hit.distance-C.Radius;
   const double Surface=SortFront::SurfaceNormalSpeed(Requested,Omega,Hit.px,Hit.py,Hit.nx,Hit.ny);
   const double Measured=FVector::DotProduct(Initial,N),Current=FVector::DotProduct(CV,N);
   Fraction=SortFront::Min(Fraction,SortFront::MotionFraction(Gap,Surface,Measured,Dt));
   const double Delta=SortFront::ContactDelta(Gap,Surface,Current,Dt);
   if(Delta>0){CV+=N*Delta;bPushed=true;}
   if(K==0&&I>0&&!(GuideContactMask&(1u<<I))){GuideContactMask|=1u<<I;if(Host&&Host->ArenaCount==1)UE_LOG(LogTemp,Display,TEXT("FIX09_GUIDE: %s gap=%.2f surface=%.2f episode continues"),*CollectorParts[I]->GetName(),Gap,Surface);}
  }
  if(bPushed){C.Cup->Mesh->WakeAllRigidBodies();C.Cup->Mesh->SetPhysicsLinearVelocity(CV);if(K==0){bHadFrontPush=true;++FrontPushFrames;}else bWasteTouch=true;}
 }
 if(Fraction<1.){FVector V=F*(Requested*Fraction);V.Z=Body->GetPhysicsLinearVelocity().Z;Body->SetPhysicsLinearVelocity(V);Body->SetPhysicsAngularVelocityInDegrees(FVector(0,0,Steer*MaxTurn*Fraction));}
}
void ASortRobot::Tick(float Dt){Super::Tick(Dt);if(!Target||!Waste)return;if(!FMath::IsNearlyZero(Throttle)||!FMath::IsNearlyZero(Steer))Body->WakeAllRigidBodies();FVector V=GetActorForwardVector()*Throttle*MaxSpeed;V.Z=Body->GetPhysicsLinearVelocity().Z;Body->SetPhysicsLinearVelocity(V);Body->SetPhysicsAngularVelocityInDegrees(FVector(0,0,Steer*MaxTurn));bWasteTouch|=D(GetActorLocation(),Waste->GetActorLocation())<51;FVector P=GetActorLocation()-Origin;bWallTouch|=FMath::Abs(P.X)>455||FMath::Abs(P.Y)>455;FrontContactStep(Dt);}
void ASortRobot::ApplyAction(float L,float A){Throttle=FMath::IsFinite(L)?FMath::Clamp(L,-1.f,1.f):0;Steer=FMath::IsFinite(A)?FMath::Clamp(A,-1.f,1.f):0;bSampled=false;}
float ASortRobot::RobotDist()const{return D(GetActorLocation(),Target->GetActorLocation());}float ASortRobot::GoalDist()const{return D(Target->GetActorLocation(),Goal->GetActorLocation());}float ASortRobot::BehindDist()const{FVector C=Target->GetActorLocation();return D(GetActorLocation(),C-Flat(Goal->GetActorLocation()-C).GetSafeNormal()*65);}
float ASortRobot::Alignment()const{const FVector ToCup=Flat(Target->GetActorLocation()-GetActorLocation()).GetSafeNormal();const FVector Forward=Flat(GetActorForwardVector()).GetSafeNormal();const FVector ToGoal=Flat(Goal->GetActorLocation()-Target->GetActorLocation()).GetSafeNormal();return static_cast<float>(SortFront::AlignmentPotential(BehindDist(),FVector::DotProduct(ToCup,Forward),FVector::DotProduct(ToGoal,Forward)));}
TArray<float> ASortRobot::Observe()const{if(!Target||!Waste||!Goal){TArray<float> Z;Z.Init(0,24);return Z;}FVector P=GetActorLocation(),F=GetActorForwardVector(),R=GetActorRightVector(),C=Target->GetActorLocation(),G=Goal->GetActorLocation(),W=Waste->GetActorLocation(),V=Body->GetPhysicsLinearVelocity();TArray<float> O;auto Add=[&](double X){O.Add(FMath::Clamp((float)X,-2.f,2.f));};auto Rel=[&](FVector Q){Add(FVector::DotProduct(Q,F)/1000);Add(FVector::DotProduct(Q,R)/1000);};Add((P.X-Origin.X)/500);Add((P.Y-Origin.Y)/500);Add(F.X);Add(F.Y);Rel(C-P);Add(D(C,P)/1000);Add(Target->IsBlue?1:0);Rel(W-P);Add(D(W,P)/1000);Add(Waste->IsBlue?1:0);Rel(G-C);Add(D(G,C)/1000);Rel(G-P);Rel(C-Flat(G-C).GetSafeNormal()*65-P);Add(FVector::DotProduct(V,F)/MaxSpeed);Add(FVector::DotProduct(V,R)/MaxSpeed);Add(Body->GetPhysicsAngularVelocityInDegrees().Z/MaxTurn);Rel(Target->Mesh->GetPhysicsLinearVelocity()*5);return O;}
int ASortRobot::DetectOutcome()const{if(!Target||!Waste||!Goal)return 0;auto In=[&](ASortCup* C){FVector Q=C->GetActorLocation()-Goal->GetActorLocation();return FMath::Abs(Q.X)<=62&&FMath::Abs(Q.Y)<=62&&FMath::Abs(Q.Z)<65;};auto Out=[&](const AActor* A){FVector Q=A->GetActorLocation()-Origin;return FMath::Abs(Q.X)>510||FMath::Abs(Q.Y)>510||Q.Z< -40;};if(bWrongContact||In(Waste)||Out(Target)||Out(Waste)||Out(this))return 2;if(In(Target))return bHadFrontPush?1:2;if(Steps>=Horizon)return 3;return 0;}
int ASortRobot::CompletionCode()const{return Outcome?Outcome:DetectOutcome();}
float ASortRobot::SampleReward(){if(!Target||!Waste||!Goal)return 0;if(bSampled)return LastReward;bSampled=true;++Steps;Outcome=DetectOutcome();float RD=RobotDist(),GD=GoalDist(),BD=BehindDist();const float AL=Alignment();LastReward=static_cast<float>(SortFront::ShapedReward(PrevRobot,RD,PrevGoal,GD,PrevBehind,BD,PrevAlign,AL,bWasteTouch,bWallTouch,Outcome,bWrongContact));PrevRobot=RD;PrevGoal=GD;PrevBehind=BD;PrevAlign=AL;bWasteTouch=bWallTouch=false;EpisodeReturn+=LastReward;DiscountedReturn+=LastReward*FMath::Pow(static_cast<float>(SortFront::Gamma),Steps-1);if(Outcome&&!bLogged&&Host){bLogged=true;Host->Record(this);}return LastReward;}
TArray<float> USortBlueprintLibrary::ReadObservation(UObject* L,int Id){if(auto* A=Agent(L,Id))return A->Observe();TArray<float> Z;Z.Init(0,24);return Z;}
void USortBlueprintLibrary::WriteAction(UObject* L,int Id,const TArray<float>& V,bool Valid){if(auto* A=Agent(L,Id))A->ApplyAction(Valid&&V.Num()==2?V[0]:0,Valid&&V.Num()==2?V[1]:0);}
float USortBlueprintLibrary::ReadReward(UObject* L,int Id){if(auto* A=Agent(L,Id))return A->SampleReward();return 0;}
bool USortBlueprintLibrary::IsTerminal(UObject* L,int Id){if(auto* A=Agent(L,Id)){int C=A->CompletionCode();return C==1||C==2;}return true;}
bool USortBlueprintLibrary::IsTimeout(UObject* L,int Id){if(auto* A=Agent(L,Id))return A->CompletionCode()==3;return false;}
void USortBlueprintLibrary::ResetRobot(UObject* L,int Id){if(auto* A=Agent(L,Id))A->ResetEpisode();}
ASortManager::ASortManager(){PrimaryActorTick.bCanEverTick=true;PrimaryActorTick.bStartWithTickEnabled=true;PrimaryActorTick.TickGroup=TG_PostPhysics;AgentManager=CreateDefaultSubobject<ULearningAgentsManager>(TEXT("LearningAgentsManager"));if(auto* P=CastField<FIntProperty>(Find(AgentManager->GetClass(),TEXT("MaxAgentNum"))))P->SetPropertyValue_InContainer(AgentManager,64);}
void ASortManager::InitializeSimulation(){if(bInitialized)return;bInitialized=true;SetActorTickEnabled(true);auto* W=GetWorld();auto Resolve=[](UClass* C,const TCHAR* N,UClass* B){if(C)return C;if(auto* X=BP(N))if(X->IsChildOf(B))return X;return B;};RobotClass=Resolve(RobotClass.Get(),TEXT("BP_ROBOT"),ASortRobot::StaticClass());ArenaClass=Resolve(ArenaClass.Get(),TEXT("BP_Arena"),ASortArena::StaticClass());CupClass=Resolve(CupClass.Get(),TEXT("BP_Cup"),ASortCup::StaticClass());WasteClass=Resolve(WasteClass.Get(),TEXT("BP_WasteCup"),ASortWasteCup::StaticClass());GoalClass=Resolve(GoalClass.Get(),TEXT("BP_Goal"),ASortGoal::StaticClass());int N=FMath::Clamp(ArenaCount,1,64),Cols=FMath::CeilToInt(FMath::Sqrt((float)N)),Rows=FMath::CeilToInt((float)N/Cols);FActorSpawnParameters P;P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;CsvPath=FPaths::ProjectSavedDir()/TEXT("RobotLearning")/(FDateTime::Now().ToString(TEXT("%Y%m%d_%H%M%S"))+TEXT("_front_v5_episodes.csv"));IFileManager::Get().MakeDirectory(*FPaths::GetPath(CsvPath),true);FFileHelper::SaveStringToFile(TEXT("episode,agent,mode,outcome,steps,reward_sum,discounted_return,success_rate,front_push_frames,wrong_contact,curriculum_difficulty\n"),*CsvPath,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);for(int I=0;I<N;++I){FVector O((I%Cols)*1120,(I/Cols)*1120,0);W->SpawnActor<ASortArena>(ArenaClass,O,FRotator::ZeroRotator,P);auto* A=W->SpawnActor<ASortRobot>(RobotClass,O+FVector(-260,0,19),FRotator::ZeroRotator,P);if(!A)continue;A->Target=W->SpawnActor<ASortCup>(CupClass,O+FVector(0,0,22),FRotator::ZeroRotator,P);A->Waste=W->SpawnActor<ASortCup>(WasteClass,O+FVector(0,270,22),FRotator::ZeroRotator,P);A->Goal=W->SpawnActor<ASortGoal>(GoalClass,O+FVector(330,0,29),FRotator::ZeroRotator,P);if(!A->Target||!A->Waste||!A->Goal)continue;A->Configure(this,O,Seed+I*7919);A->ResetEpisode();Call R(AgentManager,TEXT("AddAgent"));if(!R.ObjArg(TEXT("Agent"),A))R.ObjArg(TEXT("InAgent"),A);R.Run();A->AgentId=R.Int();if(A->AgentId<0){A->Destroy();continue;}Robots.Add(A);auto* L=W->SpawnActor<APointLight>(O+FVector(0,0,560),FRotator::ZeroRotator,P);if(L){L->GetLightComponent()->SetIntensity(10000);L->GetLightComponent()->SetCastShadows(false);}}auto* Sun=W->SpawnActor<ADirectionalLight>(FVector(0,0,1000),FRotator(-55,-35,0),P);if(Sun)Sun->GetLightComponent()->SetIntensity(5);FVector Mid((Cols-1)*560,(Rows-1)*560,0);auto* Cam=W->SpawnActor<ACameraActor>(Mid+FVector(0,0,6000),FRotator(-90,0,0),P);if(Cam){auto* C=Cam->GetCameraComponent();C->SetProjectionMode(ECameraProjectionMode::Orthographic);C->SetOrthoWidth(FMath::Max(Cols*1120.f,Rows*1120.f*1.78f)*1.08f);if(auto* PC=W->GetFirstPlayerController())PC->SetViewTarget(Cam);}if(Robots.IsEmpty()){Status=TEXT("No agents spawned; inspect log");return;}if(bAutoTrain)StartTraining();else StartManual();}
bool ASortManager::SetupLearning(bool Load){if(Policy&&Critic)return true;
 if(Policy||Critic){Status=TEXT("Incomplete setup: restart Play before retry");return false;}
 TArray<uint8> Checkpoints[4];
 const FString SourceDir=ReadDir();
 if(Load)UE_LOG(LogTemp,Display,TEXT("FIX09: checkpoint input %s; output %s"),*SourceDir,*Dir());
 if(Load)for(int32 J=0;J<4;++J)if(!ReadCheckpoint(SourceDir,J,Checkpoints[J],Status)){UE_LOG(LogTemp,Error,TEXT("FIX04: %s"),*Status);return false;}
 auto* IC=BP(TEXT("BP_RobotInteractor"));auto* EC=BP(TEXT("BP_RobotTrainingEnv"));auto* I=LA(TEXT("LearningAgents"),TEXT("LearningAgentsInteractor"));auto* E=LA(TEXT("LearningAgentsTraining"),TEXT("LearningAgentsTrainingEnvironment"));auto* P=LA(TEXT("LearningAgents"),TEXT("LearningAgentsPolicy"));auto* C=LA(TEXT("LearningAgents"),TEXT("LearningAgentsCritic"));auto* N=LA(TEXT("LearningAgents"),TEXT("LearningAgentsNeuralNetwork"));if(!IC||!EC||!I||!E||!P||!C||!N){Status=TEXT("Learning Agents classes or generated Blueprints missing");return false;}if(!Interactor){Call X(I,TEXT("MakeInteractor"));Manager(X,AgentManager);X.ObjArg(TEXT("Class"),IC);X.NameArg(TEXT("Name"),TEXT("RobotInteractor"));X.Run();Interactor=X.Object();}if(!TrainingEnv){Call X(E,TEXT("MakeTrainingEnvironment"));Manager(X,AgentManager);X.ObjArg(TEXT("Class"),EC);X.NameArg(TEXT("Name"),TEXT("RobotEnvironment"));X.Run();TrainingEnv=X.Object();}if(!Interactor||!TrainingEnv){Status=TEXT("Interactor or environment setup failed");return false;}Networks.Reset();for(int J=0;J<4;++J){auto* Net=NewObject<UObject>(this,N);Networks.Add(Net);if(Load&&!LoadCheckedSnapshot(SourceDir,Net,J,Checkpoints[J],Status)){UE_LOG(LogTemp,Error,TEXT("FIX04: %s"),*Status);Networks.Reset();return false;}}Call X(P,TEXT("MakePolicy"));Manager(X,AgentManager);Inter(X,Interactor);X.ObjArg(TEXT("Class"),P);X.ObjArg(TEXT("EncoderNeuralNetworkAsset"),Networks[0]);X.ObjArg(TEXT("PolicyNeuralNetworkAsset"),Networks[1]);X.ObjArg(TEXT("DecoderNeuralNetworkAsset"),Networks[2]);X.BoolArg(TEXT("bReinitializeEncoderNetwork"),!Load);X.BoolArg(TEXT("bReinitializePolicyNetwork"),!Load);X.BoolArg(TEXT("bReinitializeDecoderNetwork"),!Load);X.IntArg(TEXT("Seed"),Seed);X.Run();Policy=X.Object();if(!Policy){Status=TEXT("MakePolicy failed");return false;}Call Y(C,TEXT("MakeCritic"));Manager(Y,AgentManager);Inter(Y,Interactor);Y.ObjArg(TEXT("InPolicy"),Policy);Y.ObjArg(TEXT("Policy"),Policy);Y.ObjArg(TEXT("Class"),C);Y.ObjArg(TEXT("CriticNeuralNetworkAsset"),Networks[3]);Y.BoolArg(TEXT("bReinitializeCriticNetwork"),!Load);Y.Run();Critic=Y.Object();if(!Critic){Status=TEXT("MakeCritic failed; restart Play");return false;}if(Load)UE_LOG(LogTemp,Display,TEXT("FIX04_CHECKPOINT_LOADED: four snapshots verified; policy and critic constructed"));return true;}
void ASortManager::StartTraining(){if(Robots.IsEmpty())return;for(const auto& Robot:Robots)if(!Robot->HasCollector()){Status=TEXT("FIX09: missing collector parts; inspect Output Log");return;}if(!bInitialized||bTrain)return;bInfer=bManual=false;for(ASortRobot* R:Robots)R->ResetEpisode();bool bResume=Policy&&Critic;
 if(!bResume){bResume=true;} // FIX09 requires a checkpoint; never silently start from random weights.
 if(!SetupLearning(bResume))return;
 if(bResume)UE_LOG(LogTemp,Display,TEXT("FIX04: PPO warm start from existing network weights; optimizer state is new"));
 auto* L=LA(TEXT("LearningAgentsTraining"),TEXT("LearningAgentsCommunicatorLibrary"));auto* T=LA(TEXT("LearningAgentsTraining"),TEXT("LearningAgentsPPOTrainer"));if(!L||!T){Status=TEXT("Trainer unavailable");return;}Call C(L,TEXT("MakeSharedMemoryTrainingProcess"));if(!C.Run()){Status=TEXT("Communicator failed");return;}Call X(T,TEXT("MakePPOTrainer"));Manager(X,AgentManager);Inter(X,Interactor);X.ObjArg(TEXT("InTrainingEnvironment"),TrainingEnv);X.ObjArg(TEXT("TrainingEnvironment"),TrainingEnv);X.ObjArg(TEXT("InPolicy"),Policy);X.ObjArg(TEXT("Policy"),Policy);X.ObjArg(TEXT("InCritic"),Critic);X.ObjArg(TEXT("Critic"),Critic);X.ObjArg(TEXT("Class"),T);X.StructInt(TEXT("TrainerSettings"),TEXT("MaxEpisodeStepNum"),512);if(!C.CopyTo(X,TEXT("Communicator"))){Status=TEXT("Communicator type mismatch");return;}X.Run();Trainer=X.Object();if(!Trainer){Status=TEXT("MakePPOTrainer failed");return;}ModeEpisodes=ModeSuccesses=0;CurriculumDifficulty=bUseCurriculum?FMath::Clamp(InitialCurriculumDifficulty,0.f,1.f):1.f;StageEpisodes=StageSuccesses=0;bTrain=true;bTrainingSeen=false;for(ASortRobot* R:Robots)R->ResetEpisode();UE_LOG(LogTemp,Display,TEXT("FIX09_CURRICULUM: enabled=%d difficulty=%.2f"),bUseCurriculum?1:0,CurriculumDifficulty);Status=TEXT("PPO TRAINING");}
void ASortManager::StopTrainer(){if(bTrain&&Trainer){Call X(Trainer,TEXT("EndTraining"));X.Run();}bTrain=false;}
void ASortManager::SaveNetworks(){if(!Policy||!Critic||Networks.Num()!=4){Status=TEXT("No initialized policy and critic");return;}IFileManager::Get().MakeDirectory(*Dir(),true);for(int I=0;I<4;++I){FString F=Dir()/(FString(Names[I])+TEXT(".bin"));Call X(Networks[I],TEXT("SaveNetworkToSnapshot"));if(!X.Path(F)||!X.Run()||IFileManager::Get().FileSize(*F)<=0){Status=TEXT("Snapshot save failed: ")+F;return;}}Status=TEXT("FIX09 snapshots saved to Networks_FrontCollectorV5");}
void ASortManager::StartInference(){if(Robots.IsEmpty())return;for(const auto& Robot:Robots)if(!Robot->HasCollector()){Status=TEXT("FIX09: missing collector parts; inspect Output Log");return;}StopTrainer();bManual=bInfer=false;if(!SetupLearning(true))return;for(ASortRobot* R:Robots){R->ResetEpisode();Call X(AgentManager,TEXT("ResetAgent"));X.IntArg(TEXT("AgentId"),R->AgentId);X.Run();}ModeEpisodes=ModeSuccesses=0;bInferenceStarted=false;bInfer=true;Status=TEXT("POLICY INFERENCE");}
void ASortManager::StartManual(){if(Robots.IsEmpty())return;for(const auto& Robot:Robots)if(!Robot->HasCollector()){Status=TEXT("FIX09: missing collector parts; inspect Output Log");return;}StopTrainer();bInfer=false;bManual=true;bManualResetPending=false;ModeEpisodes=ModeSuccesses=0;for(ASortRobot* R:Robots)R->ResetEpisode();if(auto* PC=GetWorld()->GetFirstPlayerController()){PC->SetInputMode(FInputModeGameOnly());PC->bShowMouseCursor=false;}Status=TEXT("MANUAL | WASD / ARROWS | R reset");}
void ASortManager::StepLearning(){if(!bInitialized||Robots.IsEmpty())return;/* Existing Blueprint Event Tick and native Tick may both call this. */if(LastDecisionFrame==GFrameCounter)return;LastDecisionFrame=GFrameCounter;Accumulator+=GetWorld()->GetDeltaSeconds();if(Accumulator<.099f)return;Accumulator=0;if(bTrain&&Trainer){Call F(Trainer,TEXT("HasTrainingFailed"));F.Run();if(F.Bool()){StopTrainer();Status=TEXT("PPO failed: inspect Output Log");return;}Call A(Trainer,TEXT("IsTraining"));A.Run();if(bTrainingSeen&&!A.Bool()){bTrain=false;SaveNetworks();return;}Call X(Trainer,TEXT("RunTraining"));X.StructInt(TEXT("TrainerTrainingSettings"),TEXT("NumberOfIterations"),FMath::Max(1,TrainingIterations));if(!X.StructFloat(TEXT("TrainerTrainingSettings"),TEXT("DiscountFactor"),static_cast<float>(SortFront::Gamma))){StopTrainer();Status=TEXT("FIX09: DiscountFactor property missing");UE_LOG(LogTemp,Error,TEXT("FIX09: DiscountFactor property missing; training stopped"));return;}X.StructInt(TEXT("TrainerTrainingSettings"),TEXT("CriticWarmupIterations"),16);X.StructEnum(TEXT("TrainerTrainingSettings"),TEXT("Device"),bUseGPU?TEXT("GPU"):TEXT("CPU"));X.BoolArg(TEXT("bResetAgentsOnBegin"),true);X.BoolArg(TEXT("bResetAgentsOnUpdate"),false);if(!X.Run()){StopTrainer();Status=TEXT("RunTraining missing");return;}Call B(Trainer,TEXT("IsTraining"));B.Run();bTrainingSeen|=B.Bool();}else if(bInfer&&Policy){for(ASortRobot* R:Robots)if(bInferenceStarted){R->SampleReward();if(R->CompletionCode()){R->ResetEpisode();Call X(AgentManager,TEXT("ResetAgent"));X.IntArg(TEXT("AgentId"),R->AgentId);X.Run();}}Call X(Policy,TEXT("RunInference"));X.FloatArg(TEXT("ActionNoiseScale"),0);X.Run();bInferenceStarted=true;}else if(bManual){auto* R=Robots[0].Get();if(bManualResetPending){R->ResetEpisode();bManualResetPending=false;}else{R->SampleReward();if(R->CompletionCode()){R->ApplyAction(0,0);bManualResetPending=true;}else{float Linear=0.f,Angular=0.f;if(bManualDriveTest){Linear=.65f;}else if(auto* PC=GetWorld()->GetFirstPlayerController()){Linear=((PC->IsInputKeyDown(EKeys::W)||PC->IsInputKeyDown(EKeys::Up))?1.f:0.f)-((PC->IsInputKeyDown(EKeys::S)||PC->IsInputKeyDown(EKeys::Down))?1.f:0.f);Angular=((PC->IsInputKeyDown(EKeys::D)||PC->IsInputKeyDown(EKeys::Right))?1.f:0.f)-((PC->IsInputKeyDown(EKeys::A)||PC->IsInputKeyDown(EKeys::Left))?1.f:0.f);}R->ApplyAction(Linear,Angular);}}}}
void ASortManager::Tick(float Dt){Super::Tick(Dt);if(!bInitialized)return;if(auto* PC=GetWorld()->GetFirstPlayerController()){if(PC->WasInputKeyJustPressed(EKeys::F5))StartTraining();if(PC->WasInputKeyJustPressed(EKeys::F6))SaveNetworks();if(PC->WasInputKeyJustPressed(EKeys::F7))StartInference();if(PC->WasInputKeyJustPressed(EKeys::F8))StartManual();if(PC->WasInputKeyJustPressed(EKeys::R)&&bManual&&!Robots.IsEmpty())Robots[0]->ResetEpisode();}StepLearning();if(GEngine&&!Robots.IsEmpty()&&bManual){auto* R=Robots[0].Get();auto* PC=GetWorld()->GetFirstPlayerController();const bool W=PC&&(PC->IsInputKeyDown(EKeys::W)||PC->IsInputKeyDown(EKeys::Up));const bool S=PC&&(PC->IsInputKeyDown(EKeys::S)||PC->IsInputKeyDown(EKeys::Down));const bool A=PC&&(PC->IsInputKeyDown(EKeys::A)||PC->IsInputKeyDown(EKeys::Left));const bool D=PC&&(PC->IsInputKeyDown(EKeys::D)||PC->IsInputKeyDown(EKeys::Right));GEngine->AddOnScreenDebugMessage(552,.2f,FColor::Yellow,FString::Printf(TEXT("MANUAL DIAG | Step %d | W%d S%d A%d D%d | Speed %.1f cm/s | Physics %s | DriveTest %s"),R->Steps,W?1:0,S?1:0,A?1:0,D?1:0,R->Body->GetPhysicsLinearVelocity().Size2D(),R->Body->IsSimulatingPhysics()?TEXT("ON"):TEXT("OFF"),bManualDriveTest?TEXT("ON"):TEXT("OFF")));GEngine->AddOnScreenDebugMessage(553,.2f,FColor::Cyan,FString::Printf(TEXT("FIX09 COLLECTOR | Push frames %d | Wrong contact %d"),R->FrontPushCount(),R->HadWrongContact()?1:0));}if(GEngine&&bTrain)GEngine->AddOnScreenDebugMessage(554,.2f,FColor::Cyan,FString::Printf(TEXT("FIX09 CURRICULUM | Difficulty %.0f%% | Stage %d/200 | Stage success %.1f%%"),100.f*CurriculumDifficulty,StageEpisodes,100.f*StageSuccesses/FMath::Max(1,StageEpisodes)));if(GEngine)GEngine->AddOnScreenDebugMessage(551,.2f,FColor::White,FString::Printf(TEXT("%s | %d arenas | Episodes %d | Success %.1f%% | F5 Train F6 Save F7 Infer F8 Manual"),*Status,Robots.Num(),Episodes,100.f*ModeSuccesses/FMath::Max(1,ModeEpisodes)));}
void ASortManager::Record(ASortRobot* R){
 ++Episodes;++ModeEpisodes;if(R->Outcome==1)++ModeSuccesses;
 const TCHAR* M=bTrain?TEXT("train"):bInfer?TEXT("inference"):TEXT("manual");const TCHAR* O=R->Outcome==1?TEXT("success"):R->Outcome==2?TEXT("failure"):TEXT("timeout");
 FString Row=FString::Printf(TEXT("%d,%d,%s,%s,%d,%.7f,%.7f,%.6f,%d,%d,%.2f\n"),Episodes,R->AgentId,M,O,R->Steps,R->EpisodeReturn,R->DiscountedReturn,(float)ModeSuccesses/ModeEpisodes,R->FrontPushCount(),R->HadWrongContact()?1:0,R->EpisodeDifficulty());
 if(Robots.Num()==1)UE_LOG(LogTemp,Display,TEXT("FIX09_TEST: %s | front_push_frames=%d | wrong_contact=%d"),O,R->FrontPushCount(),R->HadWrongContact()?1:0);
 FFileHelper::SaveStringToFile(Row,*CsvPath,FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);
 if(bTrain&&bUseCurriculum&&bRandomize&&FMath::IsNearlyEqual(R->EpisodeDifficulty(),CurriculumDifficulty)){
  ++StageEpisodes;if(R->Outcome==1)++StageSuccesses;
  if(StageEpisodes>=200){
   const float Next=static_cast<float>(SortFront::NextDifficulty(CurriculumDifficulty,StageEpisodes,StageSuccesses));
   UE_LOG(LogTemp,Display,TEXT("FIX09_STAGE: difficulty=%.2f success=%d/%d next=%.2f"),CurriculumDifficulty,StageSuccesses,StageEpisodes,Next);
   CurriculumDifficulty=Next;StageEpisodes=StageSuccesses=0;
  }
 }
}
void ASortManager::EndPlay(const EEndPlayReason::Type R){if(bTrain){StopTrainer();SaveNetworks();}Super::EndPlay(R);}
ASortGameMode::ASortGameMode(){DefaultPawnClass=nullptr;}
void ASortGameMode::BeginPlay(){Super::BeginPlay();for(TActorIterator<ASortManager> I(GetWorld());I;++I)return;if(auto* C=BP(TEXT("BP_RobotManager")))GetWorld()->SpawnActor<ASortManager>(C,FVector::ZeroVector,FRotator::ZeroRotator);else UE_LOG(LogTemp,Error,TEXT("Run RobotLearning.Generate first"));}
